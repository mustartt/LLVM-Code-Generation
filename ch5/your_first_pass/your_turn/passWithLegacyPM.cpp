#include "llvm/IR/Function.h"
#include "llvm/Pass.h"          // For FunctionPass & INITIALIZE_PASS.
#include "llvm/Support/Debug.h" // For errs().
#include <llvm/PassRegistry.h>

using namespace llvm;

extern bool solutionConstantPropagation(llvm::Function &);

// The implementation of this function is generated at the end of this file. See
// INITIALIZE_PASS.
namespace llvm {
void initializeYourTurnConstantPropagationPass(PassRegistry &);
};

namespace {
class YourTurnConstantPropagation : public FunctionPass {
public:
  static char ID;

  YourTurnConstantPropagation() : FunctionPass(ID) {
    initializeYourTurnConstantPropagationPass(*PassRegistry::getPassRegistry());
  }

  bool runOnFunction(Function &F) override {
    return solutionConstantPropagation(F);
  }
};

} // End anonymous namespace.

char YourTurnConstantPropagation::ID = 0;

INITIALIZE_PASS(YourTurnConstantPropagation, "cst-prop",
                "YourTurnConstantPropagation", false, false)

Pass *createYourTurnPassForLegacyPM() {
  return new YourTurnConstantPropagation();
}
