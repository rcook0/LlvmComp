#include "ast.hpp"
#include "semantic.hpp"
#include "codegen.hpp"
#include "llvm/IR/Verifier.h"
#include "llvm/IR/Constants.h"
#include "llvm/IR/Instructions.h"
#include "llvm/IR/BasicBlock.h"

llvm::Value* NumberExpr::codegen() {
  return llvm::ConstantInt::get(TheContext, llvm::APInt(32, value));
}

llvm::Value* VarExpr::codegen() {
  if (auto* v = gSymbols.lookup(name)) {
    return Builder->CreateLoad(llvm::Type::getInt32Ty(TheContext), v, name.c_str());
  }
  return llvm::ConstantInt::get(TheContext, llvm::APInt(32, 0));
}

llvm::Value* UnaryExpr::codegen() {
  auto* v = rhs->codegen();
  if (op == "-") {
    auto* zero = llvm::ConstantInt::get(TheContext, llvm::APInt(32, 0));
    return Builder->CreateSub(zero, v, "negtmp");
  }
  return v;
}

llvm::Value* BinaryExpr::codegen() {
  llvm::Value* L = lhs->codegen();
  llvm::Value* R = rhs->codegen();
  if (op == "+") return Builder->CreateAdd(L, R, "addtmp");
  if (op == "-") return Builder->CreateSub(L, R, "subtmp");
  if (op == "*") return Builder->CreateMul(L, R, "multmp");
  if (op == "/") return Builder->CreateSDiv(L, R, "divtmp");
  auto asI32 = [](llvm::Value* v){ return v; };
  auto cmpToI32 = [&](llvm::Value* i1) {
    return Builder->CreateZExt(i1, llvm::Type::getInt32Ty(TheContext), "cmptoi32");
  };
  if (op == "<")  return cmpToI32(Builder->CreateICmpSLT(L, R, "cmplt"));
  if (op == "<=") return cmpToI32(Builder->CreateICmpSLE(L, R, "cmple"));
  if (op == ">")  return cmpToI32(Builder->CreateICmpSGT(L, R, "cmpgt"));
  if (op == ">=") return cmpToI32(Builder->CreateICmpSGE(L, R, "cmpge"));
  if (op == "==") return cmpToI32(Builder->CreateICmpEQ(L, R, "cmpeq"));
  if (op == "!=") return cmpToI32(Builder->CreateICmpNE(L, R, "cmpne"));
  return nullptr;
}

void AssignStmt::codegen() {
  auto* val = expr->codegen();
  auto* slot = gSymbols.lookup(name);
  if (!slot) {
    auto* F = Builder->GetInsertBlock()->getParent();
    slot = createEntryAlloca(F, name);
    gSymbols.insert(name, slot);
  }
  Builder->CreateStore(val, slot);
}

void VarDeclStmt::codegen() {
  auto* F = Builder->GetInsertBlock()->getParent();
  auto* slot = createEntryAlloca(F, name);
  gSymbols.insert(name, slot);
  llvm::Value* initv = init ? init->codegen() :
    llvm::ConstantInt::get(TheContext, llvm::APInt(32, 0));
  Builder->CreateStore(initv, slot);
}

void ExprStmt::codegen() { (void)expr->codegen(); }

void BlockStmt::codegen() {
  gSymbols.push();
  for (auto* s : stmts) if (s) s->codegen();
  gSymbols.pop();
}

void IfStmt::codegen() {
  auto* F = Builder->GetInsertBlock()->getParent();
  llvm::Value* condv = cond->codegen();
  condv = Builder->CreateICmpNE(condv, llvm::ConstantInt::get(TheContext, llvm::APInt(32,0)), "ifcond");

  auto* thenBB = llvm::BasicBlock::Create(TheContext, "then", F);
  auto* elseBB = llvm::BasicBlock::Create(TheContext, "else");
  auto* mergeBB= llvm::BasicBlock::Create(TheContext, "ifcont");

  Builder->CreateCondBr(condv, thenBB, elseS ? elseBB : mergeBB);

  Builder->SetInsertPoint(thenBB);
  if (thenS) thenS->codegen();
  if (!thenBB->getTerminator()) Builder->CreateBr(mergeBB);

  if (elseS) {
    F->insert(F->end(), elseBB);
    Builder->SetInsertPoint(elseBB);
    elseS->codegen();
    if (!elseBB->getTerminator()) Builder->CreateBr(mergeBB);
  }

  F->insert(F->end(), mergeBB);
  Builder->SetInsertPoint(mergeBB);
}

