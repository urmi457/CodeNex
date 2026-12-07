%{
/*
 * parser.y - Syntax analyzer (parser) for CodeNex, written for Bison
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

int yylex(void);
void yyerror(const char *msg);

ASTNode *ast_root = NULL;
int syntax_errors = 0;
%}

%code requires {
#include "ast.h"
}

%locations
%define parse.error verbose

%union {
    int ival;
    double fval;
    char *sval;
    ASTNode *node;
    DataType type;
}

%token KW_INT "int" KW_FLOAT "float" KW_BOOL "bool"
%token KW_IF "if" KW_ELSE "else" KW_WHILE "while" KW_PRINT "print"
%token KW_TRUE "true" KW_FALSE "false"
%token OP_LE "<=" OP_GE ">=" OP_EQ "==" OP_NE "!=" OP_AND "&&" OP_OR "||"
%token <sval> IDENTIFIER "identifier"
%token <ival> INT_LITERAL "integer literal"
%token <fval> FLOAT_LITERAL "float literal"

%type <node> program stmt_list statement declaration assignment
%type <node> if_stmt while_stmt print_stmt block expr
%type <type> type

%nonassoc LOWER_THAN_ELSE
%nonassoc KW_ELSE
%left OP_OR
%left OP_AND
%left OP_EQ OP_NE
%left '<' '>' OP_LE OP_GE
%left '+' '-'
%left '*' '/' '%'
%right '!' UMINUS

%start program

%%

program
    : stmt_list                     { ast_root = make_program($1); }
    ;

stmt_list
    : %empty                        { $$ = NULL; }
    | stmt_list statement           { $$ = append_stmt($1, $2); }
    ;

statement
    : declaration                   { $$ = $1; }
    | assignment                    { $$ = $1; }
    | if_stmt                       { $$ = $1; }
    | while_stmt                    { $$ = $1; }
    | print_stmt                    { $$ = $1; }
    | block                         { $$ = $1; }
    | error ';'                     { yyerrok; $$ = NULL; }
    ;

declaration
    : type IDENTIFIER ';'           { $$ = make_decl($1, $2, NULL, @2.first_line); }
    | type IDENTIFIER '=' expr ';'  { $$ = make_decl($1, $2, $4, @2.first_line); }
    ;

type
    : KW_INT                        { $$ = TYPE_INT; }
    | KW_FLOAT                      { $$ = TYPE_FLOAT; }
    | KW_BOOL                       { $$ = TYPE_BOOL; }
    ;

assignment
    : IDENTIFIER '=' expr ';'       { $$ = make_assign($1, $3, @1.first_line); }
    ;

if_stmt
    : KW_IF '(' expr ')' statement %prec LOWER_THAN_ELSE
                                    { $$ = make_if($3, $5, NULL, @1.first_line); }
    | KW_IF '(' expr ')' statement KW_ELSE statement
                                    { $$ = make_if($3, $5, $7, @1.first_line); }
    ;

while_stmt
    : KW_WHILE '(' expr ')' statement
                                    { $$ = make_while($3, $5, @1.first_line); }
    ;

print_stmt
    : KW_PRINT expr ';'             { $$ = make_print($2, @1.first_line); }
    ;

block
    : '{' stmt_list '}'             { $$ = make_block($2, @1.first_line); }
    ;

expr
    : expr '+' expr                 { $$ = make_binop("+", $1, $3, @2.first_line); }
    | expr '-' expr                 { $$ = make_binop("-", $1, $3, @2.first_line); }
    | expr '*' expr                 { $$ = make_binop("*", $1, $3, @2.first_line); }
    | expr '/' expr                 { $$ = make_binop("/", $1, $3, @2.first_line); }
    | expr '%' expr                 { $$ = make_binop("%", $1, $3, @2.first_line); }
    | expr '<' expr                 { $$ = make_binop("<", $1, $3, @2.first_line); }
    | expr '>' expr                 { $$ = make_binop(">", $1, $3, @2.first_line); }
    | expr OP_LE expr               { $$ = make_binop("<=", $1, $3, @2.first_line); }
    | expr OP_GE expr               { $$ = make_binop(">=", $1, $3, @2.first_line); }
    | expr OP_EQ expr               { $$ = make_binop("==", $1, $3, @2.first_line); }
    | expr OP_NE expr               { $$ = make_binop("!=", $1, $3, @2.first_line); }
    | expr OP_AND expr              { $$ = make_binop("&&", $1, $3, @2.first_line); }
    | expr OP_OR expr               { $$ = make_binop("||", $1, $3, @2.first_line); }
    | '!' expr                      { $$ = make_unop("!", $2, @1.first_line); }
    | '-' expr %prec UMINUS         { $$ = make_unop("-", $2, @1.first_line); }
    | '(' expr ')'                  { $$ = $2; }
    | IDENTIFIER                    { $$ = make_id($1, @1.first_line); }
    | INT_LITERAL                   { $$ = make_int($1, @1.first_line); }
    | FLOAT_LITERAL                 { $$ = make_float($1, @1.first_line); }
    | KW_TRUE                       { $$ = make_bool(1, @1.first_line); }
    | KW_FALSE                      { $$ = make_bool(0, @1.first_line); }
    ;

%%

void yyerror(const char *msg)
{
    syntax_errors++;
    if (strncmp(msg, "syntax error, ", 14) == 0)
        msg += 14;
    fprintf(stderr, "Syntax error (near line %d): %s\n", yylloc.first_line, msg);
}
