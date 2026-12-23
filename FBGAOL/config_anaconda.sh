#!/bin/sh
host_name=anaconda.lbl.gov4
HTTPDSERVER=${host_name};export HTTPDSERVER
SEARCHURL=http://${host_name}/fbgaol;export SEARCHURL
CGIPATH=http://${host_name}/cgi-bin/;export CGIPATH
BINDEST=/var/www/cgi-bin; export BINDEST
CGIBIN=$BINDEST; export CGIBIN
FC="flang"; export FC
FFLAGS="-O3"; export FFLAGS
CGIBINEXT=/cgi-bin; export CGIBINEXT
CGIMETHOD=POST; export CGIMETHOD
HTDOCS=/var/www/html/fbgaol; export HTDOCS
HTDOCSEXT=/fbgaol; export HTDOCSEXT

