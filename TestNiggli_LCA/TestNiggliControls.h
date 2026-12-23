#ifndef TESTNIGGLI_LCA_CONTROLS_H
#define TESTNIGGLI_LCA_CONTROLS_H

#include "BaseControlVariables.h"
#include "InputHandler.h"

class TemplateControls : public BaseControlVariables {
public:
   friend std::ostream& operator<< (std::ostream& os, const TemplateControls& ctrl) {
      os << "; CmdToB4Controls\n";
      return os;
   }

   TemplateControls() {
   }

   bool shouldShowControls() const { return showControls; }
};

#endif // TESTNIGGLI_LCA_CONTROLS_H

