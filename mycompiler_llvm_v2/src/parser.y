\
%{
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include "ast.hpp"
#include "semantic.hpp"
#include "codegen.hpp"

extern int yylex();
extern void yyerror(const char *s);
Program* gProgram = nullptr;
%}

%define api.pure full
%locations
%define parse.error detailed

%union {
  int num;
  char* id;
  Expr* expr;
  Stmt* stmt;
  StmtList* stmtlist;
  std::vector<Expr*>* args;
  ParamList* params;
  DeclList* decls;
  FunctionDecl* func;
  Program* program;
}

%token <num> NUMBER
%token <id> IDENT
%token LET FN IF ELSE WHILE RETURN PRINT
%token EQ NE LE GE LT GT

%left '+' '-'
%left '*' '/'
%right UMINUS
%nonassoc LT LE GT GE EQ NE

%type <expr> expr primary call
%type <stmt> stmt block if_stmt while_stmt return_stmt print_stmt decl_stmt assign_stmt
%type <stmtlist> stmt_list
%type <params> param_list opt_params
%type <decls> decl_list
%type <func> function
%type <args> arg_list
%type <program> Program

%start Program

%%

Program
  : decl_list                        { $$ = new Program(*$1); gProgram = $$; }
  | /* empty */                      { $$ = new Program({}); gProgram = $$; }
  ;

decl_list
  : decl_list function               { $1->push_back($2); $$ = $1; }
  | decl_list decl_stmt              { $1->push_back($2); $$ = $1; }
  | function                         { $$ = new DeclList{ $1 }; }
  | decl_stmt                        { $$ = new DeclList{ $1 }; }
  ;

function
  : FN IDENT '(' opt_params ')' block  { $$ = new FunctionDecl($2, *$4, (BlockStmt*)$6); }
  ;

opt_params
  : /* empty */                      { $$ = new ParamList{}; }
  | param_list                       { $$ = $1; }
  ;

param_list
  : IDENT                            { $$ = new ParamList{ std::string($1) }; }
  | param_list ',' IDENT             { $1->push_back(std::string($3)); $$ = $1; }
  ;

decl_stmt
  : LET IDENT '=' expr ';'           { $$ = new VarDeclStmt($2, $4); }
  ;

stmt_list
  : stmt_list stmt                   { $1->push_back($2); $$ = $1; }
  | /* empty */                      { $$ = new StmtList{}; }
  ;

block
  : '{' stmt_list '}'                { $$ = new BlockStmt(*$2); }
  ;

stmt
  : block
  | if_stmt
  | while_stmt
  | return_stmt
  | print_stmt
  | assign_stmt
  | expr ';'                         { $$ = new ExprStmt($1); }
  ;

if_stmt
  : IF '(' expr ')' stmt             { $$ = new IfStmt($3, $5, nullptr); }
  | IF '(' expr ')' stmt ELSE stmt   { $$ = new IfStmt($3, $5, $7); }
  ;

while_stmt
  : WHILE '(' expr ')' stmt          { $$ = new WhileStmt($3, $5); }
  ;

return_stmt
  : RETURN expr ';'                  { $$ = new ReturnStmt($2); }
  ;

print_stmt
  : PRINT '(' expr ')' ';'           { $$ = new PrintStmt($3); }
  ;

assign_stmt
  : IDENT '=' expr ';'               { $$ = new AssignStmt($1, $3); }
  ;

expr
  : expr '+' expr                    { $$ = new BinaryExpr("+", $1, $3); }
  | expr '-' expr                    { $$ = new BinaryExpr("-", $1, $3); }
  | expr '*' expr                    { $$ = new BinaryExpr("*", $1, $3); }
  | expr '/' expr                    { $$ = new BinaryExpr("/", $1, $3); }
  | '-' expr %prec UMINUS            { $$ = new UnaryExpr("-", $2); }
  | expr LT expr                     { $$ = new BinaryExpr("<", $1, $3); }
  | expr LE expr                     { $$ = new BinaryExpr("<=", $1, $3); }
  | expr GT expr                     { $$ = new BinaryExpr(">", $1, $3); }
  | expr GE expr                     { $$ = new BinaryExpr(">=", $1, $3); }
  | expr EQ expr                     { $$ = new BinaryExpr("==", $1, $3); }
  | expr NE expr                     { $$ = new BinaryExpr("!=", $1, $3); }
  | call                             { $$ = $1; }
  | primary                          { $$ = $1; }
  ;

call
  : IDENT '(' ')'                    { $$ = new CallExpr($1, {}); }
  | IDENT '(' arg_list ')'           { $$ = new CallExpr($1, *$3); }
  ;

arg_list
  : expr                             { $$ = new std::vector<Expr*>{ $1 }; }
  | arg_list ',' expr                { $1->push_back($3); $$ = $1; }
  ;

primary
  : NUMBER                           { $$ = new NumberExpr($1); }
  | IDENT                            { $$ = new VarExpr($1); }
  | '(' expr ')'                     { $$ = $2; }
  ;

%%

void yyerror(const char *s) {
  fprintf(stderr, "Parse error: %s at line %d\n", s, @$.first_line);
}
