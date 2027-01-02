#!/usr/bin/python3 -I
# Generated from lrlweb.m4. Do not edit.
BINDIR = "/usr/local/libexec/lrlweb"
JOBS = "/var/www/html/lrlweb/jobs"
URL = "/lrlweb"
OPS = "NoOp:Check input only|CmdDists:Distances|CmdSauc:Cell search|CmdVolume:Volume|CmdSella:Sella|PlotC3:Plot C3|PlotPolar:Polar plot|Dirichlet:Dirichlet cells|Follow:Follow|CmdGen:Generate cells|CmdInverse:To inverse|CmdPrim:To primitive|CmdToB4:To B4|CmdToC3:To C3|CmdToCell:To cell|CmdToG6:To G6|CmdToP3:To P3|CmdToS6:To S6|CmdToS6L:To S6L|CmdToU:To unsorted Dirichlet|CmdToV7:To V7|CmdDelone:Delone reduce|CmdNiggli:Niggli reduce|CmdLM:Lattice matching|CmdPath:Path|CmdPerturb:Perturb|CmdS6Refl:S6 reflections|CmdScale:Scale|CmdBgaol:Bravais analysis|CmdFbgaol:Bravais analysis, Fortran|CmdCmplx:Complex cell parameters|CmdSpectral:Spectral comparison|CmdToRI:To root invariant|CmdToDC:To DC|CmdToD13:To DC13|CmdLMP3:P3 lattice matching|CmdSort:Sort|CmdSuper:Supercells|CmdP3Asym:P3 asymmetry"

import html, json, os, re, secrets, shutil, signal, subprocess
import sys, tempfile, time, urllib.parse
try:
    import fcntl, resource
except ImportError:  # Windows: used only by preview.py, never in production
    fcntl = resource = None
    if os.name != "nt":
        raise

MAX_STEPS, MAX_BODY, MAX_DATA = 8, 100000, 20000
MAX_OUTPUT = 1000000          # bytes of text kept per step
MAX_FILE = 20 * 1024 * 1024   # largest file a program may write
TIMEOUT, TOTAL_TIMEOUT, SLOTS, KEEP_SECONDS = 30, 90, 4, 24 * 3600
MAX_JOBS, MAX_JOB_BYTES = 2000, 2 * 1024 ** 3   # oldest jobs go first

NAMES = dict(item.split(":", 1) for item in OPS.split("|"))
PROGRAMS = {op: op for op in NAMES if op != "NoOp"}
PROGRAMS["CmdLM"] = "CmdLMS6"
GRAPHICS = {"CmdSpectral", "CmdSella", "PlotC3", "PlotPolar", "Dirichlet", "Follow"}

class Bad(Exception):
    pass

def send(body, status="200 OK"):
    sys.stdout.write(
        "Status: %s\r\nContent-Type: text/html; charset=utf-8\r\n"
        "X-Content-Type-Options: nosniff\r\nCache-Control: no-store\r\n"
        "Referrer-Policy: no-referrer\r\nX-Frame-Options: DENY\r\n"
        "Content-Security-Policy: default-src 'none'; style-src 'self'; "
        "img-src 'self'; form-action 'self'; frame-ancestors 'none'; base-uri 'none'\r\n\r\n" % status)
    sys.stdout.write(
        '<!DOCTYPE html><html lang="en"><head><meta charset="utf-8">'
        '<title>lrlweb results</title><link rel="stylesheet" href="%s/lrlweb.css">'
        '</head><body><h1>lrlweb results</h1><p><a href="%s/lrlweb.html">New run</a>. '
        'Use your browser\'s Back button to edit this one.</p>%s</body></html>'
        % (URL, URL, body))

def read_form():
    env = os.environ
    if env.get("REQUEST_METHOD") != "POST":
        raise Bad("Submit the form on the lrlweb page.")
    origin = env.get("HTTP_ORIGIN")
    if origin and urllib.parse.urlsplit(origin).netloc != env.get("HTTP_HOST"):
        raise Bad("Cross-site requests are not accepted.")
    try:
        size = int(env.get("CONTENT_LENGTH", "0"))
    except ValueError:
        raise Bad("Bad request length.")
    if not 0 < size <= MAX_BODY:
        raise Bad("The request is empty or too large.")
    body = sys.stdin.buffer.read(size).decode("ascii", "replace")
    if body.count("&") > 120:
        raise Bad("Too many form fields.")
    form = urllib.parse.parse_qs(body)
    return {k: v[0] for k, v in form.items()}

def number(form, key, default, high):
    try:
        return str(max(1, min(high, int(form.get(key, default)))))
    except ValueError:
        return str(default)

def choice(form, key, allowed):
    value = form.get(key, allowed[0])
    return value if value in allowed else allowed[0]

