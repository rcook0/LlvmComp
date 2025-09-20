#pragma once
#include <memory>
#include <string>
#include "llvm/IR/LLVMContext.h"
#include "llvm/IR/Module.h"
#include "llvm/IR/IRBuilder.h"

extern llvm::LLVMContext TheContext;
extern std::unique_ptr<llvm::Module> TheModule;
extern std::unique_ptr<llvm::IRBuilder<>> Builder;

llvm::AllocaInst* createEntryAlloca(llvm::Function* F, const std::string& varName);
llvm::Function* getOrDeclarePrinti();
void initModule(const std::string& name);
void finalizeModule();
