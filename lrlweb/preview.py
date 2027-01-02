"""Local preview of lrlweb without Apache. Listens on this machine only."""
import argparse, os, re, subprocess, sys, tempfile
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

HERE = os.path.dirname(os.path.abspath(__file__))
TYPES = {".html": "text/html; charset=utf-8", ".css": "text/css",
         ".js": "text/javascript", ".svg": "image/svg+xml",
         ".gif": "image/gif", ".jpg": "image/jpeg",
         ".txt": "text/plain; charset=utf-8"}

def find_programs(root, names):
    """Newest build of each program under root."""
    suffix = ".exe" if os.name == "nt" else ""
    wanted = {(n + suffix).lower(): n for n in names}
    found = {}
    for folder, _, files in os.walk(root):
        for f in files:
            name = wanted.get(f.lower())
            path = os.path.join(folder, f)
            if name and (name not in found or os.path.getmtime(path) > os.path.getmtime(found[name])):
                found[name] = path
    return found

def run_cgi(root, jobs):
    """Child process: the real CGI, pointed at local programs."""
    import lrlweb_cgi as cgi
    found = find_programs(root, cgi.PROGRAMS.values())
    cgi.JOBS = jobs
    # Each program is run from wherever it was built.
    cgi.BINDIR = ""
    cgi.PROGRAMS = {op: found.get(n, os.path.join(jobs, "missing", n))
                    for op, n in cgi.PROGRAMS.items()}
    sys.stdout.reconfigure(newline="")
    cgi.main()

class Handler(BaseHTTPRequestHandler):
    def local(self):
        host = self.headers.get("Host", "").split(":")[0]
        return host in ("127.0.0.1", "localhost")

    def reply(self, status, ctype, body):
        self.send_response(status)
        self.send_header("Content-Type", ctype)
        self.send_header("Content-Length", str(len(body)))
        self.send_header("X-Content-Type-Options", "nosniff")
        if ctype == "image/svg+xml":  # same rule as the Apache config
            self.send_header("Content-Security-Policy",
                             "default-src 'none'; style-src 'unsafe-inline'; sandbox")
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        path = self.path.split("?")[0].split("#")[0]
        if path == "/":
            path = "/lrlweb/lrlweb.html"
        job = re.fullmatch(r"/lrlweb/jobs/([0-9a-f]{32})/([\w\-][\w.\-]*\.svg)", path)
        page = re.fullmatch(r"/lrlweb/((?:images/)?[\w\-][\w.\-]*)", path)
        target = None
        if job:
            target = os.path.join(self.server.jobs, *job.groups())
        elif page and os.path.splitext(path)[1] in TYPES:
            target = os.path.join(HERE, *page.group(1).split("/"))
        if not (self.local() and target and os.path.isfile(target)):
            return self.reply(404, "text/plain", b"Not found")
        with open(target, "rb") as f:
            self.reply(200, TYPES[os.path.splitext(target)[1]], f.read())

    def do_POST(self):
        size = self.headers.get("Content-Length", "0")
        if not (self.local() and self.path == "/cgi-bin/lrlweb.cgi"
                and size.isdigit() and int(size) <= 100000):
            return self.reply(400, "text/plain", b"Bad request")
        env = dict(os.environ, REQUEST_METHOD="POST", CONTENT_LENGTH=size,
                   HTTP_HOST=self.headers.get("Host", ""),
                   HTTP_ORIGIN=self.headers.get("Origin", ""))
        out = subprocess.run(
            [sys.executable, os.path.abspath(__file__), "--cgi", self.server.jobs,
             "--bin", self.server.root],
            input=self.rfile.read(int(size)), env=env, capture_output=True, timeout=120).stdout
        head, _, body = out.partition(b"\r\n\r\n")
        fields = dict(line.split(": ", 1) for line in head.decode().split("\r\n") if ": " in line)
        self.reply(int(fields.get("Status", "500")[:3]),
                   fields.get("Content-Type", "text/plain"), body)

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--bin", default=os.path.dirname(HERE), help="where to look for programs")
    ap.add_argument("--port", type=int, default=8080)
    ap.add_argument("--cgi", help=argparse.SUPPRESS)
    args = ap.parse_args()
    if args.cgi:
        return run_cgi(args.bin, args.cgi)
    import lrlweb_cgi
    names = set(lrlweb_cgi.PROGRAMS.values())
    missing = sorted(names - set(find_programs(args.bin, names)))
    if missing:
        print("Not built, so not available:", ", ".join(missing))
    with tempfile.TemporaryDirectory() as jobs, \
            ThreadingHTTPServer(("127.0.0.1", args.port), Handler) as server:
        server.jobs, server.root = jobs, os.path.abspath(args.bin)
        print("Open http://127.0.0.1:%d/lrlweb/lrlweb.html  (Ctrl-C stops)" % args.port)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass

if __name__ == "__main__":
    main()
