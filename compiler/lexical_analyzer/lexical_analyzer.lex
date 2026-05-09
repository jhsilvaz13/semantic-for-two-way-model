%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Archivo de entrada */
extern FILE *yyin;

/* ================= TOKENS ================= */
enum yytokentype {

    /* IDENTIFICADOR */
    ID = 1000,
    
    /* PALABRA RESERVADA */
    KEYWORD = 100,
    IF=101, ELSE=102, FOR=103, WHILE=104, CONTINUE=105, BREAK=106,
    FUNCTION=107, RETURN=108, PRINT=109,
    FUNC_VECTOR=110, FUNC_MATRIX=111, FUNC_LENGTH=112,
    FUNC_SUM=113, FUNC_MEAN=114, FUNC_ARRAY=115,
    ARG_NROW=116, ARG_NCOL=117, ARG_DIM=118,
    FRIEDMAN=119, BLOCKS=120, TREATMENTS=121,
    TRUE=122, FALSE=123, NULL_T=124, MODEL=125,
    INT_T=126, DOUBLE_T=127, STRING_T=128, TYPE=129,

    /* OPERADOR ARITMÉTICO */
    ARITOP = 200,
    PLUS=201, MINUS=202, MUL=203, DIV=204, POW=205,
    DIV_INT=206, MOD=207,

    /* OPERADOR LÓGICO */
    LOGOP = 300,
    AND=301, OR=302, NOT=303, AND_SHORT=304, OR_SHORT=305,

    /* OPERADOR RELACIONAL */
    RELOP = 400,
    LT=401, LE=402, GT=403, GE=404, EQ=405, NE=406,

    /* ASIGNACIÓN */
    ASSIGN = 500,
    ASSIGN_LEFT=501, ASSIGN_EQ=502,

    /* NÚMEROS */
    NUMBER = 600,
    INTEGER=601, DOUBLE=602,

    /* STRING */
    STRING = 700,

    /* PUNTUACIÓN */
    PUNCT = 800,
    COMMA=801, DOT=802, COLON=803,

    /* PARÉNTESIS */
    PARENS = 900,
    LPAREN=901, RPAREN=902,
    LBRACE=903, RBRACE=904,
    LBRACKET=905, RBRACKET=906
};

/* YYSTYPE */
typedef union {
    int intval;
    double numval;
    char* strval;
} YYSTYPE;

YYSTYPE yylval;

#define MAX_SYMBOLS 1000

/* ================= TABLA DE SIMBOLOS ================= */
typedef struct {
    char name[100];
    int type;      // ID, INTEGER, DOUBLE, STRING
} Symbol;

Symbol symtab[MAX_SYMBOLS];
int symcount = 0;

/* ================= TABLA NUMERICA ================= */
typedef struct {
    double value;
    int isInt; // 1 = int, 0 = double
} NumSymbol;

NumSymbol numtab[MAX_SYMBOLS];
int numcount = 0;

/* ================= FUNCIONES ================= */

int installID() {
    for (int i = 0; i < symcount; i++) {
        if (strcmp(symtab[i].name, yytext) == 0)
            return i; // ya existe
    }

    strcpy(symtab[symcount].name, yytext);
    symtab[symcount].type = ID;

    return symcount++;
}

int installNum() {
    double val = atof(yytext);

    for (int i = 0; i < numcount; i++) {
        if (numtab[i].value == val)
            return i;
    }

    numtab[numcount].value = val;

    // detectar si es entero
    if (strchr(yytext, '.') == NULL && strchr(yytext, 'e') == NULL && strchr(yytext, 'E') == NULL)
        numtab[numcount].isInt = 1;
    else
        numtab[numcount].isInt = 0;

    return numcount++;
}

int installString() {
    for (int i = 0; i < symcount; i++) {
        if (strcmp(symtab[i].name, yytext) == 0)
            return i;
    }

    strcpy(symtab[symcount].name, yytext);
    symtab[symcount].type = STRING;

    return symcount++;
}

%}



/* ================= DEFINICIONES ================= */
digit       [0-9]
letter      [a-zA-Z]
id          {letter}({letter}|{digit}|_)*

integer     -?{digit}+
double      -?(({digit}+"."{digit}*)|({digit}*"."{digit}+))([eE][-+]?{digit}+)?

