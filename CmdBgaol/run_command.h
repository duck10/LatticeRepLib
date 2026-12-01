#ifndef RUN_COMMAND_H
#define RUN_COMMAND_H

// run_command -- run a child process, feed it text on stdin, and either
// capture or stream its stdout.  Portable across Linux (CentOS), macOS and
// Windows (MSVC / MinGW).  Requires C++11 and, on POSIX, -pthread.
//
// Notes:
//   * Platform headers (windows.h, unistd.h, ...) are deliberately NOT
//     included here so that windows.h macros (min, max, ...) do not leak
//     into every file that includes this header.
//   * `executable` is searched for on PATH on every platform.  On Windows
//     ".exe" is appended if no extension is given; .bat/.cmd scripts must be
//     run via "cmd.exe" with {"/c", "script.bat"}.
//   * `executable` and `args` are UTF-8 on every platform.
//   * stdout is passed through byte-for-byte (no newline translation).
//     Child stderr is inherited from the parent.
//   * Throws std::runtime_error if the process cannot be started (including
//     "executable not found").  Otherwise returns the child's exit code; on
//     POSIX a child killed by signal N yields 128+N.

#include <string>
#include <vector>

struct Result {
    int exit_code;
    std::string stdout_text; // Empty when stream_stdout == true
};

Result run_command(const std::string& executable,
                   const std::vector<std::string>& args,
                   const std::string& stdin_text,
                   bool stream_stdout);

#endif
