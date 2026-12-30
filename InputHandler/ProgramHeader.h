#ifndef PROGRAMHEADER_H
#define PROGRAMHEADER_H

// ---------------------------------------------------------------------------
// ShowProgramHeader -- prints a short banner giving the program name, the
// date/time the program is being RUN, and the date/time the executable was
// COMPILED (from the compiler-supplied __DATE__/__TIME__ macros). Every
// program's HELP text and TEST output start with it, so a saved output
// always says when it was made and from which build. ASCII only.
// (Moved from CmdLMP3/Programheader.h to InputHandler, Dec 2026.)
//
// No <format>: GCC 11 and 12 (Rocky 9, Debian 12) do not have it. The run
// date is worked out from std::chrono::system_clock by integer arithmetic
// (days since 1970-01-01 to year-month-day), so no C runtime time function
// (gmtime, localtime) is needed either, and the result is the same on every
// compiler.
// ---------------------------------------------------------------------------

#include <chrono>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

// "yyyy-mm-dd hh:mm:ss" (UTC) for a count of seconds since 1970-01-01 00:00:00 UTC.
// The day count is converted with the civil-from-days method (H. Hinnant,
// "chrono-Compatible Low-Level Date Algorithms"), valid for any date after 1970.
inline std::string UtcDateTimeString(const long long secondsSinceEpoch) {
   const long long days = secondsSinceEpoch / 86400;
   const long long secondsOfDay = secondsSinceEpoch % 86400;

   const long long z = days + 719468;
   const long long era = z / 146097;
   const long long dayOfEra = z - era * 146097;
   const long long yearOfEra = (dayOfEra - dayOfEra / 1460 + dayOfEra / 36524 - dayOfEra / 146096) / 365;
   const long long dayOfYear = dayOfEra - (365 * yearOfEra + yearOfEra / 4 - yearOfEra / 100);
   const long long mp = (5 * dayOfYear + 2) / 153;
   const long long day = dayOfYear - (153 * mp + 2) / 5 + 1;
   const long long month = (mp < 10) ? mp + 3 : mp - 9;
   const long long year = yearOfEra + era * 400 + ((month <= 2) ? 1 : 0);

   std::ostringstream oss;
   oss << std::setfill('0')
      << std::setw(4) << year << "-" << std::setw(2) << month << "-" << std::setw(2) << day << " "
      << std::setw(2) << secondsOfDay / 3600 << ":"
      << std::setw(2) << (secondsOfDay / 60) % 60 << ":"
      << std::setw(2) << secondsOfDay % 60;
   return oss.str();
}

// one header line: ";   <label padded to 23>: <value>"
inline std::string ProgramHeaderLine(const std::string& label, const std::string& value) {
   std::ostringstream oss;
   oss << ";   " << std::left << std::setw(23) << label << ": " << value;
   return oss.str();
}

inline void ShowProgramHeader(const std::string& programName) {
   // Run date/time (current, UTC, from the system clock), shown in UTC so the
   // stamp is unambiguous regardless of machine time zone/DST.
   const long long runSeconds = static_cast<long long>(
      std::chrono::duration_cast<std::chrono::seconds>(
         std::chrono::system_clock::now().time_since_epoch()).count());
   const std::string runDateStr = UtcDateTimeString(runSeconds);

   // Compile date/time, reformatted from __DATE__ ("Mmm dd yyyy") and
   // __TIME__ ("hh:mm:ss") into the same yyyy-mm-dd style as the run date,
   // so the two lines are easy to compare at a glance. __DATE__ has a fixed,
   // guaranteed layout (3-char month, space-padded 2-digit day, 4-digit
   // year), so it is parsed directly by position rather than with sscanf.
   static const std::string MONTHS =
      "JanFebMarAprMayJunJulAugSepOctNovDec";
   const std::string compileDate(__DATE__);
   const std::string monthStr = compileDate.substr(0, 3);
   const std::string dayStr = compileDate.substr(4, 2);
   const std::string yearStr = compileDate.substr(7, 4);

   const int compileMonth = static_cast<int>(MONTHS.find(monthStr)) / 3 + 1;
   const int compileDay = std::atoi(dayStr.c_str());  // atoi tolerates the leading space for days < 10

   std::ostringstream compile;
   compile << yearStr << "-" << std::setfill('0') << std::setw(2) << compileMonth
      << "-" << std::setw(2) << compileDay << " " << __TIME__;
   const std::string compileDateStr = compile.str();
   const std::string sourceStr("Andrews and Bernstein, 2026");

   // every line starts with ';', like the programs' other comment output
   const std::string border = "; " + std::string(68, '=');
   std::cout << border << std::endl;
   std::cout << ";   " << programName << std::endl;
   std::cout << ProgramHeaderLine("Run date (UTC)", runDateStr) << std::endl;
   std::cout << ProgramHeaderLine("Compiled (local time)", compileDateStr) << std::endl;
   std::cout << ProgramHeaderLine("Authors", sourceStr) << std::endl;
   std::cout << border << std::endl;
   std::cout << ";" << std::endl;
}

#endif // PROGRAMHEADER_H