string      (\"([^\\\"]|\\.)*\")|(\'([^\\\']|\\.)*\')
ws          [ \t\n]+

%x COMMENT

%%

    /* ================= COMENTARIOS ================= */
"#".*              { }

"/*"               { BEGIN(COMMENT); }
<COMMENT>[^*\n]*   { }
<COMMENT>"*"+[^*/\n]* { }
<COMMENT>"*"+"/"   { BEGIN(INITIAL); }
<COMMENT>\n        { }

    /* ================= ESPACIOS ================= */
{ws}               { }

    /* ================= KEYWORDS ================= */
"if"        { yylval.intval=IF; return KEYWORD; }
"else"      { yylval.intval=ELSE; return KEYWORD; }
"for"       { yylval.intval=FOR; return KEYWORD; }
"while"     { yylval.intval=WHILE; return KEYWORD; }
"continue"  { yylval.intval=CONTINUE; return KEYWORD; }
"break"     { yylval.intval=BREAK; return KEYWORD; }
"function"  { yylval.intval=FUNCTION; return KEYWORD; }
"return"    { yylval.intval=RETURN; return KEYWORD; }

    /* ================= FUNCIONES ================= */
"c"         { yylval.intval=FUNC_VECTOR; return KEYWORD; }
"matrix"    { yylval.intval=FUNC_MATRIX; return KEYWORD; }
"length"    { yylval.intval=FUNC_LENGTH; return KEYWORD; }
"sum"       { yylval.intval=FUNC_SUM; return KEYWORD; }
"mean"      { yylval.intval=FUNC_MEAN; return KEYWORD; }
"array"     { yylval.intval=FUNC_ARRAY; return KEYWORD; }
"print"     { yylval.intval=PRINT; return KEYWORD; }

    /* ================= ARGUMENTOS ================= */
"nrow"      { yylval.intval=ARG_NROW; return KEYWORD; }
"ncol"      { yylval.intval=ARG_NCOL; return KEYWORD; }
"dim"       { yylval.intval=ARG_DIM; return KEYWORD; }
"type"      { yylval.intval=TYPE; return KEYWORD; }

    /* ================= FRIEDMAN ================= */
"friedman"      { yylval.intval=FRIEDMAN; return KEYWORD; }
"blocks"        { yylval.intval=BLOCKS; return KEYWORD; }
"treatments"    { yylval.intval=TREATMENTS; return KEYWORD; }
"model"         { yylval.intval=MODEL; return KEYWORD; }

    /* ================= TIPOS DE DATOS ================= */
"int"     { yylval.intval=INT_T; return KEYWORD; }
"double"  { yylval.intval=DOUBLE_T; return KEYWORD; }
"string"  { yylval.intval=STRING_T; return KEYWORD; }

    /* ================= ASIGNACIÓN ================= */
"<-"    { yylval.intval=ASSIGN_LEFT; return ASSIGN; }
"="     { yylval.intval=ASSIGN_EQ; return ASSIGN; }


    /* ================= OPERADOR ARITMÉTICO ================= */
"+" { yylval.intval=PLUS; return ARITOP; }
"-" { yylval.intval=MINUS; return ARITOP; }
"*" { yylval.intval=MUL; return ARITOP; }
"/" { yylval.intval=DIV; return ARITOP; }
"^" { yylval.intval=POW; return ARITOP; }
"%/%" { yylval.intval=DIV_INT; return ARITOP; }
"%%"  { yylval.intval=MOD; return ARITOP; }

    /* ================= OPERADOR LÓGICO ================= */
"&&" { yylval.intval=AND_SHORT; return LOGOP; }
"||" { yylval.intval=OR_SHORT; return LOGOP; }
"&"  { yylval.intval=AND; return LOGOP; }
"|"  { yylval.intval=OR; return LOGOP; }
"!"  { yylval.intval=NOT; return LOGOP; }

    /* ================= OPERADOR RELACIONAL ================= */
"==" { yylval.intval=EQ; return RELOP; }
"!=" { yylval.intval=NE; return RELOP; }
"<=" { yylval.intval=LE; return RELOP; }
">=" { yylval.intval=GE; return RELOP; }
"<"  { yylval.intval=LT; return RELOP; }
">"  { yylval.intval=GT; return RELOP; }

    /* ================= PUNTUACION ================= */
"," { yylval.intval=COMMA; return PUNCT; }
":" { yylval.intval=COLON; return PUNCT; }
"." { yylval.intval=DOT; return PUNCT; }

    /* ================= PARENTESIS ================= */
"(" { yylval.intval=LPAREN; return PARENS; }
")" { yylval.intval=RPAREN; return PARENS; }
"{" { yylval.intval=LBRACE; return PARENS; }
"}" { yylval.intval=RBRACE; return PARENS; }
"[" { yylval.intval=LBRACKET; return PARENS; }
"]" { yylval.intval=RBRACKET; return PARENS; }

    /* ================= NUMEROS ================= */
{double} {
    yylval.intval = installNum(); 
    return DOUBLE;
}

{integer} {
    yylval.intval = installNum();
    return INTEGER;
}

    /* ================= STRING ================= */
{string} {
    yylval.intval = installString();
    return STRING;
}

    /* ================= BOOLEAN ================= */
"True"  { yylval.intval=TRUE; return KEYWORD; }
"False" { yylval.intval=FALSE; return KEYWORD; }

    /* ================= NULL ================= */
    "null" { yylval.intval=NULL_T; return KEYWORD; }

    /* ================= ID ================= */
{id} {
    yylval.intval = installID();
    return ID;
}

    /* ================= ERROR ================= */
. {
    printf("Error léxico: %s\n", yytext);
}

%%

/* ================= MAIN ================= */
int main(int argc, char *argv[]) {

    if (argc < 2) {
        printf("Uso: %s archivo.rpp\n", argv[0]);
        return 1;
    }

    yyin = fopen(argv[1], "r");

    if (!yyin) {
        perror("Error");
        return 1;
    }

    int token;
    while ((token = yylex())) {

        printf("TOKEN: %d ", token);

        switch(token) {

        case ID:
            printf("-> ID pos: %d (name: %s)", yylval.intval,
                symtab[yylval.intval].name);
            break;

        case KEYWORD:
            printf("-> KEYWORD tipo: %d", yylval.intval);
            break;

        case ARITOP:
        case LOGOP:
        case RELOP:
        case ASSIGN:
        case PUNCT:
        case PARENS:
            printf("-> subtipo: %d", yylval.intval);
            break;

        case INTEGER:
        case DOUBLE:
            printf("-> NUM pos: %d (valor: %lf)", yylval.intval,
                numtab[yylval.intval].value);
            break;

        case STRING:
            printf("-> STRING pos: %d (valor: %s)", yylval.intval,
                symtab[yylval.intval].name);
            break;

        default:
            printf("-> (sin valor)");
    }

        printf("\n");
    }

    fclose(yyin);
    return 0;
}

int yywrap() { return 1; }