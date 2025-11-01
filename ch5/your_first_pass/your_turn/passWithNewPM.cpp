#include "llvm/IR/Function.h"
#include "llvm/Support/Debug.h" // For errs().
#include <llvm/IR/Analysis.h>

#include "passWithNewPM.h"

using namespace llvm;

extern bool solutionConstantPropagation(llvm::Function &);

PreservedAnalyses
YourTurnConstantPropagationNewPass::run(Function &F,
                                        FunctionAnalysisManager &AM) {

  if (!solutionConstantPropagation(F))
    return PreservedAnalyses::all();

  PreservedAnalyses PA;
  PA.preserveSet<CFGAnalyses>();
  return PA;
}
