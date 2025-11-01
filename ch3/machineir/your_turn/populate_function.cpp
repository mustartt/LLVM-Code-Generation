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
#include <llvm/CodeGen/MachineBasicBlock.h>
#include <llvm/CodeGen/MachineInstrBuilder.h>

using namespace llvm;

// The goal of this function is to build a MachineFunction that
// represents the lowering of the following foo, a C function:
// extern int baz();
// extern void bar(int);
// void foo(int a, int b) {
//   int var = a + b;
//   if (var == 0xFF) {
//     bar(var);
//     var = baz();
//   }
//   bar(var);
// }
//
// The proposed ABI is:
// - 32-bit arguments are passed through registers: w0, w1
// - 32-bit returned values are passed through registers: w0, w1
// w0 and w1 are given as argument of this Function.
//
// The local variable named var is expected to live on the stack.
MachineFunction *populateMachineIR(MachineModuleInfo &MMI, Function &Foo,
                                   Register W0, Register W1) {
  MachineFunction &MF = MMI.getOrCreateMachineFunction(Foo);

  // The type for bool.
  LLT I1 = LLT::scalar(1);
  // The type of var.
  LLT I32 = LLT::scalar(32);

  // To use to create load and store for var.
  MachinePointerInfo PtrInfo;
  Align VarStackAlign(4);

  // The type for the address of var.
  LLT VarAddrLLT = LLT::pointer(/*AddressSpace=*/0, /*SizeInBits=*/64);

  // The stack slot for var.
  int FrameIndex = MF.getFrameInfo().CreateStackObject(32, VarStackAlign,
                                                       /*IsSpillSlot=*/false);

  MachineBasicBlock *EntryMBB = MF.CreateMachineBasicBlock();
  MachineBasicBlock *CondMBB = MF.CreateMachineBasicBlock();
  MachineBasicBlock *ExitMBB = MF.CreateMachineBasicBlock();
  MF.push_back(EntryMBB);
  MF.push_back(CondMBB);
  MF.push_back(ExitMBB);

  EntryMBB->addSuccessor(CondMBB);
  EntryMBB->addSuccessor(ExitMBB);
  CondMBB->addSuccessor(ExitMBB);

  // EntryBB
  MachineIRBuilder Builder(MF);
  Builder.setInsertPt(*EntryMBB, EntryMBB->end());

  Register A = Builder.buildCopy(I32, W0).getReg(0);
  Register B = Builder.buildCopy(I32, W1).getReg(0);
  Register VarAddr = Builder.buildFrameIndex(VarAddrLLT, 0).getReg(0);

  Register AddRes = Builder.buildAdd(I32, A, B).getReg(0);
  Builder.buildStore(AddRes, VarAddr, PtrInfo, VarStackAlign);

  Register Const =
      Builder
          .buildConstant(
              I32, *ConstantInt::get(Type::getInt32Ty(Foo.getContext()), 255))
          .getReg(0);
  Register Var =
      Builder.buildLoad(I32, VarAddr, PtrInfo, VarStackAlign).getReg(0);
  Register CondRes =
      Builder.buildICmp(CmpInst::ICMP_EQ, I1, Var, Const).getReg(0);
  Builder.buildBrCond(CondRes, *CondMBB);
  Builder.buildBr(*ExitMBB);

  // CondBB
  Builder.setInsertPt(*CondMBB, CondMBB->end());

  Var = Builder.buildLoad(I32, VarAddr, PtrInfo, VarStackAlign).getReg(0);
  Builder.buildCopy(W0, Var);

  Builder.buildInstr(TargetOpcode::INLINEASM, {}, {})
      .addExternalSymbol("bl @bar")
      .addImm(0)
      .addReg(W0, RegState::Implicit);
  Builder.buildInstr(TargetOpcode::INLINEASM, {}, {})
      .addExternalSymbol("bl @baz")
      .addImm(0)
      .addReg(W0, RegState::Implicit | RegState::Define);

  Register CallRes = Builder.buildCopy(I32, W0).getReg(0);
  Builder.buildStore(CallRes, VarAddr, PtrInfo, VarStackAlign);

  // ExitBB
  Builder.setInsertPt(*ExitMBB, ExitMBB->end());

  Var = Builder.buildLoad(I32, VarAddr, PtrInfo, VarStackAlign).getReg(0);
  Builder.buildCopy(W0, Var);

  Builder.buildInstr(TargetOpcode::INLINEASM, {}, {})
      .addExternalSymbol("bl @bar")
      .addImm(0)
      .addReg(W0, RegState::Implicit);

  Builder.buildInstr(TargetOpcode::INLINEASM, {}, {})
      .addExternalSymbol("ret")
      .addImm(0);

  return &MF;
}