void WhileStmt::codegen() {
  auto* F = Builder->GetInsertBlock()->getParent();
  auto* condBB  = llvm::BasicBlock::Create(TheContext, "loop.cond", F);
  auto* bodyBB  = llvm::BasicBlock::Create(TheContext, "loop.body");
  auto* exitBB  = llvm::BasicBlock::Create(TheContext, "loop.end");

  Builder->CreateBr(condBB);
  Builder->SetInsertPoint(condBB);
  llvm::Value* condv = cond->codegen();
  condv = Builder->CreateICmpNE(condv, llvm::ConstantInt::get(TheContext, llvm::APInt(32,0)), "whilecond");
  Builder->CreateCondBr(condv, bodyBB, exitBB);

  F->insert(F->end(), bodyBB);
  Builder->SetInsertPoint(bodyBB);
  if (body) body->codegen();
  if (!bodyBB->getTerminator()) Builder->CreateBr(condBB);

  F->insert(F->end(), exitBB);
  Builder->SetInsertPoint(exitBB);
}

void ReturnStmt::codegen() {
  llvm::Value* v = expr ? expr->codegen() : llvm::ConstantInt::get(TheContext, llvm::APInt(32, 0));
  Builder->CreateRet(v);
}

void PrintStmt::codegen() {
  llvm::Function* printfn = getOrDeclarePrinti();
  auto* v = expr->codegen();
  Builder->CreateCall(printfn, { v });
}

llvm::Value* CallExpr::codegen() {
  auto* calleeF = TheModule->getFunction(callee);
  if (!calleeF) return nullptr;
  std::vector<llvm::Value*> argv;
  for (auto* a : args) argv.push_back(a->codegen());
  return Builder->CreateCall(calleeF, argv, callee + ".ret");
}

void FunctionDecl::codegen() {
  std::vector<llvm::Type*> paramT(params.size(), llvm::Type::getInt32Ty(TheContext));
  auto* FT = llvm::FunctionType::get(llvm::Type::getInt32Ty(TheContext), paramT, false);
  auto* F = llvm::Function::Create(FT, llvm::Function::ExternalLinkage, name, TheModule.get());

  unsigned i = 0;
  for (auto &Arg : F->args()) {
    Arg.setName(params[i++]);
  }

  auto* entry = llvm::BasicBlock::Create(TheContext, "entry", F);
  Builder->SetInsertPoint(entry);

  gSymbols.push();
  // allocate and store params
  i = 0;
  for (auto &Arg : F->args()) {
    auto* alloca = createEntryAlloca(F, std::string(Arg.getName()));
    Builder->CreateStore(&Arg, alloca);
    gSymbols.insert(std::string(Arg.getName()), alloca);
  }

  body->codegen();

  if (!entry->getTerminator()) {
    Builder->CreateRet(llvm::ConstantInt::get(TheContext, llvm::APInt(32, 0)));
  }
  gSymbols.pop();

  llvm::verifyFunction(*F);
}

void Program::codegen() {
  initModule("my_module");
  getOrDeclarePrinti();

  bool hasMain = false;
  for (auto* d : decls) {
    if (auto* f = dynamic_cast<FunctionDecl*>(d)) {
      if (f->name == "main") hasMain = true;
    }
  }

  for (auto* d : decls) if (d) d->codegen();

  if (!hasMain) {
    auto* FT = llvm::FunctionType::get(llvm::Type::getInt32Ty(TheContext), {}, false);
    auto* F = llvm::Function::Create(FT, llvm::Function::ExternalLinkage, "main", TheModule.get());
    auto* entry = llvm::BasicBlock::Create(TheContext, "entry", F);
    Builder->SetInsertPoint(entry);
    Builder->CreateRet(llvm::ConstantInt::get(TheContext, llvm::APInt(32,0)));
  }
  finalizeModule();
}
