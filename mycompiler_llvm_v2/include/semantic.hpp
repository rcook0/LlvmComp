#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include "llvm/IR/Value.h"

struct Scope { std::unordered_map<std::string, llvm::Value*> symbols; };

struct SymTable {
  std::vector<Scope> stack;
  void push();
  void pop();
  bool insert(const std::string& name, llvm::Value* v);
  llvm::Value* lookup(const std::string& name);
};

extern SymTable gSymbols;
