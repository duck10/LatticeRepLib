#include "InputHandler.h"
#include "BaseControlVariables.h"
#include "LRL_StringTools.h"
#include "CommandSystem.h"

#include "P3.h"
#include <cmath>
#include <regex>
#include <stdexcept>
#include <sstream>

// Initialize static member
CommandSystem InputHandler::commandSystem;
std::vector<std::string> InputHandler::globalInputLines;

// Character whitelist applied to EVERY input line, lattice and control alike.
// Anything outside the set becomes a space. This is the only sanitization that
// control values (PREFIX in particular, which becomes part of output file
// names and HTML links in web runs) receive before reaching their handlers,
// so it must not be restricted to lattice lines.
// Parentheses are allowed so SEQUENCE values such as 168(2) survive.
// Parentheses are allowed so SEQUENCE values such as 168(2) survive;
// underscore so command names such as WEB_INPUT survive.
std::string cleanInputLine(std::string str) {
   const std::regex reg("[^a-zA-Z0-9.; +\\-?()_]");
   return std::regex_replace(str, reg, " ");
}

bool InputHandler::isLattice(const std::string& s) {
   const std::string upperKey = LRL_StringTools::strToupper(s);
   return (upperKey == "RANDOM" || upperKey == "R" ||
      upperKey == "G6" || upperKey == "G" || upperKey == "S6" || upperKey == "S" ||
      upperKey == "P" || upperKey == "A" || upperKey == "B" || upperKey == "C" ||
      upperKey == "F" || upperKey == "I" || upperKey == "H" || upperKey == "U" ||
      upperKey == "DC7U" || upperKey == "P3");
}

// Parses one numeric field of a lattice line. std::stod accepts "nan",
// "inf" and "infinity"; those are rejected here so a non-finite value can
// never become part of a cell. Trailing text is allowed, so a value with a
// standard uncertainty such as 10.512(3) still parses as 10.512.
static double ParseFiniteDouble(const std::string& token, const std::string& what) {
   double value = 0.0;
   try {
      value = std::stod(token);
   }
   catch (const std::exception&) {
      throw std::runtime_error("Invalid " + what + " input: failed to parse " + token + " as a number");
   }
   if (!std::isfinite(value)) {
      throw std::runtime_error("Invalid " + what + " input: " + token + " is not a finite number");
   }
   return value;
}

G6 InputHandler::parseG6(const std::vector<std::string>& tokens) {
   if (tokens.size() < 7) {
      throw std::runtime_error("Invalid G6 input: expected 7 tokens, got " + std::to_string(tokens.size()));
   }
   G6 result;
   for (int i = 0; i < 6; ++i) {
      result[i] = ParseFiniteDouble(tokens[i + 1], "G6");
   }
   return result;
}

S6 InputHandler::parseS6(const std::vector<std::string>& tokens) {
   if (tokens.size() < 7) {
      throw std::runtime_error("Invalid S6 input: expected 7 tokens, got " + std::to_string(tokens.size()));
   }
   S6 result;
   for (int i = 0; i < 6; ++i) {
      result[i] = ParseFiniteDouble(tokens[i + 1], "S6");
   }
   return result;
}

P3 InputHandler::parseP3(const std::vector<std::string>& tokens) {
   if (tokens.size() < 7) {
      throw std::runtime_error("Invalid P3 input: expected 7 values (label + 3 pairs), got " + std::to_string(tokens.size()));
   }

   std::vector<Vector_2> vecs;
   for (int i = 0; i < 3; ++i) {
      double x = std::stod(tokens[1 + i * 2]);
      double y = std::stod(tokens[2 + i * 2]);
      vecs.emplace_back(x, y);
   }

   return P3(vecs);
}

G6 InputHandler::parseLattice(const std::vector<std::string>& tokens) {
   if (tokens.size() < 7) {
      throw std::runtime_error("Incomplete lattice input: expected 7 tokens, got " + std::to_string(tokens.size()));
   }

   const LRL_Cell cell(
      tokens[1] + " " +
      tokens[2] + " " +
      tokens[3] + " " +
      tokens[4] + " " +
      tokens[5] + " " +
      tokens[6]);
   return cell;
}

G6 InputHandler::parseRandom() {
   Polar resultP = Polar::rand();
   G6 resultG(resultP);
   while (!(resultG.IsValid() && LRL_Cell(resultG).IsValid())) {
      resultP = Polar::rand();
      resultG = resultP;
   }
   return resultG;  // ? Return the validated result!
}

std::vector<LatticeCell> InputHandler::parseRandom(size_t count) {
   std::vector<LatticeCell> results;
   results.reserve(count);

   for (size_t i = 0; i < count; ++i) {
      G6 random = parseRandom();
      LRL_Cell cell = random;
      int count = 0;
      while (!cell.IsValid()) {
         random = parseRandom();
         cell = random;
         ++count;
      }
      const std::string numberedLine = "RANDOM #" + std::to_string(i + 1);
      results.emplace_back(random, "P", numberedLine);
   }
   return results;
}

void InputHandler::handleSingleLattice(
   std::vector<LatticeCell>& inputVectors,
   const std::string& key,
   const std::vector<std::string>& tokens,
   const std::string& line) {
   G6 result;
   std::string latticeType = "P";  // Default to primitive

   if (key == "G6" || key == "G") result = parseG6(tokens);
   else if (key == "S6" || key == "S") result = parseS6(tokens);
   else if (key == "P3") result = LRL_Cell(parseP3(tokens));
   else if (key == "RANDOM") result = parseRandom();
   //else if (key == "U") result = parseDC7u(tokens);
   else {
      result = parseLattice(tokens);
      latticeType = key;  // Use the key as lattice type for A,B,C,F,I,H
   }

   const LRL_Cell cell = result;
   if (cell.IsValid()) {
      inputVectors.emplace_back(result, latticeType, line);
   }
   else {
      std::cerr << ";Warning: Invalid input vector ignored" << std::endl;
   }
}

void InputHandler::registerHandler(const std::string& command, double threshold, CommandHandler handler,
   const bool keepCase) {
   commandSystem.registerCommand(command, handler, keepCase);
}

void InputHandler::clearHandlers() {
   commandSystem.clear();
}

bool InputHandler::handleCommand(BaseControlVariables& controls,
   const std::string& command,
   const std::string& value) {
   return commandSystem.executeCommand(controls, command, value);
}

std::vector<std::string> InputHandler::parseInputLine(const std::string& line) {
   std::vector<std::string> tokens;
   std::istringstream iss(line);
   std::string token;
   while (iss >> token) {
      tokens.push_back(token);
   }
   return tokens;
}


// Number of random cells requested by "RANDOM <n>".
//   no count, or a count that is not a number  -> 1 (single random cell)
//   zero or negative                           -> 0 (line ignored, warning)
//   above the limit for this run               -> the limit (warning)
size_t InputHandler::RandomCellCount(const std::vector<std::string>& tokens, const bool isWebRun) {
   if (tokens.size() < 2) return 1;

   const std::string& token = tokens[1];
   const size_t limit = isWebRun ? MAX_RANDOM_COUNT_WEB : MAX_RANDOM_COUNT_DESKTOP;

   long long requested = 0;
   try {
      size_t pos = 0;
      requested = std::stoll(token, &pos);
      if (pos != token.size()) return 1;   // e.g. "10abc": not a count
   }
   catch (const std::out_of_range&) {
      if (!token.empty() && token[0] == '-') {
         std::cerr << ";Warning: RANDOM count must be positive, line ignored" << std::endl;
         return 0;
      }
      std::cerr << ";Warning: RANDOM count exceeds limit, using " << limit << std::endl;
      return limit;
   }
   catch (const std::exception&) {
      return 1;   // not a number
   }

   if (requested <= 0) {
      std::cerr << ";Warning: RANDOM count must be positive, line ignored" << std::endl;
      return 0;
   }
   if (static_cast<unsigned long long>(requested) > limit) {
      std::cerr << ";Warning: RANDOM count " << requested << " exceeds limit, using "
         << limit << std::endl;
      return limit;
   }
   return static_cast<size_t>(requested);
}

void InputHandler::handleLatticeInput(std::vector<LatticeCell>& inputVectors,
   const std::string& key,
   const std::vector<std::string>& tokens,
   const std::string& line,
   const bool isWebRun) {
   try {
      if (key == "RANDOM") {
         const size_t count = RandomCellCount(tokens, isWebRun);
         if (count == 0) return;
         if (count > 1) {
            std::vector<LatticeCell> randomResults = parseRandom(count);
            inputVectors.insert(inputVectors.end(), randomResults.begin(), randomResults.end());
            return;
         }
      }

      // Single lattice (including a single RANDOM cell)
      handleSingleLattice(inputVectors, key, tokens, line);
   }
   catch (const std::exception& e) {
      std::cerr << ";Warning: Invalid input vector ignored - " << e.what() << std::endl;
   }
}

// Add this function to InputHandler class (in InputHandler.cpp)

// Function to reorder tokens if lattice designator is at the end
std::vector<std::string> InputHandler::reorderLatticeTokens(const std::vector<std::string>& tokens) {
   if (tokens.size() < 7) {
      return tokens; // Not enough tokens to reorder
   }

   // Check if first token is already a lattice designator
   std::string firstUpper = LRL_StringTools::strToupper(tokens[0]);
   if (isLattice(firstUpper)) {
      return tokens; // Already in correct order
   }

   // Check if last token is a lattice designator
   std::string lastUpper = LRL_StringTools::strToupper(tokens.back());
   if (isLattice(lastUpper)) {
      // Reorder: move last token to first position
      std::vector<std::string> reordered;
      reordered.reserve(tokens.size());

      // Add the lattice designator first
      reordered.push_back(tokens.back());

      // Add all tokens except the last one
      for (size_t i = 0; i < tokens.size() - 1; ++i) {
         reordered.push_back(tokens[i]);
      }

      return reordered;
   }

   return tokens; // No reordering needed
}

void InputHandler::readMixedInput(BaseControlVariables& controls,
   std::vector<LatticeCell>& cells,
   std::istream& input) {
   std::string line;
   while (std::getline(input, line)) {

      if (!line.empty() && *(line.end() - 1) == '\0') {
         line.pop_back();
      }

      // Oct 2026: whitelist cleaning restored to run unconditionally on every
      // line. The Sept 2026 change confined it to lattice lines, which let
      // characters such as / < > " = & through to control values (PREFIX ->
      // file paths and HTML hrefs in web runs). Parentheses were added to the
      // whitelist instead, which fixes the original SEQUENCE "168(2)" problem.
      line = cleanInputLine(line);

      // Additional cleanup for any remaining non-printable characters
      for (char& c : line) {
         if (!std::isprint(static_cast<unsigned char>(c))) {
            c = ' '; // Replace non-printable characters
         }
      }

      globalInputLines.emplace_back(line);
      if (line.empty() || line[0] == ';') continue;
      std::string rawline(line);

      // Parse tokens and reorder if necessary
      std::vector<std::string> tokens = parseInputLine(line);
      tokens = reorderLatticeTokens(tokens); // NEW: Reorder tokens if needed

      if (tokens.empty()) continue;
      if (!tokens[0].empty() && tokens[0][0] == '?') {
         tokens[0] = "HELP";
      }

      if (controls.getEcho() || LRL_StringTools::strToupper(tokens[0]) == "ECHO") {
         std::cout << line << std::endl;
      }
      if (LRL_StringTools::strToupper(tokens[0]) == "END") {
         break;
      }

      try {
         // Try to handle as lattice input first
         std::string upperKey = LRL_StringTools::strToupper(tokens[0]);
         if (isLattice(upperKey)) {
            // Reconstruct line from reordered tokens for consistent processing
            std::string reorderedLine;
            for (size_t i = 0; i < tokens.size(); ++i) {
               reorderedLine += tokens[i];
               if (i < tokens.size() - 1) reorderedLine += " ";
            }
            handleLatticeInput(cells, upperKey, tokens, reorderedLine, controls.getWebRun());
            continue;
         }

         // If not a lattice command, try as a control command
         std::string rest;
         for (size_t i = 1; i < tokens.size(); ++i) {
            rest += tokens[i];  // Use reordered tokens
            if (i < tokens.size() - 1) rest += " ";
         }

         if (!handleCommand(controls, tokens[0], rest)) {  // Use reordered tokens
            std::cerr << ";Warning: Unrecognized command '" << tokens[0] << "'" << std::endl;
         }
      }
      catch (const std::exception& e) {
         std::cerr << ";Warning: Failed to parse input: " << e.what() << std::endl;
      }
   }
}

// Add this method to InputHandler.cpp

LatticeCell InputHandler::processSingleLatticeInput(const std::string& line) {
   // Clean and parse the input line
   std::string cleanedLine = cleanInputLine(line);

   // Additional cleanup for any remaining non-printable characters
   for (char& c : cleanedLine) {
      if (!std::isprint(static_cast<unsigned char>(c))) {
         c = ' ';
      }
   }

   std::vector<std::string> tokens = parseInputLine(cleanedLine);
   tokens = reorderLatticeTokens(tokens);

   if (tokens.empty()) {
      throw std::runtime_error("Empty input line");
   }

   std::string upperKey = LRL_StringTools::strToupper(tokens[0]);
   if (!isLattice(upperKey)) {
      throw std::runtime_error("Not a lattice input: " + tokens[0]);
   }

   // Create a temporary vector to hold the result
   std::vector<LatticeCell> tempVector;

   try {
      handleSingleLattice(tempVector, upperKey, tokens, cleanedLine);

      if (tempVector.empty()) {
         throw std::runtime_error("Failed to parse lattice input");
      }

      return tempVector[0];  // Return the first (and should be only) cell
   }
   catch (const std::exception& e) {
      throw std::runtime_error("Error parsing lattice: " + std::string(e.what()));
   }
}


// ---------------------------------------------------------------------------
// Command-line arguments as control lines (Dec 2026)
// ---------------------------------------------------------------------------

std::vector<std::string> InputHandler::CommandLineControlLines(const int argc, char* argv[],
   const std::vector<std::string>& positionalControls) {
   std::vector<std::string> args;
   for (int i = 1; i < argc; ++i) {
      args.emplace_back(argv[i]);
   }
   return CommandLineControlLines(args, positionalControls);
}

std::vector<std::string> InputHandler::CommandLineControlLines(const std::vector<std::string>& args,
   const std::vector<std::string>& positionalControls) {
   // split every argument at blanks and '='; drop web arguments (--name value)
   std::vector<std::string> words;
   for (size_t i = 0; i < args.size(); ++i) {
      const std::string& arg = args[i];
      if (arg.size() >= 2 && arg[0] == '-' && arg[1] == '-') {
         if (i + 1 < args.size() && args[i + 1].rfind("--", 0) != 0) {
            ++i;  // skip the web argument's value too
         }
         continue;
      }
      std::string spaced(arg);
      for (char& c : spaced) {
         if (c == '=') c = ' ';
      }
      const std::vector<std::string> pieces = parseInputLine(spaced);
      words.insert(words.end(), pieces.begin(), pieces.end());
   }

   // group the words into lines, a new line at each control keyword;
   // words before the first keyword fill the positional controls in order,
   // one word each, the last positional control taking all the rest
   std::vector<std::string> lines;
   std::string ignored;
   size_t nPositional = 0;
   for (const std::string& word : words) {
      const std::string upper = LRL_StringTools::strToupper(word);
      const bool isKeyword = commandSystem.hasCommand(upper) || upper == "END" || upper == "ECHO";
      if (isKeyword) {
         lines.push_back(word);
      }
      else if (nPositional == lines.size() && !positionalControls.empty()) {
         // still in the leading (positional) words
         if (nPositional < positionalControls.size()) {
            lines.push_back(positionalControls[nPositional] + " " + word);
            ++nPositional;
         }
         else {
            lines.back() += " " + word;
         }
      }
      else if (lines.empty()) {
         ignored += (ignored.empty() ? "" : " ") + word;
      }
      else {
         lines.back() += " " + word;
      }
   }
   if (!ignored.empty()) {
      std::cerr << ";Warning: command-line words before the first control keyword were ignored: "
         << ignored << std::endl;
   }
   return lines;
}

void InputHandler::ReadCommandLineControls(BaseControlVariables& controls, const int argc, char* argv[]) {
   const std::vector<std::string> lines = CommandLineControlLines(argc, argv, controls.getPositionalControls());
   if (lines.empty()) return;
   std::string text;
   for (const std::string& line : lines) {
      std::cout << "; command line: " << line << std::endl;
      text += line + "\n";
   }
   std::istringstream input(text);
   std::vector<LatticeCell> unused;
   readMixedInput(controls, unused, input);
}

