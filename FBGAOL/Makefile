#
#  Makefile for FBGAOL
#
#  Herbert J. Bernstein, 11 Riverside Drive, Apt 5UE, New York, NY 10023-1318 USA.
#  Lawrence C. Andrews, 11533 NE 118th St, #200, Kirkland, WA 98034-7111 USA.
#
#  1 July 2012
#  Rev 5 November 2012
#  Rev 17 December 2026
#
#  THIS THE OLD VERSION of BGAOL WRITTEN IN FORTRAN, WHICH HAS BEEN
#  REPLACED BY A C++ VERSION, SO THIS EXECUTABLE IS NOW CALLED fbgaol
#
#  Modify the following definitions for your system
#
#  HTTPDSERVER is the name of the server on which the
#  installation is being made
#
#  *************************************************
#  *** YOU MUST CHANGE THIS DEFINITION TO PERMIT ***
#  ***              REMOTE ACCESS                ***
#  *************************************************
#
HTTPDSERVER	?=	HOST.DOMAIN/~$(USER)
#
#  SEARCHURL IS THE URL FOR NEW SEARCH
#
SEARCHURL	?=	http://$(HTTPDSERVER)/fbgaol#search
#
#  BINDEST is the installation directory for the executable
#  of fbgaol
BINDEST		?=	$(HOME)/bin
#
#  CGIBIN is the installation directory for the cgi-bin script
#  iterate.csh
CGIBIN		?=	$(HOME)/public_html/cgi-bin
#
#  CGIBINEXT is the external name of the directory for the
#  cgi-bin script fbgaol.csh
CGIBINEXT	?=	/cgi-bin
#
#  CGIMETHOD is either GET or POST
#
CGIMETHOD	?=	POST
#
#  HTDOCS is the installation directory for the HTML document
#  fbgaol.html
HTDOCS		?=	$(HOME)/public_html/fbgaol
#
#  HTDOCSEXT is the external name of the directory for the 
#  HTML document fbgaol.html
HTDOCSEXT   ?=   /fbgaol
#
#
#  Default compile flag definition to select debug mode under unix
#FFLAGS	=	-g
FFLAGS	?=	-g -O3
FC	?=	flang
#
#  For IBM AIX xlf compilation with full optimization try this
#FFLAGS	=	-O3 -qstrict
#FC	=	xlf
#
#
#
#
#  You should not have to edit below this line
#********************************************************************
#
#
# mathscribe is used by the web page to set formulae
#
MATHSCRIBEVERSION ?= 0.2.0
MATHSCRIBEPATH ?= mathscribe-$(MATHSCRIBEVERSION)
MATHSCRIBETARBALL ?= $(MATHSCRIBEPATH).tar.gz
MATHSCRIBETARBALLURL ?= http://downloads.sf.net/iterate/$(MATHSCRIBETARBALL)
MATHSCRIBEURL = http://$(HTTPDSERVER)$(HTDOCSEXT)/$(MATHSCRIBEPATH)

#
# FBGAOL URLS
#
FBGAOLVERSION = 1.2
FBGAOLTARBALLURL = http://downloads.sf.net/iterate/fbgaol-$(FBGAOLVERSION).tar.gz
FBGAOLZIPURL = http://downloads.sf.net/iterate/fbgaol-$(FBGAOLVERSION).zip


CGIPATH		?=	http://$(HTTPDSERVER)$(CGIBINEXT)
BINPATH		?=	$(BINDEST)/fbgaol
HTFLAGS 	=	-DCGIBIN=$(CGIPATH) \
		-DHTTPDSERVER=$(HTTPDSERVER) \
		-DMATHSCRIBEURL=$(MATHSCRIBEURL) \
		-DFBGAOLTARBALLURL=$(FBGAOLTARBALLURL) \
		-DFBGAOLZIPURL=$(FBGAOLZIPURL) \
		-DCGIMETHOD=$(CGIMETHOD) \
		-DHTDOCS=$(HTDOCS)
		


#
#
edit:	
		@/bin/echo "**************************************"
		@/bin/echo "* You must edit Makefile before      *"
		@/bin/echo "* installing FBGAOL                   *"
		@/bin/echo "**************************************"
		@/bin/echo "You must define the following in Makefile"
		@/bin/echo "or as environment variables:"
		@/bin/echo ""
		@/bin/echo "HTTPDSERVER ---- currently:" $(HTTPDSERVER)
		@/bin/echo "SEARCHURL ------ currently:" $(SEARCHURL)
		@/bin/echo "BINDEST -------- currently:" $(BINDEST)
		@/bin/echo "HTDOCS  -------- currently:" $(HTDOCS)
		@/bin/echo "CGIPATH  ------- currently:" $(CGIPATH)
		@/bin/echo "CGIMETHOD ------ currently:" $(CGIMETHOD)
		@/bin/echo "FC  ------------ currently:" $(FC)
		@/bin/echo "FFLAGS  -------- currently:" $(FFLAGS)
		@/bin/echo ""
		@/bin/echo "**************************************"
		@/bin/echo "* Then:                              *"
		@/bin/echo "*     make edit_done                 *"
		@/bin/echo "*     make install                   *"
		@/bin/echo "**************************************"
