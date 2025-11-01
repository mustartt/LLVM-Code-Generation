#include "llvm/IR/Module.h"
#include "llvm/IR/PassManager.h" // For the new PassManager.
#include <llvm/CodeGen/MachinePassManager.h>
#include <llvm/IR/PassInstrumentation.h>
#include <llvm/Passes/PassBuilder.h>
#include <llvm/Passes/StandardInstrumentations.h>
#include <llvm/Transforms/IPO/AlwaysInliner.h>
#include <llvm/Transforms/InstCombine/InstCombine.h>
#include <llvm/Transforms/Utils/Mem2Reg.h>

using namespace llvm;

void runYourTurnPassPipelineForNewPM(Module &MyModule) {
  FunctionAnalysisManager FAM;
  ModuleAnalysisManager MAM;
  PassInstrumentationCallbacks PIC;


  PrintPassOptions PrintPassOpts;
  PrintPassOpts.Verbose = true;
  PrintPassOpts.SkipAnalyses = false;
  PrintPassOpts.Indent = true;
  StandardInstrumentations SI(MyModule.getContext(),
                              /*DebugLogging=*/true,
                              /*VerifyEachPass=*/false, PrintPassOpts);

  SI.registerCallbacks(PIC, &MAM);
  MAM.registerPass([&] { return PassInstrumentationAnalysis(&PIC); });
  FAM.registerPass([&] { return PassInstrumentationAnalysis(&PIC); });

  MAM.registerPass([&] { return FunctionAnalysisManagerModuleProxy(FAM); });
  FAM.registerPass([&] { return ModuleAnalysisManagerFunctionProxy(MAM); });

  PassBuilder PB;
  PB.registerFunctionAnalyses(FAM);
  PB.registerModuleAnalyses(MAM);

  ModulePassManager NewPM;
  FunctionPassManager NewFPM;
  NewFPM.addPass(PromotePass());
  NewFPM.addPass(InstCombinePass());

  NewPM.addPass(createModuleToFunctionPassAdaptor(std::move(NewFPM)));
  NewPM.addPass(AlwaysInlinerPass());

  NewPM.run(MyModule, MAM);
}
