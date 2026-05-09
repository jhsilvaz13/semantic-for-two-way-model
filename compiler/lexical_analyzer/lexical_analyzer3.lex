%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "parser.tab.h"

extern FILE *yyin;
%}

/* ===== DEFINICIONES ===== */
digit       [0-9]
letter      [a-zA-Z]
id          {letter}({letter}|{digit}|_)*
integer     -?{digit}+
float       ({digit}*\.{digit}+)
exp         ([eE][-+]?{digit}+)
num         (({integer}(\.{digit}*)?)|({float}))({exp})?
string      (\"([^\\\"]|\\.)*\")|(\'([^\\\']|\\.)*\')
ws          [ \t\n]+

%x COMMENT

%%

    /* ===== COMENTARIOS ===== */
"#".*              { }
"/*"               { BEGIN(COMMENT); }
<COMMENT>[^*\n]*   { }
<COMMENT>"*"+[^*/\n]* { }
<COMMENT>"*"+"/"   { BEGIN(INITIAL); }
<COMMENT>\n        { }

    /* ===== ESPACIOS ===== */
{ws} { }

    /* ===== PALABRAS CLAVE ===== */
"if"        return IF;
"else"      return ELSE;
"while"     return WHILE;
"function"  return FUNCTION;
"return"    return RETURN;

    /* ===== FUNCIONES ===== */
"print"     return PRINT;

    /* ===== FRIEDMAN ===== */
"friedman"  return FRIEDMAN;

    /* ===== OPERADORES ===== */
"<-" return ASSIGN;
"+"  return PLUS;
"-"  return MINUS;
"*"  return MUL;
"/"  return DIV;

    /* ===== RELACIONALES ===== */
"==" return EQ;
"!=" return NE;
"<=" return LE;
">=" return GE;
"<"  return LT;
">"  return GT;

    /* ===== PUNTUACIÓN ===== */
"(" return '(';
")" return ')';
"{" return '{';
"}" return '}';
"," return ',';
";" return ';';

    /* ===== NÚMEROS ===== */
{num} {
    yylval.num = atof(yytext);
    return NUMBER;
}

    /* ===== STRINGS ===== */
{string} {
    yylval.str = strdup(yytext);
    return STRING;
}

    /* ===== IDENTIFICADORES ===== */
{id} {
    yylval.str = strdup(yytext);
    return ID;
}

    /* ===== ERROR ===== */
. {
    printf("Caracter inesperado: %s\n", yytext);
}

%%

int yywrap() {
    return 1;
}