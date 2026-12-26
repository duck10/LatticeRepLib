// Modified InputHandler.h - move lattice handling methods to public

#ifndef INPUT_HANDLER_H
#define INPUT_HANDLER_H

#include "CommandSystem.h"
#include "LatticeCell.h"
#include "WebIO.h"
#include "Polar.h"
#include "LRL_Cell.h"
#include <vector>
#include <memory>
#include <functional>
#include <sstream>
#include <cctype>
#include <iostream>
#include <string>

// Upper limits on the count in "RANDOM n". The web limit protects the server
// from memory and CPU exhaustion; the desktop limit is a sanity bound.
inline constexpr size_t MAX_RANDOM_COUNT_WEB = 2000;
inline constexpr size_t MAX_RANDOM_COUNT_DESKTOP = 100000;

class BaseControlVariables;  // Forward declaration

// Character whitelist applied to every input line (defined in InputHandler.cpp).
std::string cleanInputLine(std::string str);


class InputHandler {
private:
   static CommandSystem commandSystem;

   // Keep only the parsing helpers private
   static std::vector<std::string> reorderLatticeTokens(const std::vector<std::string>& tokens);
   static size_t RandomCellCount(const std::vector<std::string>& tokens, const bool isWebRun);

public:
   // Global container to store input lines
   static std::vector<std::string> globalInputLines;

   using CommandHandler = std::function<void(BaseControlVariables&, const std::string&)>;

   // A handler gets its value in upper case, unless keepCase is true (for
   // case-sensitive values, such as CmdGen's TYPE names mP, M4, m).
   static void registerHandler(const std::string& command, double threshold, CommandHandler handler,
      const bool keepCase = false);
   static void clearHandlers();
   static bool handleCommand(BaseControlVariables& controls,
      const std::string& command,
      const std::string& value);

   static std::vector<std::string> parseInputLine(const std::string& line);

   // Command-line arguments as control lines (Dec 2026).
   // Every argument is split at blanks and at '=', so COUNT=6, "COUNT 6" and
   // COUNT = 6 are all the same. A new control line starts at each word that
   // is a registered control keyword (exact match, any case). Web arguments
   // (--name value) are left to WebIO. argv[0], the program name, is skipped.
   // Words before the first keyword fill the program's positional controls
   // (see BaseControlVariables::setPositionalControls): one word each, the
   // last control taking all the rest. With no positional controls they are
   // reported and ignored.
   static std::vector<std::string> CommandLineControlLines(const int argc, char* argv[],
      const std::vector<std::string>& positionalControls = std::vector<std::string>());
   static std::vector<std::string> CommandLineControlLines(const std::vector<std::string>& args,
      const std::vector<std::string>& positionalControls = std::vector<std::string>());

   // Apply the command-line control lines, exactly as if they were the first
   // lines of the input; lines read later from the input can override them.
   static void ReadCommandLineControls(BaseControlVariables& controls, const int argc, char* argv[]);
   static void readMixedInput(BaseControlVariables& controls,
      std::vector<LatticeCell>& cells,
      std::istream& input);

   // NEWLY PUBLIC: Make these lattice handling methods accessible
   static bool isLattice(const std::string& s);
   static G6 parseG6(const std::vector<std::string>& tokens);
   static S6 parseS6(const std::vector<std::string>& tokens);
   static P3 parseP3(const std::vector<std::string>& tokens);
   static G6 parseLattice(const std::vector<std::string>& tokens);
   static G6 parseRandom();
   static std::vector<LatticeCell> parseRandom(size_t count);

   static void handleSingleLattice(
      std::vector<LatticeCell>& inputVectors,
      const std::string& key,
      const std::vector<std::string>& tokens,
      const std::string& line);

   static void handleLatticeInput(std::vector<LatticeCell>& inputVectors,
      const std::string& key,
      const std::vector<std::string>& tokens,
      const std::string& line,
      const bool isWebRun);

   // NEW: Direct lattice processing method that returns the parsed cell
   static LatticeCell processSingleLatticeInput(const std::string& line);

   template<typename T>
   static std::vector<LatticeCell> handleInput(T& controls, WebIO& webio) {
      std::vector<LatticeCell> inputVectors;
      std::cout << "; Enter control variables and input vectors (type 'end' to finish):\n";
      readMixedInput(controls, inputVectors, std::cin);

      if (webio.m_hasWebInstructions) {
         webio.SetTimeStamp(true);
      }
      return inputVectors;
   }

   template<typename T>
   static std::vector<LatticeCell> handleInput(T& controls) {
      std::vector<LatticeCell> inputVectors;
      std::cout << "; Enter control variables and input vectors (type 'end' to finish):\n";
      readMixedInput(controls, inputVectors, std::cin);
      return inputVectors;
   }

   // Command-only input mode (used by HR_info): every line goes through the
   // registered command handlers; no lattice parsing.
   // Oct 2026: lines now get the same whitelist cleaning as readMixedInput,
   // and a handler that throws (e.g. "SEED abc") produces a warning instead
   // of terminating the program.
   template<typename T>
   static std::vector<LatticeCell> handleInput(T& controls, bool useCommandSystem) {
      if (!useCommandSystem) {
         return handleInput(controls);  // Use existing method
      }

      std::vector<LatticeCell> inputVectors;  // Not used in command mode, but returned for compatibility
      std::cout << "; Enter control variables and input vectors (type 'end' to finish):" << std::endl;

      std::string line;
      while (std::getline(std::cin, line)) {
         line = cleanInputLine(line);
         for (char& c : line) {
            if (!std::isprint(static_cast<unsigned char>(c))) {
               c = ' ';
            }
         }

         globalInputLines.emplace_back(line);

         // Parse the input line
         const std::vector<std::string> tokens = parseInputLine(line);
         if (tokens.empty() || tokens[0][0] == ';') continue;

         // Check for end condition
         if (LRL_StringTools::strToupper(tokens[0]) == "END") break;

         // Handle echo
         if (controls.getEcho() || LRL_StringTools::strToupper(tokens[0]) == "ECHO") {
            std::cout << line << std::endl;
         }

         // Extract command and parameters
         const std::string& command = tokens[0];
         std::string parameters;
         for (size_t i = 1; i < tokens.size(); ++i) {
            parameters += tokens[i];
            if (i < tokens.size() - 1) parameters += " ";
         }

         // Process through command system
         try {
            if (!handleCommand(controls, command, parameters)) {
               std::cout << "Unknown command: " << command << std::endl;
               std::cout << "Type 'help' for available commands." << std::endl;
            }
         }
         catch (const std::exception& e) {
            std::cerr << ";Warning: Failed to parse input: " << e.what() << std::endl;
         }
      }

      return inputVectors;
   }


   static std::vector<std::string> GetInputLines() {
      return InputHandler::globalInputLines;
   }
};

#endif // INPUT_HANDLER_H
