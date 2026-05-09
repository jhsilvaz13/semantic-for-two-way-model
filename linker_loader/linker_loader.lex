%{
#include <stdio.h>
#include <stdlib.h>

extern FILE *yyin;

static int position;

static void print_binary(int value) {
    char buffer[64];
    int index = 0;

    if (value == 0) {
        putchar('0');
        return;
    }

    while (value > 0 && index < (int)sizeof(buffer)) {
        buffer[index++] = (char)('0' + (value % 2));
        value /= 2;
    }

    while (index > 0) {
        putchar(buffer[--index]);
    }
}
%}

natural [0-9]+

%%

[01]+        { printf("%s", yytext); }
"{"{natural}"}" {
                    int value = position + atoi(yytext + 1); 
                    print_binary(value);
                }
\n           { putchar('\n');}

    /* ===== OTROS ===== */
.           { putchar(*yytext); }
%%

int main(int argc, char *argv[]) {

    printf("Enter the initial position: ");
    scanf("%d", &position);

    if (argc < 2) {
        printf("Use: %s program_name.rpp\n", argv[0]);
        return 1;
    }

    yyin = fopen(argv[1], "r");

    if (!yyin) {
        perror("Error al abrir el archivo");
        return 1;
    }

    yylex();

    fclose(yyin);
    return 0;
}

int yywrap(void) {
    return 1;
}