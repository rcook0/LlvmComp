#include "codegen.hpp"
#include "llvm/IR/Verifier.h"
#include "llvm/IR/Type.h"
#include "llvm/IR/Function.h"
#include "llvm/IR/DerivedTypes.h"
#include "llvm/IR/GlobalValue.h"
#include "llvm/Support/raw_ostream.h"
#include "llvm/IR/Constants.h"

llvm::LLVMContext TheContext;
std::unique_ptr<llvm::Module> TheModule;
std::unique_ptr<llvm::IRBuilder<>> Builder;

llvm::AllocaInst* createEntryAlloca(llvm::Function* F, const std::string& varName) {
  llvm::IRBuilder<> TmpB(&F->getEntryBlock(), F->getEntryBlock().begin());
  return TmpB.CreateAlloca(llvm::Type::getInt32Ty(TheContext), nullptr, varName);
}

llvm::Function* getOrDeclarePrinti() {
  if (auto* F = TheModule->getFunction("printi")) return F;
  auto* FT = llvm::FunctionType::get(llvm::Type::getVoidTy(TheContext),
                                     { llvm::Type::getInt32Ty(TheContext) }, false);
  auto* F = llvm::Function::Create(FT, llvm::Function::ExternalLinkage, "printi", TheModule.get());
  return F;
}

void initModule(const std::string& name) {
  TheModule = std::make_unique<llvm::Module>(name, TheContext);
  Builder = std::make_unique<llvm::IRBuilder<>>(TheContext);
}

void finalizeModule() {
  llvm::verifyModule(*TheModule, &llvm::errs());
  TheModule->print(llvm::outs(), nullptr);
}
