#include "run_command.h"

#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <thread>

// ---------------------------------------------------------------------------
#ifdef _WIN32
// ---------------------------------------------------------------------------

#  ifndef NOMINMAX
#    define NOMINMAX
#  endif
#  ifndef WIN32_LEAN_AND_MEAN
#    define WIN32_LEAN_AND_MEAN
#  endif
#  include <windows.h>

namespace {

// RAII wrapper so handles are not leaked on early exit or exception.
class Handle {
public:
    Handle() : h_(nullptr) {}
    explicit Handle(HANDLE h) : h_(h) {}
    ~Handle() { reset(); }
    Handle(const Handle&) = delete;
    Handle& operator=(const Handle&) = delete;
    HANDLE get() const { return h_; }
    HANDLE* put() { reset(); return &h_; }
    void reset() {
        if (h_ && h_ != INVALID_HANDLE_VALUE) CloseHandle(h_);
        h_ = nullptr;
    }
private:
    HANDLE h_;
};

std::wstring utf8_to_wide(const std::string& s)
{
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(),
                                static_cast<int>(s.size()), nullptr, 0);
    if (n <= 0) throw std::runtime_error("invalid UTF-8 in command or argument");
    std::wstring w(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), static_cast<int>(s.size()),
                        &w[0], n);
    return w;
}

// Quote one argument using the rules of the MS C runtime / CommandLineToArgvW.
std::wstring quote_arg(const std::wstring& s)
{
    std::wstring out = L"\"";
    size_t slashes = 0;

    for (wchar_t ch : s) {
        if (ch == L'\\') {
            ++slashes;
        } else if (ch == L'"') {
            out.append(slashes * 2 + 1, L'\\');
            out += L'"';
            slashes = 0;
        } else {
            out.append(slashes, L'\\');
            slashes = 0;
            out += ch;
        }
    }
    out.append(slashes * 2, L'\\');
    out += L'"';
    return out;
}

void write_all(HANDLE h, const std::string& text)
{
    size_t offset = 0;
    while (offset < text.size()) {
        DWORD written = 0;
        DWORD amount = static_cast<DWORD>(
            (text.size() - offset > (1u << 20)) ? (1u << 20)
                                                : text.size() - offset);
        if (!WriteFile(h, text.data() + offset, amount, &written, nullptr) ||
            written == 0)
            break; // Child closed stdin (ERROR_BROKEN_PIPE / NO_DATA).
        offset += written;
    }
}

// Pass bytes straight to our own stdout.  std::cout is a text-mode stream on
// Windows and would turn "\n" into "\r\n" (so "\r\n" from the child would
// become "\r\r\n").  Flush cout first so ordering with earlier output holds.
void write_stdout(const char* data, size_t n)
{
    std::cout.flush();
    std::fflush(stdout);
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (out == nullptr || out == INVALID_HANDLE_VALUE) return;
    size_t offset = 0;
    while (offset < n) {
        DWORD written = 0;
        if (!WriteFile(out, data + offset, static_cast<DWORD>(n - offset),
                       &written, nullptr) || written == 0)
            break;
        offset += written;
    }
}

} // namespace

