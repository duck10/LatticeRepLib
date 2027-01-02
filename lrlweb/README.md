# lrlweb

This directory lives in the LatticeRepLib repo (otherwise pass SRC=/path/to/LatticeRepLib).
Both machines serve http://HOST/lrlweb/lrlweb.html and /cgi-bin/lrlweb.cgi.

## MacBook Pro (user mode)

    brew install httpd cmake python flang
    make programs
    make install

Once, in /opt/homebrew/etc/httpd/httpd.conf, uncomment the `LoadModule cgi_module` line
inside `<IfModule mpm_prefork_module>`, check that headers_module is loaded, and add:

    Include /opt/homebrew/etc/httpd/extra/lrlweb.conf

Then `brew services restart httpd` and open http://localhost:8080/lrlweb/lrlweb.html

## CentOS (production, viper)

    make programs
    sudo make install
    sudo apachectl configtest && sudo systemctl reload httpd

Needs a C++17 compiler and CMake 3.24 or later (`CMAKE=/path/to/cmake`; on CentOS 7 also devtoolset),
plus `semanage` if SELinux is on. Serve the site over HTTPS, as for SAUC.

SAUC's DEPLOYED_VERSION and shebang suggest viper may use an Apache from the cctbx_xfel
conda environment. If so, pass that server's CONFDIR, APACHEUSER and PYTHON to make.

## Visit counter

Installed by default; `COUNTER=no` leaves it out (and removes it). The count is kept in
`COUNTDIR`, outside the web tree, and survives reinstalling. One address counts at most once
an hour, and other web sites cannot add visits from their visitors' browsers. A determined
person using many addresses could still inflate it, as with any public counter. Behind a
reverse proxy all visitors share one address. Addresses are kept only as keyed hashes, with
the key replaced daily. The preview has no counter.

## HTTPS

In the HTTPS virtual host (not here, because it applies to the whole host name) set

    Header always set Strict-Transport-Security "max-age=31536000"

and redirect HTTP to HTTPS. `ServerTokens Prod`, `ServerSignature Off` and
`TraceEnable Off` are also worth setting server-wide.

## Fortran

FBGAOL is built with flang. On CentOS install a flang package if your release has one,
or pass `FLANG=/path/to/flang` to `make programs`.

## Windows preview (Visual Studio)

No Apache, m4 or WSL needed, only Python 3.

1. Build the solution in Visual Studio (Release, x64).
2. In a terminal in the `lrlweb` folder: `py preview.py`
3. Open http://127.0.0.1:8080/lrlweb/lrlweb.html

The newest `.exe` of each name under the repo is used; `--bin DIR` searches elsewhere.
This is for previewing on your own machine only. It has no run limits beyond a timeout.
After editing `lrlweb.m4`, run `make preview` on a Mac or Linux and commit the results.
