%{
/*
 * lexer.l - Lexical analyzer (scanner) for CodeNex, written for Flex
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "parser.tab.h"

int lex_errors = 0;
static int comment_start = 0;

#define YY_USER_ACTION yylloc.first_line = yylloc.last_line = yylineno;
%}

%option noyywrap
%option yylineno
%option nounput
%option noinput

%x COMMENT

DIGIT   [0-9]
LETTER  [A-Za-z_]

%%

"//".*              { /* single-line comment: ignore */ }

"/*"                { comment_start = yylineno; BEGIN(COMMENT); }
<COMMENT>"*/"       { BEGIN(INITIAL); }
<COMMENT>\n         { }
<COMMENT>.          { }
<COMMENT><<EOF>>    {
                      fprintf(stderr, "Lexical error (line %d): unterminated block comment\n", comment_start);
                      lex_errors++;
                      BEGIN(INITIAL);
                      yyterminate();
                    }

"int"               { return KW_INT; }
"float"             { return KW_FLOAT; }
"bool"              { return KW_BOOL; }
"if"                { return KW_IF; }
"else"              { return KW_ELSE; }
"while"             { return KW_WHILE; }
"print"             { return KW_PRINT; }
"true"              { return KW_TRUE; }
"false"             { return KW_FALSE; }

"<="                { return OP_LE; }
">="                { return OP_GE; }
"=="                { return OP_EQ; }
"!="                { return OP_NE; }
"&&"                { return OP_AND; }
"||"                { return OP_OR; }

"+"|"-"|"*"|"/"|"%" { return yytext[0]; }
"<"|">"|"="|"!"     { return yytext[0]; }
"{"|"}"|"("|")"|";" { return yytext[0]; }

{DIGIT}+"."{DIGIT}+ { yylval.fval = atof(yytext); return FLOAT_LITERAL; }

{DIGIT}+{LETTER}({LETTER}|{DIGIT})* {
                      fprintf(stderr, "Lexical error (line %d): invalid identifier '%s' (identifiers cannot start with a digit)\n", yylineno, yytext);
                      lex_errors++;
                    }

{DIGIT}+            { yylval.ival = atoi(yytext); return INT_LITERAL; }

{LETTER}({LETTER}|{DIGIT})* { yylval.sval = strdup(yytext); return IDENTIFIER; }

[ \t\r\n]+          { }

.                   {
                      fprintf(stderr, "Lexical error (line %d): invalid character '%s'\n", yylineno, yytext);
                      lex_errors++;
                    }

%%
