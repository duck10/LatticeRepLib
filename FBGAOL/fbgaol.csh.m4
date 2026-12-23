`#!/bin/csh
# fbgaol.csh
#
# Herbert J. Bernstein, 11 Riverside Drive, Apt 5UE, New York, NY 10023-1317 USA
# Lawrence C. Andrews, 11533 NE 118th St, #200, Kirkland, WA 98034-7111 USA
#
# 19 December 2026
#
# This is a service script for the fbgaol.html web page
# It must be placed in an appropriate cgi-bin directory on
# the server pointed to by fbgaol.html
#
#
# Set the following to the best available search URL
set searchurl="'SEARCHURL()`"
#
# To operate correctly, the programs tr and sed must be in the
# default path and the /bin/echo version of echo must follow
# system V conventions sufficiently to produce an empty line
# call, below
#
/bin/echo "Content-type: text/html"
/bin/echo 
echo "<head>"
echo "<title>Fortran Bravais General Identification of Lattices (FBGAOL)"
echo "</title>"
echo "</head>"
echo ''`<body><font face="Arial,Helvetica,Times">''`
'ifelse(CGIMETHOD(),`GET',`echo $QUERY_STRING |')` tr ''`\&''` ''`\n''`  |sed "s/^./set &/" | sed "s/%2B/+/g" > /tmp/outstr$$
#cat /tmp/outstr$$
source /tmp/outstr$$
rm /tmp/outstr$$
echo "<h3 align=center>Bravais General Identification of Lattices (FBGAOL)</h3>"
echo ''`<p><center>''`
echo ''`| <a href="#results">GO TO RESULTS</a>''`
echo ''`| <a href="''`${searchurl}''`">NEW SEARCH</a> |</center><p>''`
echo "<hr />"
echo ${Centering}. > /tmp/instr$$
echo "<P>| Centering: " $Centering 
echo $A $B $C $Alpha $Beta $Gamma >>/tmp/instr$$
echo "| Cell: " $A $B $C $Alpha $Beta $Gamma
echo $sigA $sigB $sigC $sigAlpha $sigBeta $sigGamma >>/tmp/instr$$
echo "n" >> /tmp/instr$$
echo "n" >> /tmp/instr$$
echo "y" >> /tmp/instr$$
echo "y" >> /tmp/instr$$
echo "q" >> /tmp/instr$$
echo "| Sigmas: " $sigA $sigB $sigC $sigAlpha $sigBeta $sigGamma "|"
echo ''`<p><hr /><p><h3><a href="#results">Results</a> of FBGAOL Run</h3>''`
setenv ITERATE_QUERY NO
setenv OUTPUT_STYLE $OutputStyle
echo "<PRE>"
'BINPATH()` < /tmp/instr$$
rm /tmp/instr$$
#cat /tmp/instr$$ 
echo "</pre>"
echo "<hr />"
echo ''`<p><center>''`
echo ''`| <a href="#results">GO TO RESULTS</a>''`
echo ''`| <a href="''`${searchurl}''`">NEW SEARCH</a> |</center><p>''`
echo "</font>"
echo "</body>"'