def arguments(op, n, form, jobdir, jobid):
    """Only validated values ever reach the command line."""
    if op == "CmdGen":
        ltype = form.get("ltype_" + n, "all").strip()
        if not re.fullmatch(r"[A-Za-z0-9]{1,8}", ltype):
            raise Bad("Lattice type must be 1 to 8 letters or digits.")
        return [number(form, "ngen_" + n, 1, 100), ltype]
    if op == "CmdPath":
        return [number(form, "npath_" + n, 20, 1000)]
    if op == "CmdPerturb":
        return [number(form, "npert_" + n, 20, 1000), number(form, "ppk_" + n, 1, 1000)]
    if op == "CmdScale":
        return [choice(form, "scale_" + n, ["S6", "V"])]
    if op == "CmdToS6L":
        kind = choice(form, "s6l_" + n, ["S6L", "RI", "both"])
        return [] if kind == "both" else [kind]
    if op in GRAPHICS:
        return ["--rawprefix", jobdir + "/", "--htmlprefix", "%s/jobs/%s/" % (URL, jobid)]
    return []

def options(form, n):
    """User's command-line options: one argument per word, never a web (--) argument."""
    text = form.get("opt_" + n, "").strip()
    if len(text) > 500 or re.search(r"[^ -~]", text) or "--" in text:
        raise Bad("Options must be plain text, at most 500 characters, without '--'.")
    return text.split()

def limits():
    resource.setrlimit(resource.RLIMIT_CORE, (0, 0))
    resource.setrlimit(resource.RLIMIT_CPU, (TIMEOUT, TIMEOUT))
    resource.setrlimit(resource.RLIMIT_FSIZE, (MAX_FILE, MAX_FILE))
    if sys.platform.startswith("linux"):
        resource.setrlimit(resource.RLIMIT_AS, (1 << 30, 1 << 30))

def run(op, args, data, jobdir, timeout):
    env = {"PATH": "/usr/bin:/bin", "LC_ALL": "C", "WEBIO_BLOCKSIZELIMIT": "20"}
    exe = os.path.join(BINDIR, PROGRAMS[op])
    if os.name == "nt":
        env.update(PATH=os.environ.get("PATH", ""), SystemRoot=os.environ.get("SystemRoot", ""))
    with tempfile.TemporaryFile() as src, tempfile.TemporaryFile() as out:
        src.write(data.encode("ascii", "replace"))
        src.seek(0)
        try:
            proc = subprocess.Popen(
                [exe] + args, stdin=src, stdout=out,
                stderr=subprocess.DEVNULL, cwd=jobdir, env=env,
                preexec_fn=limits if resource else None, start_new_session=True)
        except OSError as exc:
            print("lrlweb: %s: %s" % (op, exc), file=sys.stderr)
            raise Bad("That operation is not available on this server.")
        try:
            status = proc.wait(timeout=timeout)
        except subprocess.TimeoutExpired:
            if hasattr(os, "killpg"):
                os.killpg(proc.pid, signal.SIGKILL)
            else:
                proc.kill()
            proc.wait()
            raise Bad("%s took too long. Try fewer cells or points." % NAMES[op])
        out.seek(0)
        text = out.read(MAX_OUTPUT).decode("utf-8", "replace")
    text = re.sub(r"</?pre\b[^>]*>", "", text)
    if status != 0:
        print("lrlweb: %s exit status %s" % (op, status), file=sys.stderr)
        text += "\n; The program stopped with an error.\n"
    return text

def compact(op, text):
    """Display filter only: piped data is never changed."""
    lines = [l.rstrip() for l in text.splitlines() if l.strip()]
    kept = []
    if op in ("CmdBgaol", "CmdFbgaol"):  # keep each input cell and its final list
        listing, symbol = False, ""
        for line in lines:
            body = line.strip().lstrip(";").strip()
            if body.startswith("Lattice symbol"):
                symbol = body.split()[-1]
            elif body.startswith("CELL a,b,c"):
                kept.append("; input %s %s" % (symbol, " ".join(body.split()[2:])))
            if body.startswith("Final List"):
                listing = True
            elif "BGAOL" in body:
                listing = False
            if listing and body.strip("-"):
                kept.append(line)
            elif re.search(r"(?i)\berror (occurred|:)|warning|stopped with", line):
                kept.append(line)
    elif op == "CmdSella":  # each input, its best fits and idealized cells
        fits = False
        for line in lines:
            if line.endswith("input data"):
                kept.append(line)
                fits = False
            elif "projected best fits" in line:
                fits = True
            elif re.search(r"<a |\.svg|(?i:error|warning|stopped with)", line) or (
                    fits and not line.startswith(";")
                    and not re.search(r"\sinput$", line)):
                kept.append(line)
    elif op == "CmdLMP3":  # the results are comments: keep matches, distances, cells
        wanted = r"=== SUBCELL|--- Match|P3 distance|WARNING|\[REFERENCE|MOBILE|(?i:error)"
        kept = [l for l in lines if re.search(wanted, l) and not l.startswith("; NOTE")]
    else:
        wanted = r"<a |\.svg|(?i:error|warning|stopped with)|^\s*;\s*(ordinals|\d+-\d+)"
        kept = [l for l in lines if not l.lstrip().startswith(";") or re.search(wanted, l)]
    return "\n".join(kept) or "; No result lines. Check Full output and submit again."

