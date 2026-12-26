#include <cmath>
#include <iostream>
#include <vector>
#include <cstdio>
#include <string>
#include <sstream>
#include <stdexcept>

#include "CmdFbgaolControls.h"
#include "ProgramSetup.h"
#include "run_command.h"
#include "fortran_g.hpp"

static const double pi = 4.0 * atan(1.0);

const std::vector<double> sigmas_default =
      { .2, .2, .2, .3, .3, .3};

std::vector<std::string> errors;

void proc_bgaol(const LatticeCell& cell, BgaolControls& controls) {

   int ii;
   char buffer[6 * 32];  // ample space for six formatted doubles

   const std::string lattice = cell.getLatticeType();
   const double a = cell.getCell()[0];
   const double b = cell.getCell()[1];
   const double c = cell.getCell()[2];
   const double alpha = cell.getCell()[3] * 180.0 / pi;
   const double beta  = cell.getCell()[4] * 180.0 / pi;
   const double gamma = cell.getCell()[5] * 180.0 / pi;
#if defined(FBGAOL_EXE_PATH)
  // set by CMakeLists.txt to the fbgaol built from ../FBGAOL
  const std::string bgaolpath = FBGAOL_EXE_PATH;
#elif defined(_WIN32)
  const std::string bgaolpath = "../FBGAOL/fbgaol.exe";
#else
  const std::string bgaolpath = "../FBGAOL/fbgaol";
#endif

   std::snprintf(buffer, sizeof(buffer),
              "%.10g %.10g %.10g %.10g %.10g %.10g",
              a, b, c, alpha, beta, gamma);

   //std::cout << "buffer" << buffer << std::endl;

   std::string cv = buffer;

   std::vector<double> sigmas = controls.getSigmas();

   //std::cout << "sigmas.empty()" << sigmas.empty() << std::endl;  

   if (sigmas.empty()){
      for (ii=0; ii<6; ii++) {
        sigmas.push_back(sigmas_default[ii]);
      }
   }

   // std::cout << "; sigmas " ;
   // for (ii=0; ii < sigmas.size(); ii++) {
   //    std::cout << sigmas[ii];
   //}
   //std::cout << std::endl;

   std::vector<std::string> errors;

   for (ii=0; ii < 6; ii++) {;
      if (static_cast<size_t>(ii) < sigmas.size() && sigmas[ii] >= 0.) 
        errors.push_back(fortran_g(sigmas[ii],12,3));
   }

   // FBGAOL reads its input line by line (see INPCEL in fbgaol.f90):
   //    [compact]            optional header line(s), in any order
   //    <lattice symbol>     as soon as this line is read, the header ends
   //    <a b c alpha beta gamma>
   //    <six errors>
   // "compact" must be on a line of its own and must NOT be followed by a
   // blank line; a blank line is taken as the lattice-symbol line.
   std::string stdin_text = std::string(controls.showCompactOutput() ? "compact\n" : "") +
         lattice + "\n" + cv + "\n" +
         errors[0]+" "+errors[1]+" "+errors[2]+" "+
         errors[3]+" "+errors[4]+" "+errors[5] +"\n";

   if (controls.shouldShowDetails()) {
      std::cout << "; stdin_text for BGAOL:\n";
      std::istringstream lines(stdin_text);
      std::string line;
      while (std::getline(lines, line)) std::cout << ";   " << line << "\n";
   }

   Result r = run_command(bgaolpath, {}, stdin_text, false);

   if (r.exit_code != 0) {
        std::cerr << "Command failed, exit code " << r.exit_code << '\n';
        return;
   }

   std::cout << ";BGAOL output:\n" << r.stdout_text;

}

int main(int argc, char* argv[])
{
   std::cout << "; CmdBGAOL" << std::endl;

   try {
      WebIO webio(argc, argv, "CmdBGAOL", 0);

      BgaolControls controls;
      controls.setWebRun(webio.m_hasWebInstructions);

      const BasicProgramInput<BgaolControls> dc_setup(argc, argv, "CmdBGAOL", controls);

      if (dc_setup.getInputList().empty()) {
         throw std::runtime_error("; No input vectors provided");
      }

      if (controls.shouldShowControls()) {
         std::cout << controls << std::endl;
      }

      for (const auto& input : dc_setup.getInputList()) {
         if ( controls.shouldShowDetails())
         {
            std::cout << ";CmdBGAOL " << input;
         }
         proc_bgaol(input, controls);
      }

      return 0;
   }

   catch (const std::exception& e) {
      std::cout << "; An error occurred: " << e.what() << std::endl;
      return 1;
   }
 }
