%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ===== TABLA DE SÍMBOLOS ===== */
typedef struct {
    char* name;
    double value;
} Symbol;

Symbol symtab[100];
int symcount = 0;

double getVar(char* name);
void setVar(char* name, double val);

int yylex();
void yyerror(const char *s);
extern FILE *yyin;
%}

/* ===== UNION ===== */
%union {
    double num;
    char* str;
}

/* ===== TOKENS ===== */
%token <num> NUMBER
%token <str> ID STRING

%token IF ELSE WHILE FUNCTION RETURN PRINT
%token FRIEDMAN

%token PLUS MINUS MUL DIV
%token ASSIGN

%token EQ NE LT GT LE GE

%type <num> expr

/* ===== PRECEDENCIA ===== */
%left PLUS MINUS
%left MUL DIV

%%

program:
    program stmt
    | /* vacío */
;

stmt:
    expr ';'              { printf("Resultado = %lf\n", $1); }
    | ID ASSIGN expr ';'  { setVar($1, $3); }
    | PRINT '(' expr ')' ';' { printf("Print: %lf\n", $3); }
;

expr:
    expr PLUS expr   { $$ = $1 + $3; }
    | expr MINUS expr { $$ = $1 - $3; }
    | expr MUL expr   { $$ = $1 * $3; }
    | expr DIV expr   { $$ = $1 / $3; }

    | '(' expr ')'    { $$ = $2; }

    | NUMBER          { $$ = $1; }

    | ID              { $$ = getVar($1); }
;

%%

/* ===== TABLA DE SÍMBOLOS ===== */
double getVar(char* name) {
    for(int i=0;i<symcount;i++){
        if(strcmp(symtab[i].name,name)==0)
            return symtab[i].value;
    }
    printf("Variable no definida: %s\n", name);
    return 0;
}

void setVar(char* name, double val) {
    for(int i=0;i<symcount;i++){
        if(strcmp(symtab[i].name,name)==0){
            symtab[i].value = val;
            return;
        }
    }
    symtab[symcount].name = strdup(name);
    symtab[symcount].value = val;
    symcount++;
}

/* ===== ERRORES ===== */
void yyerror(const char *s) {
    printf("Error: %s\n", s);
}

/* ===== MAIN ===== */
int main(int argc, char *argv[]) {

    if (argc < 2) {
        printf("Uso: %s archivo.rpp\n", argv[0]);
        return 1;
    }

    yyin = fopen(argv[1], "r");

    if (!yyin) {
        perror("Error al abrir archivo");
        return 1;
    }

    yyparse();

    fclose(yyin);
    return 0;
}