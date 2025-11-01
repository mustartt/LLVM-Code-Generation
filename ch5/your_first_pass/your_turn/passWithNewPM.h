#ifndef YOURTURN_PASSWITHNEWPM_H
#define YOURTURN_PASSWITHNEWPM_H
#include "llvm/IR/PassManager.h" // For PassInfoMixin.
#include <llvm/IR/Analysis.h>

namespace llvm {
class Function;
};

class YourTurnConstantPropagationNewPass
    : public llvm::PassInfoMixin<YourTurnConstantPropagationNewPass> {
public:
  llvm::PreservedAnalyses run(llvm::Function &F,
                              llvm::FunctionAnalysisManager &);
};

#define YOUR_TURN_IS_READY 1

#endif
