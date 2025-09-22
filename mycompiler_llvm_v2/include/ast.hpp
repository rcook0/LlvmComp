#pragma once
#include <string>
#include <vector>
#include <memory>
#include <unordered_map>
#include "llvm/IR/Value.h"

struct Expr;
struct Stmt;
struct BlockStmt;
struct FunctionDecl;
struct Program;

using StmtList = std::vector<Stmt*>;
using DeclList = std::vector<Stmt*>;
using ParamList = std::vector<std::string>;

struct Node { virtual ~Node() = default; };

struct Expr : Node { virtual llvm::Value* codegen() = 0; };
struct Stmt : Node { virtual void codegen() = 0; };

struct NumberExpr : Expr {
  int value;
  explicit NumberExpr(int v) : value(v) {}
  llvm::Value* codegen() override;
};

struct VarExpr : Expr {
  std::string name;
  explicit VarExpr(const char* n) : name(n) {}
  llvm::Value* codegen() override;
};

struct UnaryExpr : Expr {
  std::string op;
  Expr* rhs;
  UnaryExpr(std::string o, Expr* e) : op(std::move(o)), rhs(e) {}
  llvm::Value* codegen() override;
};

struct BinaryExpr : Expr {
  std::string op;
  Expr* lhs;
  Expr* rhs;
  BinaryExpr(std::string o, Expr* l, Expr* r) : op(std::move(o)), lhs(l), rhs(r) {}
  llvm::Value* codegen() override;
};

struct AssignStmt : Stmt {
  std::string name;
  Expr* expr;
  AssignStmt(const char* n, Expr* e) : name(n), expr(e) {}
  void codegen() override;
};

struct VarDeclStmt : Stmt {
  std::string name;
  Expr* init;
  VarDeclStmt(const char* n, Expr* e) : name(n), init(e) {}
  void codegen() override;
};

struct ExprStmt : Stmt {
  Expr* expr;
  explicit ExprStmt(Expr* e) : expr(e) {}
  void codegen() override;
};

struct BlockStmt : Stmt {
  StmtList stmts;
  explicit BlockStmt(StmtList s) : stmts(std::move(s)) {}
  void codegen() override;
};

struct IfStmt : Stmt {
  Expr* cond;
  Stmt* thenS;
  Stmt* elseS;
  IfStmt(Expr* c, Stmt* t, Stmt* e) : cond(c), thenS(t), elseS(e) {}
  void codegen() override;
};

struct WhileStmt : Stmt {
  Expr* cond;
  Stmt* body;
  WhileStmt(Expr* c, Stmt* b) : cond(c), body(b) {}
  void codegen() override;
};

struct ReturnStmt : Stmt {
  Expr* expr;
  explicit ReturnStmt(Expr* e) : expr(e) {}
  void codegen() override;
};

struct PrintStmt : Stmt {
  Expr* expr;
  explicit PrintStmt(Expr* e) : expr(e) {}
  void codegen() override;
};

struct CallExpr : Expr {
  std::string callee;
  std::vector<Expr*> args;
  CallExpr(const char* c, std::vector<Expr*> a) : callee(c), args(std::move(a)) {}
  llvm::Value* codegen() override;
};

struct FunctionDecl : Stmt {
  std::string name;
  ParamList params;
  BlockStmt* body;
  FunctionDecl(const char* n, ParamList p, BlockStmt* b) : name(n), params(std::move(p)), body(b) {}
  void codegen() override;
};

struct Program : Node {
  DeclList decls;
  explicit Program(DeclList d) : decls(std::move(d)) {}
  void codegen();
};
