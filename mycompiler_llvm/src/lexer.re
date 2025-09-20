\
/*!re2c
    re2c:define:YYCTYPE = "char";
    re2c:flags:case-insensitive = 0;

    ws      = [ \t\r\n]+;
    idstart = [A-Za-z_];
    idrest  = [A-Za-z0-9_]*;
    int     = [0-9]+;

    {ws}            { continue; }
    "let"           { return LET; }
    "fn"            { return FN; }
    "if"            { return IF; }
    "else"          { return ELSE; }
    "while"         { return WHILE; }
    "return"        { return RETURN; }
    "print"         { return PRINT; }
    "=="            { return EQ; }
    "!="            { return NE; }
    "<="            { return LE; }
    ">="            { return GE; }
    "<"             { return LT; }
    ">"             { return GT; }
    "="             { return '='; }
    "+"             { return '+'; }
    "-"             { return '-'; }
    "*"             { return '*'; }
    "/"             { return '/'; }
    "("             { return '('; }
    ")"             { return ')'; }
    "{"             { return '{'; }
    "}"             { return '}' ; }
    ","             { return ','; }
    ";"             { return ';'; }

    {int}           { yylval.num = atoi(yytext); return NUMBER; }
    {idstart}{idrest} { yylval.id = strdup(yytext); return IDENT; }

    <<EOF>>         { return 0; }
*/