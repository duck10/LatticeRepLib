changecom()changequote(`[[[',`]]]')dnl
define([[[DEF]]],[[[ifdef([[[$1]]],,[[[define([[[$1]]],[[[$2]]])]]])]]])dnl
DEF([[[LW_TARGET]]],[[[html]]])DEF([[[LW_PYTHON]]],[[[/var/www/cctbx_xfel/conda/envs/httpd/bin/python3]]])dnl
DEF([[[LW_HTDOCS]]],[[[/var/www/lrlweb/htdocs]]])DEF([[[LW_BINDIR]]],[[[/var/www/lrlweb/bin]]])dnl
DEF([[[LW_CGIDIR]]],[[[/var/www/lrlweb/cgi-bin]]])DEF([[[LW_URL]]],[[[/lrlweb]]])dnl
DEF([[[LW_CGIURL]]],[[[/cgi-bin]]])DEF([[[LW_COUNTDIR]]],[[[/var/lib/lrlweb]]])dnl
define([[[OPS]]],[[[NoOp:Check input only|CmdDists:Distances|CmdSauc:Cell search|CmdVolume:Volume|CmdSella:Sella|PlotC3:Plot C3|PlotPolar:Polar plot|Dirichlet:Dirichlet cells|Follow:Follow|CmdGen:Generate cells|CmdInverse:To inverse|CmdPrim:To primitive|CmdToB4:To B4|CmdToC3:To C3|CmdToCell:To cell|CmdToG6:To G6|CmdToP3:To P3|CmdToS6:To S6|CmdToS6L:To S6L|CmdToU:To unsorted Dirichlet|CmdToV7:To V7|CmdDelone:Delone reduce|CmdNiggli:Niggli reduce|CmdLM:Lattice matching|CmdPath:Path|CmdPerturb:Perturb|CmdS6Refl:S6 reflections|CmdScale:Scale|CmdBgaol:Bravais analysis|CmdFbgaol:Bravais analysis, Fortran|CmdCmplx:Complex cell parameters|CmdSpectral:Spectral comparison|CmdToRI:To root invariant|CmdToDC:To DC|CmdToD13:To DC13|CmdLMP3:P3 lattice matching|CmdSort:Sort|CmdSuper:Supercells|CmdP3Asym:P3 asymmetry]]])dnl
ifelse(LW_TARGET,[[[cgi]]],[[[dnl
[[[#!]]]LW_PYTHON -I
[[[# Generated from lrlweb.m4. Do not edit.]]]
[[[BINDIR = "]]]LW_BINDIR[[["]]]
[[[JOBS = "]]]LW_HTDOCS[[[/jobs"]]]
[[[URL = "]]]LW_URL[[["]]]
[[[OPS = "]]]OPS[[["]]]
[[[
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
]]]
]]],LW_TARGET,[[[count]]],[[[dnl
[[[#!]]]LW_PYTHON -I
[[[# Generated from lrlweb.m4. Do not edit.]]]
[[[COUNTDIR = "]]]LW_COUNTDIR[[["]]]
[[[
"""Visit counter. Nothing sent by the visitor is read or stored."""
import fcntl, hashlib, json, os, secrets, sys, time, urllib.parse

WINDOW = 3600       # one address counts at most once in this many seconds
MAX_SEEN = 10000    # bound on the file size; no counting while it is full

def reply(status, value):
    sys.stdout.write(
        "Status: %s\r\nContent-Type: application/json\r\n"
        "X-Content-Type-Options: nosniff\r\nCache-Control: no-store\r\n\r\n" % status)
    json.dump(value, sys.stdout)

def load(path, today):
    try:
        with open(path) as f:
            state = json.load(f)  # a damaged file is an error, never a reset
    except FileNotFoundError:
        state = {"count": 0, "since": today, "day": "", "salt": "", "seen": {}}
    if state["day"] != today:  # new key daily, so old entries cannot be linked
        state.update(day=today, salt=secrets.token_hex(16), seen={})
    return state

def count(address):
    os.umask(0o077)
    path = os.path.join(COUNTDIR, "count.json")
    now = int(time.time())
    with open(os.path.join(COUNTDIR, "lock"), "a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        state = load(path, time.strftime("%Y-%m-%d", time.gmtime(now)))
        seen = {k: t for k, t in state["seen"].items() if now - t < WINDOW}
        key = hashlib.sha256((state["salt"] + address).encode()).hexdigest()
        if key not in seen and len(seen) < MAX_SEEN:
            seen[key] = now
            state["count"] += 1
        state["seen"] = seen
        with open(path + ".new", "w") as f:
            json.dump(state, f)
        os.replace(path + ".new", path)
    return {"count": state["count"], "since": state["since"]}

def main():
    env = os.environ
    origin = env.get("HTTP_ORIGIN", "")
    if env.get("REQUEST_METHOD") != "POST":
        return reply("405 Method Not Allowed", {})
    # browsers always send Origin with POST, so other sites cannot add visits
    if not origin or urllib.parse.urlsplit(origin).netloc != env.get("HTTP_HOST"):
        return reply("403 Forbidden", {})
    try:
        reply("200 OK", count(env.get("REMOTE_ADDR", "")))
    except (OSError, ValueError, KeyError, TypeError) as exc:
        print("lrlcount: %r" % exc, file=sys.stderr)
        reply("500 Internal Server Error", {})

if __name__ == "__main__":
    main()
]]]
]]],LW_TARGET,[[[apache]]],[[[dnl
[[[# Generated from lrlweb.m4. Needs mod_alias, mod_headers, mod_cgi or mod_cgid.]]]
<Directory "LW_HTDOCS">
    Options -Indexes -ExecCGI
    AllowOverride None
    Require all granted
    Header always set X-Content-Type-Options nosniff
    Header always set X-Frame-Options DENY
    Header always set Referrer-Policy same-origin
    Header always set Permissions-Policy "camera=(), geolocation=(), microphone=()"
    Header always set Content-Security-Policy "default-src 'none'; script-src 'self'; connect-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self'; form-action 'self'; frame-ancestors 'none'; base-uri 'none'"
</Directory>
<Directory "LW_HTDOCS/jobs">
    Options None
    SetHandler default-handler
    Require all denied
    <FilesMatch "^[\w.\-]+\.svg$">
        Require all granted
        Header always set Content-Security-Policy "default-src 'none'; style-src 'unsafe-inline'; sandbox"
    </FilesMatch>
</Directory>
<Directory "LW_CGIDIR">
    <Files "lrlweb.cgi">
        Require all granted
        LimitRequestBody 100000
    </Files>
    <Files "lrlcount.cgi">
        Require all granted
        LimitRequestBody 1000
    </Files>
</Directory>
]]],[[[dnl
include([[[Command_Help.m4]]])dnl
define([[[OPLIST]]],[[[<optgroup label="Information">
<option value="NoOp">Check Input</option>
<option value="CmdDists">Distances: compute NCDist and CS6Dist distances</option>
<option value="CmdVolume">Volume: compute volumes of listed cells</option>
<option value="CmdCmplx">Complex cell: parameters for any S6 vector</option>
</optgroup>
<optgroup label="Database Search">
<option value="CmdSauc">CmdSauc: search SAUC for similar unit cells</option>
</optgroup>
<optgroup label="Graphical Information">
<option value="CmdSella">Sella: apply Sella algorithm</option>
<option value="PlotC3">PlotC3: draw C3 plot of listed cells</option>
<option value="PlotPolar">PlotPolar: draw polar plot of listed cells</option>
<option value="Dirichlet">Dirichlet: draw Dirichlet cell of listed cells</option>
<option value="Follow">Follow: draw results of following various small transitions</option>
<option value="CmdSpectral">Spectral: compare lattices by blurred spectra</option>
</optgroup>
<optgroup label="Output Only">
<option value="CmdGen">Generate cells: Generate cells of a particular type or types</option>
</optgroup>
<optgroup label="Type Conversion">
<option value="CmdInverse">To Inverse: compute reciprocal cells of input cells</option>
<option value="CmdPrim">To Primitive: compute primitive versions of input cells</option>
<option value="CmdToB4">To B4: compute Bravais tetrahedron (B4)</option>
<option value="CmdToC3">To C3: compute complex cell presentation (C3)</option>
<option value="CmdToCell">To Cell: compute H6 side-angle cells (a, b, c, &alpha;, &beta;, &gamma;)</option>
<option value="CmdToG6">To G6: compute G6 version of cells</option>
<option value="CmdToP3">To P3: compute P3 version of cells</option>
<option value="CmdToS6">To S6: compute S6 version of cells</option>
<option value="CmdToS6L">To S6L: compute linearized S6 or Root Invariant version of cells</option>
<option value="CmdToU">To Dirichlet (unsorted): compute unsorted Dirichlet cells (dc7unsrt)</option>
<option value="CmdToV7">To V7: compute V7 version of cells</option>
<option value="CmdToRI">To RI: compute root invariants</option>
<option value="CmdToDC">To DC: compute DC (squared) form</option>
<option value="CmdToD13">To DC13: compute 13-element Delone form</option>
</optgroup>
<optgroup label="Reduction">
<option value="CmdDelone">Delone: compute Selling-reduced primitive cells</option>
<option value="CmdNiggli">Niggli: compute Niggli-reduced primitive cells</option>
<option value="CmdBgaol">BGAOL: Bravais General Analysis of Lattices</option>
<option value="CmdFbgaol">BGAOL, original Fortran version</option>
</optgroup>
<optgroup label="Modify Input">
<option value="CmdLM">Matching:apply Lattice Matching algorithm to listed cells</option>
<option value="CmdPath">Path:compute path between pairs of cells</option>
<option value="CmdPerturb">Perturb:compute perturbed versions of input cells</option>
<option value="CmdS6Refl">S6Reflections:apply S6 reflections to input cells</option>
<option value="CmdScale">Scale: rescale cells to reference cell</option>
<option value="CmdLMP3">P3 Matching: lattice matching in P3</option>
<option value="CmdSort">Sort: needs a SORT SEQ, SORT C3 or SORT RI line</option>
<option value="CmdSuper">Supercells: supercells of order 2, 3 and 4</option>
<option value="CmdP3Asym">P3Asym: inject controlled asymmetry (testing)</option>
</optgroup>
]]])dnl
define([[[STEP]]],[[[<section class="win" id="win_$1">
<div><h2>0$1</h2>
ifelse($1,1,,[[[<label>Source of data<select name="src_$1"><option value="previous">use output from above</option><option value="own">use new input</option></select></label>
]]])<button type="submit">Submit all data</button>
<img class="busy" src="images/progress_small.gif" alt="Running" hidden></div>
<label>Select an operation<select class="op" name="op_$1" size="46">
OPLIST</select></label>
<div class="io">
<div data-op="CmdGen"><label>Number of each type <input type="number" name="ngen_$1" value="1" min="1" max="100"></label>
<label>Lattice type <input name="ltype_$1" value="all" pattern="[A-Za-z0-9]{1,8}"></label></div>
<div data-op="CmdPath"><label>Number of steps in the path <input type="number" name="npath_$1" value="20" min="1" max="1000"></label></div>
<div data-op="CmdPerturb"><label>Number of perturbations <input type="number" name="npert_$1" value="20" min="1" max="1000"></label>
<label>Parts per 1000 <input type="number" name="ppk_$1" value="1" min="1" max="1000"></label></div>
<div data-op="CmdScale"><label>Type of scaled cells <select name="scale_$1"><option value="S6">S6</option><option value="V">Volume</option></select></label></div>
<div data-op="CmdToS6L"><label>Type of linearized S6 <select name="s6l_$1"><option>S6L</option><option>RI</option><option>both</option></select></label></div>
<label>Command-line options<input class="opts" name="opt_$1" maxlength="500" spellcheck="false" placeholder="for example SHOW or LENGTH=7"></label>
<label><input type="checkbox" name="full_$1" value="1"> Full output</label>
<label class="in">Input data<textarea name="data_$1" rows="9" maxlength="20000" spellcheck="false" placeholder="command input ... followed by end"></textarea></label>
Tool Output<pre class="box out">Press submit to process data</pre>
Tool Help<div class="box help"></div>
</div></section>
ifelse($1,8,,[[[<img class="sep" id="sep_$1" src="images/sep5.svg" alt="">
]]])]]])dnl
<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>lrlweb</title><link rel="stylesheet" href="lrlweb.css"><script src="lrlweb.js" defer></script></head><body>
<header class="art">
<img class="tl" src="images/leftcorner.gif" alt=""><img class="dragon" src="images/dragon1a.gif" alt="Sleeping dragon"><img class="tr" src="images/rightcorner.gif" alt="">
<img class="bl" src="images/leftbottomcorner.gif" alt=""><img class="br" src="images/rightbottomcorner.gif" alt="">
</header>
<p><small>Celtic knots by Susan Jones Davis. Sleeping Dragon line art by Gordon Dylan Johnson,
<a href="https://openclipart.org/detail/226147/sleeping-dragon-line-art">openclipart.org</a>.
Timeline image by Elizabeth Kincaid, Elizabeth Kincaid Watercolors.</small></p>
<h1>lrlweb: Lattice Representation Library tools</h1>
<p>Lawrence C. Andrews and Herbert J. Bernstein. <a href="tutorial.html">Tutorial</a>,
<a href="#reference">reference tables and notice</a>, <a href="https://sauc.lbl.gov/">SAUC</a>.
Please read the notice before use.</p>
<p><a class="popup" href="https://sauc.lbl.gov/" target="sauc" rel="noopener">Open SAUC in its own window</a></p>
<!-- RasMol page, not ready yet. Set the address and remove the comment marks to enable.
<p><a class="popup" href="rasmol.html" target="rasmol" rel="noopener">Open RasMol in its own window</a></p>
-->
<form method="post" action="LW_CGIURL/lrlweb.cgi">
<label>Number of operation windows <select name="numops"><option>1</option><option>2</option><option>3</option><option>4</option><option>5</option><option>6</option><option>7</option><option>8</option></select></label>
STEP(1)STEP(2)STEP(3)STEP(4)STEP(5)STEP(6)STEP(7)STEP(8)<label>Number of operation windows <select id="numops2"></select></label>
</form>
define([[[HELP]]],[[[<div id="help_$1" hidden>indir([[[$2]]],,<br />,)</div>
]]])dnl
define([[[lrlwebCHECKINPUT]]],[[[[[[$1]]]]]]dnl
[[[[[[<strong>Command: Check Input</strong>$2]]]]]]dnl
[[[[[[<em><u>Purpose:</u></em> Verify input lattice types and parameters$2]]]]]]dnl
[[[[[[<em><u>Output type:</u></em> Valid input is reported as H<sup>6</sup> unit cell a, b, c, &alpha;, &beta;, &gamma;.$2]]]]]]dnl
[[[[[[Warnings are output for invalid inputs.$2]]]]]]dnl
[[[[[[<em><u>Parameters:</u></em> NA$2]]]]]]dnl
[[[[[[<hr />]]]]]]dnl
[[[[[[lrlweb Data Inputs:  There are 5 types of input lines.]]]]]]dnl
[[[[[[ Except for 'END', they can be combined in any order.$2]]]]]]dnl
[[[[[[ All these are case-insensitive. If a particular input lattice is invalid, it is rejected<br /> with a message.$2]]]]]]dnl
[[[[[[---  RANDOM: Random (valid) unit cell;$2]]]]]]dnl
[[[[[[---  Crystal lattice input: 'A', 'B', 'C',]]]]]]dnl
[[[[[[ 'P', 'R', 'F', 'I' followed by three axis lengths]]]]]]dnl
[[[[[[ and three angles (in degrees);$2]]]]]]dnl
[[[[[[---  semicolon: lines beginning with a semicolon are treated as comments$2]]]]]]dnl
[[[[[[---  Vector Input: g (or v or g6) for G<sup>6</sup> vectors; s (or s6) for S<sup>6</sup>, Delone/Selling scalars,]]]]]]dnl
[[[[[[ C<sup>3</sup> for C<sup>3</sup> input (without parentheses<br />or commas, 'C' would be interpreted as a C-centered unit cell),]]]]]]dnl
[[[[[[ u for unsorted Dirichlet 7-cells.$2]]]]]]dnl
[[[[[[---  END: ends the data input section$2]]]]]]dnl
[[[[[[Examples of unit cell inputs$2]]]]]]dnl
[[[[[[P 10 20 30 90 111 90$2]]]]]]dnl
[[[[[[G 100 400 900 0 -215.02 0$2]]]]]]dnl
[[[[[[S6 0 -107.51 0 7.51 -400 -792.49 $2]]]]]]dnl
[[[[[[; this is a comment$2]]]]]]dnl
[[[[[[end$3]]]]]]dnl
dnl
)dnl
<div id="help_web" hidden><p><b>Output:</b> by default only results are shown: data rows, tables, errors,
warnings and links. Check <i>Full output</i> and submit again to see everything the program printed.
Piping is unaffected: the next window always receives the complete output. [[[HELP]]], SHOW and TEST
always show everything.</p>
<p><b>Command-line options:</b> words separated by spaces, with = for values (for example LENGTH=7).
They apply to this window only, after its other settings. Text containing two hyphens is refused.</p></div>
HELP(NoOp,[[[lrlwebCHECKINPUT]]])dnl
HELP(CmdDelone,[[[lrlweb_CmdDelone]]])dnl
HELP(CmdDists,[[[lrlweb_CmdDists]]])dnl
HELP(CmdGen,[[[lrlweb_CmdGen]]])dnl
HELP(CmdInverse,[[[lrlweb_CmdInverse]]])dnl
HELP(CmdLM,[[[lrlweb_CmdLM]]])dnl
HELP(CmdNiggli,[[[lrlweb_CmdNiggli]]])dnl
HELP(CmdPath,[[[lrlweb_CmdPath]]])dnl
HELP(CmdPerturb,[[[lrlweb_CmdPerturb]]])dnl
HELP(CmdPrim,[[[lrlweb_CmdPrim]]])dnl
HELP(CmdS6Refl,[[[lrlweb_CmdS6Refl]]])dnl
HELP(CmdScale,[[[lrlweb_CmdScale]]])dnl
HELP(CmdSella,[[[lrlweb_CmdSella]]])dnl
HELP(CmdToB4,[[[lrlweb_CmdToB4]]])dnl
HELP(CmdToC3,[[[lrlweb_CmdToC3]]])dnl
HELP(CmdToCell,[[[lrlweb_CmdToCell]]])dnl
HELP(CmdToG6,[[[lrlweb_CmdToG6]]])dnl
HELP(CmdToP3,[[[lrlweb_CmdToP3]]])dnl
HELP(CmdToRI,[[[lrlweb_CmdToRI]]])dnl
HELP(CmdToS6,[[[lrlweb_CmdToS6]]])dnl
HELP(CmdToS6L,[[[lrlweb_CmdToS6L]]])dnl
HELP(CmdToU,[[[lrlweb_CmdToU]]])dnl
HELP(CmdToV7,[[[lrlweb_CmdToV7]]])dnl
HELP(CmdVolume,[[[lrlweb_CmdVolume]]])dnl
HELP(Dirichlet,[[[lrlweb_Dirichlet]]])dnl
HELP(Follow,[[[lrlweb_Follow]]])dnl
HELP(PlotC3,[[[lrlweb_PlotC3]]])dnl
HELP(PlotPolar,[[[lrlweb_PlotPolar]]])dnl
]]])dnl