Result run_command(const std::string& executable,
                   const std::vector<std::string>& args,
                   const std::string& stdin_text,
                   bool stream_stdout)
{
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;

    Handle child_stdin_read, parent_stdin_write;
    Handle parent_stdout_read, child_stdout_write;

    if (!CreatePipe(child_stdin_read.put(), parent_stdin_write.put(), &sa, 0) ||
        !CreatePipe(parent_stdout_read.put(), child_stdout_write.put(), &sa, 0))
        throw std::runtime_error("CreatePipe failed");

    // The parent's ends must not be inherited by the child, or the child
    // would never see EOF on stdin.
    SetHandleInformation(parent_stdin_write.get(), HANDLE_FLAG_INHERIT, 0);
    SetHandleInformation(parent_stdout_read.get(), HANDLE_FLAG_INHERIT, 0);

    std::wstring cmd = quote_arg(utf8_to_wide(executable));
    for (const auto& arg : args)
        cmd += L" " + quote_arg(utf8_to_wide(arg));
    // CreateProcessW may modify the command-line buffer, so it must be writable.
    std::vector<wchar_t> cmdbuf(cmd.begin(), cmd.end());
    cmdbuf.push_back(L'\0');

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES;
    si.hStdInput = child_stdin_read.get();
    si.hStdOutput = child_stdout_write.get();
    si.hStdError = GetStdHandle(STD_ERROR_HANDLE);

    PROCESS_INFORMATION pi{};
    // lpApplicationName == nullptr so that the executable is searched for on
    // PATH (and ".exe" appended), as execvp does on POSIX.
    BOOL ok = CreateProcessW(nullptr, cmdbuf.data(), nullptr, nullptr, TRUE,
                             0, nullptr, nullptr, &si, &pi);
    if (!ok) {
        DWORD err = GetLastError();
        throw std::runtime_error("CreateProcess failed for '" + executable +
                                 "' (error " + std::to_string(err) + ")");
    }
    Handle process(pi.hProcess), thread(pi.hThread);

    child_stdin_read.reset();
    child_stdout_write.reset();

    // Write stdin concurrently so a child that emits output while reading
    // cannot deadlock against the parent's stdout-reading loop.
    std::thread writer([&] {
        write_all(parent_stdin_write.get(), stdin_text);
        parent_stdin_write.reset(); // EOF to child
    });

    Result result{};
    char buffer[8192];
    DWORD n = 0;
    while (ReadFile(parent_stdout_read.get(), buffer, sizeof(buffer), &n,
                    nullptr) && n) {
        if (stream_stdout)
            write_stdout(buffer, n);
        else
            result.stdout_text.append(buffer, n);
    }

    parent_stdout_read.reset();
    writer.join();

    WaitForSingleObject(process.get(), INFINITE);
    DWORD code = 0;
    GetExitCodeProcess(process.get(), &code);
    result.exit_code = static_cast<int>(code);
    return result;
}

// ---------------------------------------------------------------------------
#else // CentOS / Linux and macOS: POSIX
// ---------------------------------------------------------------------------

#  include <cerrno>
#  include <csignal>
#  include <cstring>
#  include <fcntl.h>
#  include <sys/types.h>
#  include <sys/wait.h>
#  include <unistd.h>

namespace {

void close_fd(int& fd)
{
    if (fd >= 0) { close(fd); fd = -1; }
}

void set_cloexec(int fd)
{
    int flags = fcntl(fd, F_GETFD);
    if (flags >= 0) fcntl(fd, F_SETFD, flags | FD_CLOEXEC);
}

// Make sure *fd is not 0, 1 or 2 (possible if the parent had a std stream
// closed), so the dup2() calls in the child cannot clobber each other.
void move_above_stdio(int& fd)
{
    if (fd >= 0 && fd <= STDERR_FILENO) {
        int nfd = fcntl(fd, F_DUPFD, STDERR_FILENO + 1);
        if (nfd >= 0) { close(fd); fd = nfd; }
    }
}

// Writing to a pipe whose reader has exited raises SIGPIPE, which would kill
// the whole parent.  Ignore it for the duration of the call (write() then
// fails with EPIPE, which write_all handles) and restore the old action.
class SigpipeIgnorer {
public:
    SigpipeIgnorer() {
        struct sigaction sa;
        std::memset(&sa, 0, sizeof(sa));
        sa.sa_handler = SIG_IGN;
        sigemptyset(&sa.sa_mask);
        sigaction(SIGPIPE, &sa, &old_);
    }
    ~SigpipeIgnorer() { sigaction(SIGPIPE, &old_, nullptr); }
private:
    struct sigaction old_;
};

void write_all(int fd, const std::string& text)
{
    size_t offset = 0;
    while (offset < text.size()) {
        ssize_t n = write(fd, text.data() + offset, text.size() - offset);
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break; // Child closed stdin (EPIPE).
        offset += static_cast<size_t>(n);
    }
}

// Closes the fds it still owns on scope exit (covers exceptions).
struct FdSet {
    int in_r = -1, in_w = -1, out_r = -1, out_w = -1, err_r = -1, err_w = -1;
    ~FdSet() {
        close_fd(in_r);  close_fd(in_w);
        close_fd(out_r); close_fd(out_w);
        close_fd(err_r); close_fd(err_w);
    }
};

void make_pipe(int& r, int& w)
{
    int p[2];
    if (pipe(p) != 0)
        throw std::runtime_error(std::string("pipe failed: ") + std::strerror(errno));
    r = p[0]; w = p[1];
    move_above_stdio(r);
    move_above_stdio(w);
    // Close-on-exec so no other process (including children spawned
    // concurrently by other threads) inherits our pipe ends.
    set_cloexec(r);
    set_cloexec(w);
}

} // namespace

