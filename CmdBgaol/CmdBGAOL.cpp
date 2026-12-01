#include <cmath>
#include <iostream>
#include <vector>
#include <cstdio>
#include <string>

#include "CmdBgaolControls.h"
#include "ProgramSetup.h"
#include "run_command.h"

static const double pi = 4.0 * atan(1.0);

void proc_bgaol(const LatticeCell& cell, BgaolControls& controls) {

   char buffer[6 * 32];  // ample space for six formatted doubles

   const std::string lattice = cell.getLatticeType();
   const double a = cell.getCell()[0];
   const double b = cell.getCell()[1];
   const double c = cell.getCell()[2];
   const double alpha = cell.getCell()[3] * 180.0 / pi;
   const double beta  = cell.getCell()[4] * 180.0 / pi;
   const double gamma = cell.getCell()[5] * 180.0 / pi;
#ifdef _WIN32
  const std::string bgaolpath = "../BGAOL/bgaol.exe";
#else
  const std::string bgaolpath = "../BGAOL/bgaol";
#endif

   std::snprintf(buffer, sizeof buffer,
              "%12.3g %12.3g %12.3g %12.3g %12.3g %12.3g",
              a, b, c, alpha, beta, gamma);

   std::string cv = buffer;

   const std::vector<double> sigmas = controls.getSigmas();

   Result r = run_command(
         bgaolpath,
         {},
         lattice + "\n"+  cv + "\n" +".2 .2 .2 .3 .3 .3" +"\n",
         false);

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

      const BasicProgramInput<BgaolControls> dc_setup("CmdBGAOL", controls);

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