#
edit_done:	fbgaol fbgaol.html fbgaol.csh
		touch edit
#
clean:
		-@rm -f edit
		-@rm -f fbgaol.html
		-@rm -f bgaol
		-@rm -f fbgaol
		-@rm -f *.o
		-@rm -f fbgaol.csh
		-@rm -f *.bak
		-@rm -f testcases/FBGAOL_tests*_cur
		-@rm -f testcases/fbgaol_tests.diff
		-@rm -f lexorder_mod.mod
#
fbgaol.html:	fbgaol.html.m4 Makefile $(MATHSCRIBEPATH)
		m4 -d $(HTFLAGS) < fbgaol.html.m4 > fbgaol.html
#
fbgaol.csh:	fbgaol.csh.m4 Makefile
		m4 -DSEARCHURL=$(SEARCHURL) \
		-DBINPATH=$(BINPATH) \
		-DSEARCHURL=$(SEARCHURL)\
		-DCGIMETHOD=$(CGIMETHOD)\
		-DHTDOCS=$(HTDOCS)\
		< fbgaol.csh.m4 > fbgaol.csh
#
install:	edit_done fbgaol fbgaol.csh fbgaol.html \
		$(MATHSCRIBEPATH)
		-mkdir -p $(BINDEST)
		-mkdir -p $(CGIBIN)
		-mkdir -p $(HTDOCS)
		chmod 755 fbgaol
		chmod 755 fbgaol.csh
		cp fbgaol $(BINDEST)
		cp fbgaol.csh $(CGIBIN)
		chmod 755 $(CGIBIN)/fbgaol.csh
		cp fbgaol.html $(HTDOCS)
		ln -f -s $(HTDOCS)/fbgaol.html $(HTDOCS)/index.html
		cp -r $(MATHSCRIBEPATH) $(HTDOCS)/$(MATHSCRIBEPATH)

#		
lexorder.o:	lexorder.f90
		$(FC) $(FFLAGS) -c lexorder.f90

MKGAOL.o:	MKGAOL.FOR
		$(FC) $(FFLAGS) -c MKGAOL.FOR

MKREFL.o:	MKREFL.FOR
		$(FC) $(FFLAGS) -c MKREFL.FOR

E3TOG6.o:	E3TOG6.FOR
		$(FC) $(FFLAGS) -c E3TOG6.FOR

near6.o:	near6.for
		$(FC) $(FFLAGS) -c near6.for

NEAR.o:		NEAR.FOR
		$(FC) $(FFLAGS) -c NEAR.FOR

fbgaol:		fbgaol.f90 lexorder.o MKGAOL.o MKREFL.o E3TOG6.o near6.o NEAR.o
		$(FC) $(FFLAGS) -o fbgaol lexorder.o MKGAOL.o MKREFL.o \
		E3TOG6.o near6.o NEAR.o fbgaol.f90
		cp fbgaol bgaol

tests:		testcases/FBGAOL-cF.in \
		testcases/fbgaol_tests_orig \
		testcases/case01.in \
		testcases/case02.in \
		testcases/case03.in \
		testcases/case04.in \
		testcases/case05.in \
		testcases/case06.in \
		testcases/case07.in \
		testcases/case08.in \
		testcases/case09.in \
		testcases/case10.in \
		testcases/case11.in \
		testcases/case12.in \
		testcases/case13.in \
		testcases/case14.in \
		testcases/case15.in \
		testcases/case16.in \
		testcases/case17.in \
		testcases/case18.in \
		testcases/case19.in \
		testcases/case20.in \
		testcases/case21.in \
		testcases/case22.in \
		testcases/case23.in \
		testcases/case24.in \
		testcases/case25.in \
		testcases/case26.in \
		testcases/case27.in \
		testcases/case28.in \
		testcases/case29.in \
		testcases/case30.in \
		testcases/case32.in \
		testcases/case33.in \
		testcases/case34.in \
		testcases/case35.in \
		testcases/case36.in \
		testcases/case37.in \
		testcases/case38.in \
		testcases/case39.in \
		testcases/case40.in \
		testcases/case41.in \
		testcases/case42.in \
		testcases/case43.in \
		testcases/fbgaol_tests.diff

$(MATHSCRIBETARBALL):
		wget http://downloads.sf.net/iterate/$(MATHSCRIBETARBALL)

$(MATHSCRIBEPATH): $(MATHSCRIBETARBALL)
		gunzip < $(MATHSCRIBETARBALL) | tar xvf -
		chmod -R 755 $(MATHSCRIBEPATH)
		touch $(MATHSCRIBEPATH)

