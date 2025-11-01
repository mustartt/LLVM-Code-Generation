#include "llvm/ADT/PostOrderIterator.h" // For ReversePostOrderTraversal.
#include "llvm/CodeGen/GlobalISel/MachineIRBuilder.h"
#include "llvm/CodeGen/MachineFrameInfo.h" // For CreateStackObject.
#include "llvm/CodeGen/MachineFunction.h"
#include "llvm/CodeGen/MachineMemOperand.h" // For MachinePointerInfo.
#include "llvm/CodeGen/MachineModuleInfo.h"
#include "llvm/CodeGen/MachineRegisterInfo.h"
#include "llvm/CodeGen/Register.h"
#include "llvm/CodeGen/TargetOpcodes.h"     // For INLINEASM.
#include "llvm/CodeGenTypes/LowLevelType.h" // For LLT.
#include "llvm/IR/Function.h"
#include "llvm/IR/InstrTypes.h" // For ICMP_EQ.
#include <llvm/ADT/STLExtras.h>
#include <llvm/IR/BasicBlock.h>
#include <llvm/IR/Constants.h>
#include <llvm/IR/Instruction.h>
#include <llvm/Support/Debug.h>
#include <optional>

using namespace llvm;

static bool areOperandsConstant(Instruction &I) {
  for (Use &Operand : I.operands())
    if (!isa<ConstantInt>(Operand))
      return false;
  return true;
}

static Value *computeConstant(Instruction &I) {
  if (!areOperandsConstant(I))
    return nullptr;

  switch (I.getOpcode()) {
  case Instruction::Shl: {
    auto *LHS = cast<ConstantInt>(I.getOperand(0));
    auto *RHS = cast<ConstantInt>(I.getOperand(1));
    APInt Res = LHS->getValue() << RHS->getValue();
    return ConstantInt::get(LHS->getType(), Res);
  }
  case Instruction::SDiv: {
    auto *LHS = cast<ConstantInt>(I.getOperand(0));
    auto *RHS = cast<ConstantInt>(I.getOperand(1));
    APInt Res = LHS->getValue().sdiv(RHS->getValue());
    return ConstantInt::get(LHS->getType(), Res);
  }
  case Instruction::UDiv: {
    auto *LHS = cast<ConstantInt>(I.getOperand(0));
    auto *RHS = cast<ConstantInt>(I.getOperand(1));
    APInt Res = LHS->getValue().udiv(RHS->getValue());
    return ConstantInt::get(LHS->getType(), Res);
  }
  case Instruction::Or: {
    auto *LHS = cast<ConstantInt>(I.getOperand(0));
    auto *RHS = cast<ConstantInt>(I.getOperand(1));
    APInt Res = LHS->getValue() | RHS->getValue();
    return ConstantInt::get(LHS->getType(), Res);
  }
  case Instruction::And: {
    auto *LHS = cast<ConstantInt>(I.getOperand(0));
    auto *RHS = cast<ConstantInt>(I.getOperand(1));
    APInt Res = LHS->getValue() & RHS->getValue();
    return ConstantInt::get(LHS->getType(), Res);
  }
  default:
    return nullptr;
  }
}

// Takes \p Foo and apply a simple constant propagation optimization.
// \returns true if \p Foo was modified (i.e., something had been constant
// propagated), false otherwise.:Lso
bool myConstantPropagation(Function &Foo) {
  bool Changed = false;

  ReversePostOrderTraversal<Function *> RPOT(&Foo);
  for (BasicBlock *BB : RPOT) {
    for (Instruction &I : make_early_inc_range(*BB)) {
#if 0
      dbgs() << "RPO ";
      I.print(dbgs(), true);
      dbgs() << "\n";
#endif

      if (Value *Replaced = computeConstant(I)) {
#if 0
        dbgs() << "   converted to = ";
        Replaced->print(dbgs());
        dbgs() << "\n";
#endif

        I.replaceAllUsesWith(Replaced);
        I.eraseFromParent();

        Changed |= true;
      }
    }
  }

  return Changed;
}
