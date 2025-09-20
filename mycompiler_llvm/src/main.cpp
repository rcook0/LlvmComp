#include <cstdio>
#include "parser.hpp"
#include "ast.hpp"

extern int yyparse();
extern Program* gProgram;

int main() {
  if (yyparse() == 0 && gProgram) {
    gProgram->codegen();
    return 0;
  }
  return 1;
}
