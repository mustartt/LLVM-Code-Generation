#include "llvm/ADT/ArrayRef.h"
#include "llvm/IR/BasicBlock.h"
#include "llvm/IR/Constants.h"    // For ConstantInt.
#include "llvm/IR/DerivedTypes.h" // For PointerType, FunctionType.
#include "llvm/IR/Function.h"
#include "llvm/IR/IRBuilder.h"
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/Type.h"
#include "llvm/Support/Debug.h" // For errs().

#include <cassert>
#include <llvm/IR/GlobalValue.h>
#include <memory> // For unique_ptr

using namespace llvm;

// The goal of this function is to build a Module that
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
// The IR for this snippet (at O0) is:
// define void @foo(i32 %arg, i32 %arg1) {
// bb:
//   %i = alloca i32
//   %i2 = alloca i32
//   %i3 = alloca i32
//   store i32 %arg, ptr %i
//   store i32 %arg1, ptr %i2
//   %i4 = load i32, ptr %i
//   %i5 = load i32, ptr %i2
//   %i6 = add i32 %i4, %i5
//   store i32 %i6, ptr %i3
//   %i7 = load i32, ptr %i3
//   %i8 = icmp eq i32 %i7, 255
//   br i1 %i8, label %bb9, label %bb12
//
// bb9:
//   %i10 = load i32, ptr %i3
//   call void @bar(i32 %i10)
//   %i11 = call i32 @baz()
//   store i32 %i11, ptr %i3
//   br label %bb12
//
// bb12:
//   %i13 = load i32, ptr %i3
//   call void @bar(i32 %i13)
//   ret void
// }
//
// declare void @bar(i32)
// declare i32 @baz(...)
std::unique_ptr<Module> myBuildModule(LLVMContext &Ctx) {
  auto M = std::make_unique<Module>("Module", Ctx);

  M->getOrInsertFunction("baz",
                         FunctionType::get(Type::getInt32Ty(Ctx), {}, false));
  M->getOrInsertFunction(
      "bar",
      FunctionType::get(Type::getVoidTy(Ctx), {Type::getInt32Ty(Ctx)}, false));

  FunctionType *FT =
      FunctionType::get(Type::getVoidTy(Ctx),
                        {Type::getInt32Ty(Ctx), Type::getInt32Ty(Ctx)}, false);
  Function *F =
      Function::Create(FT, llvm::GlobalValue::ExternalLinkage, "foo", M.get());

  BasicBlock *Entry = BasicBlock::Create(Ctx, "entry", F);
  BasicBlock *Cond = BasicBlock::Create(Ctx, "cond", F);
  BasicBlock *Exit = BasicBlock::Create(Ctx, "exit", F);

  // Entry BB
  IRBuilder<> Builder(Entry);
  Value *VarPtr = Builder.CreateAlloca(Type::getInt32Ty(Ctx), nullptr);
  Value *APtr = Builder.CreateAlloca(Type::getInt32Ty(Ctx), nullptr);
  Value *BPtr = Builder.CreateAlloca(Type::getInt32Ty(Ctx), nullptr);

  Builder.CreateStore(F->getArg(0), APtr);
  Builder.CreateStore(F->getArg(1), BPtr);

  Value *AddResult =
      Builder.CreateAdd(Builder.CreateLoad(Type::getInt32Ty(Ctx), APtr),
                        Builder.CreateLoad(Type::getInt32Ty(Ctx), BPtr));

  Builder.CreateStore(AddResult, VarPtr);
  Value *CmpResult =
      Builder.CreateICmpEQ(Builder.CreateLoad(Type::getInt32Ty(Ctx), VarPtr),
                           ConstantInt::get(Type::getInt32Ty(Ctx), 255));

  Builder.CreateCondBr(CmpResult, Cond, Exit);

  // Cond BB
  Builder.SetInsertPoint(Cond);

  Function *Bar = M->getFunction("bar");
  Function *Baz = M->getFunction("baz");

  Value *CallArg = Builder.CreateLoad(Type::getInt32Ty(Ctx), VarPtr);
  Builder.CreateCall(Bar->getFunctionType(), Bar, {CallArg});
  Value *CallResult = Builder.CreateCall(Baz->getFunctionType(), Baz, {});

  Builder.CreateStore(CallResult, VarPtr);
  Builder.CreateBr(Exit);

  // Exit BB
  Builder.SetInsertPoint(Exit);
  Value *CallArgExit = Builder.CreateLoad(Type::getInt32Ty(Ctx), VarPtr);
  Builder.CreateCall(Bar->getFunctionType(), Bar, {CallArgExit});
  Builder.CreateRetVoid();

  return M;
}
