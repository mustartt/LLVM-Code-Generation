#include "llvm/IR/LegacyPassManager.h" // For legacy::PassManager.
#include "llvm/Transforms/Utils.h"
#include <llvm/Transforms/IPO/AlwaysInliner.h>
#include <llvm/Transforms/InstCombine/InstCombine.h>

using namespace llvm;

void runYourTurnPassPipelineForLegacyPM(Module &MyModule) {
  legacy::PassManager PM;

  PM.add(createPromoteMemoryToRegisterPass());
  PM.add(createInstructionCombiningPass());
  PM.add(createAlwaysInlinerLegacyPass());

  PM.run(MyModule);
}
