# lrlweb build. MODE is picked from the machine: mac (user mode) or centos (root).
#   make programs      compile the lattice programs (as an ordinary user)
#   make install       Mac: as yourself.  CentOS: sudo make install
MODE ?= $(if $(filter Darwin,$(shell uname -s)),mac,centos)

ifeq ($(MODE),mac)
BREW       ?= /opt/homebrew
WWW        ?= $(BREW)/var/www
HTDOCS     ?= $(WWW)/lrlweb
CGIDIR     ?= $(WWW)/cgi-bin
BINDIR     ?= $(BREW)/var/lrlweb/bin
CONFDIR    ?= $(BREW)/etc/httpd/extra
COUNTDIR   ?= $(BREW)/var/lrlweb/count
FLANG      ?= $(BREW)/bin/flang
PYTHON     ?= $(BREW)/bin/python3
else
HTDOCS     ?= /var/www/html/lrlweb
CGIDIR     ?= /var/www/cgi-bin
BINDIR     ?= /usr/local/libexec/lrlweb
CONFDIR    ?= /etc/httpd/conf.d
COUNTDIR   ?= /var/lib/lrlweb
PYTHON     ?= /usr/bin/python3
APACHEUSER ?= apache
FLANG      ?= $(shell command -v flang || command -v flang-new)
endif

COUNTER ?= yes
SRC   ?= ..
BUILD ?= $(SRC)/build
CMAKE ?= cmake
M4     = m4 -DLW_PYTHON=$(PYTHON) -DLW_HTDOCS=$(HTDOCS) -DLW_BINDIR=$(BINDIR) -DLW_CGIDIR=$(CGIDIR) -DLW_COUNTDIR=$(COUNTDIR)
PROGS  = CmdDists CmdSauc CmdVolume CmdSella PlotC3 PlotPolar Dirichlet Follow CmdGen \
         CmdInverse CmdPrim CmdToB4 CmdToC3 CmdToCell CmdToG6 CmdToP3 CmdToS6 CmdToS6L \
         CmdToU CmdToV7 CmdDelone CmdNiggli CmdLMS6 CmdPath CmdPerturb CmdS6Refl CmdScale \
         CmdBgaol CmdFbgaol fbgaol CmdCmplx CmdSpectral CmdToRI CmdToDC CmdToD13 CmdLMP3 CmdSort CmdSuper CmdP3Asym

all: lrlweb.html lrlweb.cgi lrlcount.cgi lrlweb.conf

lrlweb.html: lrlweb.m4 Command_Help.m4 reference.html newhelp.html FORCE
	$(M4) lrlweb.m4 > $@
	cat newhelp.html reference.html >> $@
lrlweb.cgi: lrlweb.m4 FORCE
	$(M4) -DLW_TARGET=cgi lrlweb.m4 > $@
	chmod 755 $@
lrlcount.cgi: lrlweb.m4 FORCE
	$(M4) -DLW_TARGET=count lrlweb.m4 > $@
	chmod 755 $@
lrlweb.conf: lrlweb.m4 FORCE
	$(M4) -DLW_TARGET=apache lrlweb.m4 > $@

# Files for the Windows preview (no m4 there); run "make preview" and check them in.
preview: lrlweb.html lrlweb_cgi.py
lrlweb_cgi.py: lrlweb.m4 FORCE
	$(M4) -DLW_TARGET=cgi lrlweb.m4 > $@

programs:
	@test -x "$(FLANG)" || { echo "flang not found; pass FLANG=/path/to/flang"; exit 1; }
	FC=$(FLANG) $(CMAKE) -S $(SRC) -B $(BUILD) -DCMAKE_BUILD_TYPE=Release -DCMDFBGAOL_FBGAOL_EXE=$(BINDIR)/fbgaol
	$(CMAKE) --build $(BUILD) -j 4 --target $(PROGS)

check-user:
ifeq ($(MODE),mac)
	@test `id -u` -ne 0 || { echo "On the Mac, run make install without sudo."; exit 1; }
else
	@test `id -u` -eq 0 || { echo "On CentOS, run: sudo make install"; exit 1; }
endif

install: check-user all
	install -d -m 755 $(HTDOCS) $(HTDOCS)/jobs $(HTDOCS)/images $(CGIDIR) $(BINDIR) $(CONFDIR)
	install -m 644 lrlweb.html lrlweb.css lrlweb.js tutorial.html gpl.txt lgpl.txt $(HTDOCS)/
	install -m 644 images/* $(HTDOCS)/images/
	install -m 755 lrlweb.cgi $(CGIDIR)/
	install -m 644 lrlweb.conf $(CONFDIR)/
	for p in $(PROGS); do f=$$(find $(BUILD) -type f -name $$p -perm -u+x | head -1); \
	  test -n "$$f" || { echo missing $$p; exit 1; }; install -m 755 $$f $(BINDIR)/; done
ifeq ($(MODE),centos)
	chown $(APACHEUSER) $(HTDOCS)/jobs
	if command -v selinuxenabled >/dev/null && selinuxenabled; then \
	  semanage fcontext -a -t httpd_sys_rw_content_t "$(HTDOCS)/jobs(/.*)?" || \
	  semanage fcontext -m -t httpd_sys_rw_content_t "$(HTDOCS)/jobs(/.*)?"; \
	  restorecon -R $(HTDOCS) $(CGIDIR)/lrlweb.cgi $(BINDIR); fi
endif
ifeq ($(COUNTER),yes)
	install -m 755 lrlcount.cgi $(CGIDIR)/
	install -d -m 700 $(COUNTDIR)
ifeq ($(MODE),centos)
	chown $(APACHEUSER) $(COUNTDIR)
	if command -v selinuxenabled >/dev/null && selinuxenabled; then \
	  semanage fcontext -a -t httpd_sys_rw_content_t "$(COUNTDIR)(/.*)?" || \
	  semanage fcontext -m -t httpd_sys_rw_content_t "$(COUNTDIR)(/.*)?"; \
	  restorecon -R $(COUNTDIR) $(CGIDIR)/lrlcount.cgi; fi
endif
else
	rm -f $(CGIDIR)/lrlcount.cgi
endif

clean:
	rm -f lrlweb.html lrlweb.cgi lrlcount.cgi lrlweb.conf

FORCE:
