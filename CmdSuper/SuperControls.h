#ifndef CMDSUPER_CONTROLS_H
#define CMDSUPER_CONTROLS_H

#include "BaseControlVariables.h"
#include "InputHandler.h"
#include "LRL_StringTools.h"

#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// Controls for CmdSuper: generates supercells using transformation matrices
// from Santoro & Mighell, Acta Cryst. A28, 284-287 (1972).
//
// HELP or ?            -- print the help text (ShowSuperHelp in CmdSuper.cpp)
//                         and exit.
// ORDER n [n ...]      -- compute only these orders (determinants); each must
// MATRIXORDER n [n ...]   be 2, 3 or 4. Default: all three. An invalid value
//                         prints an error and leaves the orders as they were
//                         (the default, or the last valid ORDER line).
// ORIGINAL             -- print the input cell as an ordinary cell line, not
//                         as a comment.
// SHOW                 -- (BaseControlVariables) print the control state after
//                         the input has been read.

class SuperControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const SuperControls& ctrl) {
      os << ctrl.getState();
      return os;
   }

   SuperControls() {
      InputHandler::registerHandler("HELP", 0.35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });
      InputHandler::registerHandler("?", 0.35,
         [this](BaseControlVariables&, const std::string&) {
            helpRequested = true;
         });

      // ORDER and MATRIXORDER are synonyms.
      InputHandler::registerHandler("ORDER", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            setOrders(value);
         });
      InputHandler::registerHandler("MATRIXORDER", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            setOrders(value);
         });

      InputHandler::registerHandler("ORIGINAL", 0.35,
         [this](BaseControlVariables&, const std::string& value) {
            showOriginal = (value == "1" || LRL_StringTools::strToupper(value) == "TRUE" || value.empty());
         });

      // SHOW is not registered here: BaseControlVariables registers it, and a
      // second registration under the same name would compete with it.
   }

   // The orders to compute, in increasing order.
   std::vector<int> getOrders() const { return orders; }

   bool shouldShowHelp() const { return helpRequested; }
   bool shouldShowOriginal() const { return showOriginal; }

   std::string getState() const {
      std::ostringstream oss;
      oss << "; CmdSuper controls" << std::endl;
      oss << ";   Reference: Santoro & Mighell, Acta Cryst. A28, 284-287 (1972)" << std::endl;
      oss << ";   Orders: " << OrdersToString(orders)
         << (ordersSet ? "" : " (default)") << std::endl;
      oss << ";   Original: " << (showOriginal ? "true" : "false") << std::endl;
      oss << ";   Show controls: " << (showControls ? "true" : "false") << std::endl;
      return oss.str();
   }

   bool showOriginal = false;

private:
   static bool IsValidOrder(const int n) {
      return n == 2 || n == 3 || n == 4;
   }

   // True if the token is a whole, unsigned integer; its value is in n.
   static bool ParseOrderToken(const std::string& token, int& n) {
      if (token.empty() || token.size() > 6) return false;
      for (const char ch : token) {
         if (!std::isdigit(static_cast<unsigned char>(ch))) return false;
      }
      n = std::stoi(token);
      return true;
   }

   static std::string OrdersToString(const std::vector<int>& v) {
      std::ostringstream oss;
      for (size_t i = 0; i < v.size(); ++i) {
         if (i > 0) oss << " ";
         oss << v[i];
      }
      return oss.str();
   }

   // Accepts one or more orders. If any token is not 2, 3 or 4, or no order
   // is given, prints an error and keeps the current orders unchanged.
   void setOrders(const std::string& value) {
      std::istringstream istr(value);
      std::string token;
      std::vector<int> requested;
      std::vector<std::string> invalid;
      while (istr >> token) {
         int n = 0;
         if (ParseOrderToken(token, n) && IsValidOrder(n)) {
            if (std::find(requested.begin(), requested.end(), n) == requested.end()) {
               requested.push_back(n);
            }
         }
         else {
            invalid.push_back(token);
         }
      }

      if (requested.empty() && invalid.empty()) {
         std::cout << "; ERROR: ORDER needs a value: 2, 3 or 4. Orders unchanged: "
            << OrdersToString(orders) << std::endl;
         return;
      }
      if (!invalid.empty()) {
         std::cout << "; ERROR: invalid ORDER value(s):";
         for (const auto& s : invalid) std::cout << " " << s;
         std::cout << " -- each order must be 2, 3 or 4. Orders unchanged: "
            << OrdersToString(orders) << std::endl;
         return;
      }

      std::sort(requested.begin(), requested.end());
      orders = requested;
      ordersSet = true;
   }

   std::vector<int> orders = { 2, 3, 4 };
   bool ordersSet = false;      // false: the default orders are in use
   bool helpRequested = false;
};

#endif // CMDSUPER_CONTROLS_H