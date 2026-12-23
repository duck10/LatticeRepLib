// Fortran Gw.d formatting of a double into a std::string.
// Portable: needs only <cstdio>/<cmath>/<string> (C++11); no <format>, no to_chars.
// #include "fortran_g.hpp"
// std::string s = fortran_g(3.185);        // "    3.19    "  (G12.3)
// std::string t = fortran_g(x, 12, 3);     // w and d are parameters
// Thanks to claude.ai
#pragma once
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>

inline std::string fortran_g(double x, int w = 12, int d = 3)
{
    auto rjust = [w](const std::string& s) {
        return (int)s.size() > w ? std::string(w, '*')
                                 : std::string(w - s.size(), ' ') + s;
    };
    if (std::isnan(x)) return rjust("NaN");
    if (std::isinf(x)) return rjust(x < 0 ? "-Infinity" : "Infinity");

    char buf[512];
    // d significant digits, correctly rounded: gives the decimal exponent
    // AFTER rounding (so 999.6 with d=3 is seen as 1.00e+03, as Fortran does).
    std::snprintf(buf, sizeof buf, "%.*e", d - 1, x);
    std::string e_form(buf);
    const std::size_t epos = e_form.find('e');
    const int e10 = std::atoi(e_form.c_str() + epos + 1);   // x ~ m * 10^e10, 1<=m<10

    const bool in_f_range = (x == 0.0) || (e10 >= -1 && e10 <= d - 1);
    if (in_f_range) {
        // 0.1 <= |x| < 10^d  ->  F(w-4).(d-k), then 4 blanks
        const int k        = (x == 0.0) ? 1 : e10 + 1;
        const int decimals = d - k;
        std::snprintf(buf, sizeof buf, "%.*f", decimals, x);
        std::string s(buf);
        if (decimals == 0) s += '.';                        // Fortran keeps the point
        std::string f = (int)s.size() > w - 4 ? std::string(w - 4, '*')
                                              : std::string(w - 4 - s.size(), ' ') + s;
        return f + "    ";
    }
    // Otherwise Ew.d :  [-]0.ddd E+ee
    std::string digits;
    for (std::size_t i = (x < 0 ? 1 : 0); i < epos; ++i)
        if (e_form[i] != '.') digits += e_form[i];
    const int ex = e10 + 1;                                  // 0.ddd form
    char eb[16];
    if (std::abs(ex) <= 99) std::snprintf(eb, sizeof eb, "E%c%02d", ex < 0 ? '-' : '+', std::abs(ex));
    else                    std::snprintf(eb, sizeof eb, "%c%03d",  ex < 0 ? '-' : '+', std::abs(ex));
    return rjust(std::string(x < 0 ? "-" : "") + "0." + digits + eb);
}