Result run_command(const std::string& executable,
                   const std::vector<std::string>& args,
                   const std::string& stdin_text,
                   bool stream_stdout)
{
    SigpipeIgnorer sigpipe_guard;

    FdSet fds;
    make_pipe(fds.in_r, fds.in_w);
    make_pipe(fds.out_r, fds.out_w);
    // Third pipe: if exec fails, the child writes errno here; if exec
    // succeeds the pipe closes (close-on-exec) and the parent reads EOF.
    // This reports "not found" reliably on every libc (posix_spawn does not
    // on older glibc such as CentOS 7's).
    make_pipe(fds.err_r, fds.err_w);

    // Build argv *before* fork (no allocation between fork and exec).
    std::vector<char*> av;
    av.push_back(const_cast<char*>(executable.c_str()));
    for (const auto& arg : args)
        av.push_back(const_cast<char*>(arg.c_str()));
    av.push_back(nullptr);

    pid_t pid = fork();
    if (pid < 0)
        throw std::runtime_error(std::string("fork failed: ") + std::strerror(errno));

    if (pid == 0) {
        // Child: only async-signal-safe calls from here on.
        if (dup2(fds.in_r, STDIN_FILENO) < 0 ||
            dup2(fds.out_w, STDOUT_FILENO) < 0) {
            int e = errno;
            ssize_t ignored = write(fds.err_w, &e, sizeof(e));
            (void)ignored;
            _exit(127);
        }
        // dup2 clears close-on-exec on 0 and 1; all other pipe fds close
        // automatically at exec.
        execvp(executable.c_str(), av.data());
        int e = errno;
        ssize_t ignored = write(fds.err_w, &e, sizeof(e));
        (void)ignored;
        _exit(127);
    }

    close_fd(fds.in_r);
    close_fd(fds.out_w);
    close_fd(fds.err_w);

    // Did exec fail?
    int child_errno = 0;
    ssize_t got;
    do {
        got = read(fds.err_r, &child_errno, sizeof(child_errno));
    } while (got < 0 && errno == EINTR);
    close_fd(fds.err_r);

    if (got == static_cast<ssize_t>(sizeof(child_errno))) {
        int status = 0;
        while (waitpid(pid, &status, 0) < 0 && errno == EINTR) {}
        throw std::runtime_error("cannot run '" + executable + "': " +
                                 std::strerror(child_errno));
    }

    // Write stdin concurrently so a child that emits output while reading
    // cannot deadlock against the parent's stdout-reading loop.
    std::thread writer([&] {
        write_all(fds.in_w, stdin_text);
        close_fd(fds.in_w); // EOF to child
    });

    Result result{};
    char buffer[8192];
    for (;;) {
        ssize_t n = read(fds.out_r, buffer, sizeof(buffer));
        if (n < 0 && errno == EINTR) continue;
        if (n <= 0) break;

        if (stream_stdout)
            std::cout.write(buffer, static_cast<std::streamsize>(n));
        else
            result.stdout_text.append(buffer, static_cast<size_t>(n));
    }
    if (stream_stdout) std::cout.flush();

    close_fd(fds.out_r);
    writer.join();

    int status = 0;
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) { status = 0; break; }
    }
    if (WIFEXITED(status))        result.exit_code = WEXITSTATUS(status);
    else if (WIFSIGNALED(status)) result.exit_code = 128 + WTERMSIG(status);
    else                          result.exit_code = 128;
    return result;
}

#endif
