%{
#include <stdio.h>
#include <string.h>

/* ===== ESTRUCTURA PARA MACROS ===== */
#define MAX_MACROS 100
struct {
    char nombre[50];
    char valor[200];
} tabla_macros[MAX_MACROS];

int n_macros = 0;

void agregar_macro(char *nom, char *val) {
    strcpy(tabla_macros[n_macros].nombre, nom);
    strcpy(tabla_macros[n_macros].valor, val);
    n_macros++;
}

/* ===== STACK PARA INCLUDES ===== */
/* Definimos un límite de anidación (ej. 10 niveles) */
#define MAX_INCLUDE_DEPTH 25
YY_BUFFER_STATE include_stack[MAX_INCLUDE_DEPTH];
int include_stack_ptr = 0;
%}

/* Estado exclusivo para capturar el nombre del archivo */
/* Estado exclusivo para no confundir nombres de macros con código */
%x INCLUDE DEFINE_NOMBRE DEFINE_VALOR

%%

    /* ==== REGLAS PARA #DEFINE (Macros) ==== */
^"#define"[ \t]+      { BEGIN(DEFINE_NOMBRE); }

<DEFINE_NOMBRE>[a-zA-Z_][a-zA-Z0-9_]* {
                        strcpy(tabla_macros[n_macros].nombre, yytext);
                        BEGIN(DEFINE_VALOR);
                      }

<DEFINE_VALOR>[ \t]+  { /* ignora espacios entre nombre y valor */ }
<DEFINE_VALOR>.*      { 
                        strcpy(tabla_macros[n_macros].valor, yytext);
                        n_macros++;
                        BEGIN(INITIAL); 
                      }


    /* Sustitución de texto */
[a-zA-Z_][a-zA-Z0-9_]* {
    int encontrada = 0;
    for(int i = 0; i < n_macros; i++) {
        if(strcmp(yytext, tabla_macros[i].nombre) == 0) {
            fprintf(yyout, "%s", tabla_macros[i].valor);
            encontrada = 1;
            break;
        }
    }
    if(!encontrada) ECHO; // Si no es macro, imprime el texto original
}

    /* ==== REGLAS PARA #INCLUDE ==== */
^"#include"[ \t]*\"   { BEGIN(INCLUDE); }

<INCLUDE>[^\"\n]+     { /* Captura el nombre del archivo entre comillas */
                        /* Guardamos el nombre del archivo en un temporal */
                        char *archivo_nombre = strdup(yytext); 
                        
                        int c;
                        while ((c = input()) && c != '\"' && c != '\n'); 

                        if (include_stack_ptr >= MAX_INCLUDE_DEPTH) {
                            fprintf(stderr, "Error: Demasiados includes anidados\n");
                            exit(1);
                        }

                        // Guardamos el estado del archivo actual
                        include_stack[include_stack_ptr++] = YY_CURRENT_BUFFER;

                        yyin = fopen(archivo_nombre, "r");
                        if (!yyin) {
                            fprintf(stderr, "Error: No se pudo abrir %s\n", yytext);
                            exit(1);
                        }

                        // Cambiamos al nuevo buffer
                        yy_switch_to_buffer(yy_create_buffer(yyin, YY_BUF_SIZE));
                        free(archivo_nombre);
                        BEGIN(INITIAL);
                      }


<<EOF>>               { /* Al llegar al final de un archivo... */
                        if (--include_stack_ptr < 0) {
                            yyterminate(); // Fin real de la ejecución
                        } else {
                            yy_delete_buffer(YY_CURRENT_BUFFER);
                            yy_switch_to_buffer(include_stack[include_stack_ptr]);
                        }
                      }

.|\n                  { ECHO; /* Imprime el resto del código tal cual */ }

%%

int main(int argc, char **argv) {
    if (argc < 2) {
        printf("Uso: %s programa.rpp\n", argv[0]);
        return 1;
    }

    // 1. Abrir entrada
    yyin = fopen(argv[1], "r");
    if (!yyin) { perror("Error al abrir entrada"); return 1; }

    // 2. Configurar rutas
    char *directorio_destino = "../compiler/lexical_analyzer/";
    char *nombre_archivo = argv[1];
    char ruta_final[512];

    // Limpiar el nombre de la extensión original para asegurar que termine en .rpp
    char nombre_limpio[256];
    strcpy(nombre_limpio, nombre_archivo);
    char *punto = strrchr(nombre_limpio, '.');
    if (punto) *punto = '\0';

    // Construir: ../compiler/lexical_analyzer/nombre.rpp
    snprintf(ruta_final, sizeof(ruta_final), "%s%s.rpp", directorio_destino, nombre_limpio);

    // 3. Abrir salida
    yyout = fopen(ruta_final, "w");
    if (!yyout) {
        fprintf(stderr, "Error: No se pudo crear el archivo en %s\n", ruta_final);
        return 1;
    }

    printf("Procesando: %s\nDestino: %s\n", argv[1], ruta_final);

    yylex();

    fclose(yyin);
    fclose(yyout);
    return 0;
}

int yywrap() {
    return 1;
}