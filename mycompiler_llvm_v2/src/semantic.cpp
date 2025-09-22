#include "semantic.hpp"

SymTable gSymbols;

void SymTable::push() { stack.emplace_back(); }
void SymTable::pop() { if (!stack.empty()) stack.pop_back(); }
bool SymTable::insert(const std::string& name, llvm::Value* v) {
  if (stack.empty()) push();
  return stack.back().symbols.emplace(name, v).second;
}
llvm::Value* SymTable::lookup(const std::string& name) {
  for (auto it = stack.rbegin(); it != stack.rend(); ++it) {
    auto f = it->symbols.find(name);
    if (f != it->symbols.end()) return f->second;
  }
  return nullptr;
}