def render(text, jobid):
    """Escape everything, then restore only links to this job's SVG files."""
    prefix = re.escape(html.escape("%s/jobs/%s/" % (URL, jobid)))
    link = (r"&lt;a href=&quot;(" + prefix + r"[\w.\-]+\.svg)&quot;"
            r"(?: target=&quot;_blank&quot;)?&gt;([\w.\-]+\.svg)&lt;/a&gt;(?:&lt;br /&gt;)?")
    sauc = (r"&lt;a href=&quot;(https://sauc\.lbl\.gov/sauc_cgi\.py\?(?:[\w.%+=\-]|&amp;)+)&quot;"
            r"(?: target=&quot;_blank&quot;)? ?&gt; ?sauc search ?&lt;/a&gt;")
    text = re.sub(link, r'<a href="\1">\2</a>', html.escape(text))
    return re.sub(sauc, r'<a href="\1" rel="noreferrer">Search SAUC for this cell</a>', text)

def cleanup():
    """Remove expired jobs, then the oldest ones until under the disk limits."""
    now, jobs = time.time(), []
    for entry in os.scandir(JOBS):
        try:
            if not (entry.is_dir(follow_symlinks=False)
                    and re.fullmatch(r"[0-9a-f]{32}", entry.name)):
                continue
            age = entry.stat().st_mtime
            if now - age > KEEP_SECONDS:
                shutil.rmtree(entry.path, ignore_errors=True)
                continue
            with os.scandir(entry.path) as files:
                size = sum(f.stat(follow_symlinks=False).st_size for f in files)
            jobs.append((age, size, entry.path))
        except OSError:  # removed by another request meanwhile
            pass
    jobs.sort()
    total = sum(job[1] for job in jobs)
    while jobs and (len(jobs) >= MAX_JOBS or total >= MAX_JOB_BYTES):
        _, size, path = jobs.pop(0)
        shutil.rmtree(path, ignore_errors=True)
        total -= size

def slot():
    if fcntl is None:
        return None
    for i in range(SLOTS):
        handle = open(os.path.join(JOBS, ".slot%d" % i), "a")
        try:
            fcntl.flock(handle, fcntl.LOCK_EX | fcntl.LOCK_NB)
            return handle
        except OSError:
            handle.close()
    raise Bad("The server is busy. Try again in a minute.")

def process(form, parts):
    os.umask(0o022)
    held = slot()  # held until the request ends
    cleanup()
    jobid = secrets.token_hex(16)
    jobdir = os.path.join(JOBS, jobid)
    os.mkdir(jobdir, 0o755)
    deadline = time.monotonic() + TOTAL_TIMEOUT
    previous = ""
    for i in range(1, int(number(form, "numops", 1, MAX_STEPS)) + 1):
        n = str(i)
        op = form.get("op_" + n, "NoOp")
        if op not in NAMES:
            raise Bad("Unknown operation.")
        if i > 1 and form.get("src_" + n) == "previous":
            data = previous
        else:
            data = form.get("data_" + n, "").replace("\r", "")
            if len(data) > MAX_DATA or re.search(r"[^\n\t -~]", data):
                raise Bad("Input must be plain ASCII, at most %d characters." % MAX_DATA)
        if op == "NoOp":
            previous = data
        else:
            left = deadline - time.monotonic()
            if left <= 0:
                raise Bad("The run as a whole took too long.")
            args = arguments(op, n, form, jobdir, jobid)
            # options go after the form values and before the web arguments
            cut = args.index("--rawprefix") if "--rawprefix" in args else len(args)
            previous = run(op, args[:cut] + options(form, n) + args[cut:], data,
                           jobdir, min(TIMEOUT, left))
        shown = previous
        # requests for help, settings or tests always show everything
        asked = re.search(r"(?im)^\s*(help\b|\?|show\b|test\b)",
                          data + "\n" + "\n".join(form.get("opt_" + n, "").split()))
        if op != "NoOp" and not form.get("full_" + n) and not asked:
            shown = compact(op, previous)
        parts.append((i, NAMES[op], render(shown, jobid)))

def main():
    parts, form, error, status = [], {}, "", "200 OK"
    try:
        form = read_form()
        process(form, parts)
    except Bad as exc:
        error, status = str(exc), "400 Bad Request"
    except Exception as exc:
        print("lrlweb: %r" % exc, file=sys.stderr)
        error, status = "Server error. The administrator can check the log.", "500 Internal Server Error"
    if form.get("json"):
        sys.stdout.write("Status: %s\r\nContent-Type: application/json\r\n"
                         "X-Content-Type-Options: nosniff\r\nCache-Control: no-store\r\n\r\n" % status)
        json.dump({"steps": [[i, text] for i, _, text in parts], "error": error}, sys.stdout)
        return
    body = "".join("<h2>Step %d: %s</h2><pre>%s</pre>" % (i, html.escape(n), t) for i, n, t in parts)
    if error:
        body += '<p role="alert">%s</p>' % html.escape(error)
    send(body, status)

if __name__ == "__main__":
    main()

