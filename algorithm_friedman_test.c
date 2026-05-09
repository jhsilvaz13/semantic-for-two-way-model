#include <stdio.h>
#include <stdlib.h>

#define MAX_N 20 // número máximo de bloques
#define MAX_K 10 // número máximo de tratamientos
#define MAX_S 10 // número máximo de observaciones por celda


#define MAX_OBS (MAX_K * MAX_S) // máximo número de observaciones en un bloque

/* ================= ESTRUCTURAS ================= */

typedef struct {
    int Sij;                     // tamaño celda
    double X[MAX_S];            // datos
    double R[MAX_S];            // rangos
} Cell;

Cell data[MAX_N][MAX_K]; 

int n, k;

/* ================= RANKING POR BLOQUE ================= */

void rank_block(int i) {

    typedef struct {
        double value;
        int j, l;
    } Item;

    Item temp[MAX_OBS];
    int count = 0;

    /* 1. Aplanar bloque: Colocar todas las observaciones del bloque i en un arreglo temporal de tamaño k*s */
    for (int j = 0; j < k; j++) {  // recorrer tratamientos del bloque i
        for (int l = 0; l < data[i][j].Sij; l++) { // recorrer observaciones de celda (i,j)
            temp[count].value = data[i][j].X[l]; // valor
            temp[count].j = j; // tratamiento
            temp[count].l = l; // índice dentro de celda
            count++;
        }
    }

    /* 2. Ordenar  algoritmo de ordenamiento burbuja */
    for (int a = 0; a < count - 1; a++) {
        for (int b = a + 1; b < count; b++) {
            if (temp[a].value > temp[b].value) {
                Item aux = temp[a];
                temp[a] = temp[b];
                temp[b] = aux;
            }
        }
    }

    printf("\nBloque %d - Observaciones ordenadas:\n", i + 1);
    for (int t = 0; t < count; t++) {
        printf("Valor: %.2f (T%d, l=%d)\n", temp[t].value, temp[t].j + 1, temp[t].l);
    }   

    /* 3. Asignar rangos con empates */
    int r = 1;
    int idx = 0;

    while (idx < count) {

        int start = idx;
        int end = idx;

        /* encontrar grupo de empate */
        while (end + 1 < count &&
               temp[end].value == temp[end + 1].value) {
            end++;
        }

        /* promedio de rangos */
        double avg_rank = 0.0;
        for (int t = start; t <= end; t++) {
            avg_rank += (r + (t - start));
        }
        avg_rank /= (end - start + 1);

        /* asignar a todos los empatados */
        for (int t = start; t <= end; t++) {
            data[i][temp[t].j].R[temp[t].l] = avg_rank;
        }

        /* actualizar */
        r += (end - start + 1);
        idx = end + 1;
    }
}

/* ================= ALGORITMO FRIEDMAN ================= */

void friedman() {

    double Rj[MAX_K] = {0}; 
    double Ej[MAX_K] = {0};
    double Vj[MAX_K] = {0};

    /* Ranking */
    for (int i = 0; i < n; i++)
        rank_block(i);

    /* Calcular estadísticos */
    for (int j = 0; j < k; j++) {

        for (int i = 0; i < n; i++) {

            int Sij = data[i][j].Sij;

            /* S_i. */
            int Si = 0;
            for (int jj = 0; jj < k; jj++)
                Si += data[i][jj].Sij;

            /* Suma de rangos */
            for (int l = 0; l < Sij; l++)
                Rj[j] += data[i][j].R[l];

            /* Valor Esperado */
            Ej[j] += Sij * (Si + 1) / 2.0;

            /* Varianza */
            Vj[j] += Sij * (Si*Si - 1) / 12.0;
        }
    }

    /* Calcular K */
    double K = 0;

    for (int j = 0; j < k; j++) {
        double diff = Rj[j] - Ej[j];
        K += (diff * diff) / Vj[j];
    }

    /* Output */
    printf("\n==== RESULTADOS ====\n");

    for (int j = 0; j < k; j++) {
        printf("Tratamiento %d:\n", j+1);
        printf("Rj = %.3f\n", Rj[j]);
        printf("E  = %.3f\n", Ej[j]);
        printf("Var= %.3f\n\n", Vj[j]);
    }

    printf("Estadistico Friedman K = %.5f\n", K);
}

void print_values() {
    printf("\n===== MATRIZ DE VALORES X_{ijl} =====\n");

    for (int i = 0; i < n; i++) {
        printf("Bloque %d:\n", i + 1);

        for (int j = 0; j < k; j++) {
            printf("  T%d: (", j + 1);

            for (int l = 0; l < data[i][j].Sij; l++) {
                printf("%.2f", data[i][j].X[l]);
                if (l < data[i][j].Sij - 1) printf(", ");
            }

            printf(")\n");
        }
        printf("\n");
    }
}

void print_ranks() {
    printf("\n===== MATRIZ DE RANGOS R_{ijl} =====\n");

    for (int i = 0; i < n; i++) {
        printf("Bloque %d:\n", i + 1);

        for (int j = 0; j < k; j++) {
            printf("  T%d: (", j + 1);

            for (int l = 0; l < data[i][j].Sij; l++) {
                printf("%.2f", data[i][j].R[l]);
                if (l < data[i][j].Sij - 1) printf(", ");
            }

            printf(")\n");
        }
        printf("\n");
    }
}

void print_sizes() {
    printf("\n===== MATRIZ DE TAMAÑOS S_{ij} =====\n\n");

    printf("      ");
    for (int j = 0; j < k; j++)
        printf("T%d   ", j + 1);
    printf("\n");

    for (int i = 0; i < n; i++) {
        printf("B%d   ", i + 1);

        for (int j = 0; j < k; j++) {
            printf("%-4d", data[i][j].Sij);
        }
        printf("\n");
    }
}
/* ================= MAIN ================= */

int main() {

    n = 7;
    k = 4;

    /* ===== BLOQUE 1 ===== */
    data[0][0].Sij=2; data[0][0].X[0]=8; data[0][0].X[1]=9;
    data[0][1].Sij=1; data[0][1].X[0]=7;
    data[0][2].Sij=2; data[0][2].X[0]=6; data[0][2].X[1]=7;
    data[0][3].Sij=1; data[0][3].X[0]=5;

    /* ===== BLOQUE 2 ===== */
    data[1][0].Sij=1; data[1][0].X[0]=6;
    data[1][1].Sij=2; data[1][1].X[0]=7; data[1][1].X[1]=8;
    data[1][2].Sij=1; data[1][2].X[0]=5;
    data[1][3].Sij=2; data[1][3].X[0]=6; data[1][3].X[1]=7;

    /* ===== BLOQUE 3 ===== */
    data[2][0].Sij=2; data[2][0].X[0]=7; data[2][0].X[1]=8;
    data[2][1].Sij=1; data[2][1].X[0]=6;
    data[2][2].Sij=1; data[2][2].X[0]=5;
    data[2][3].Sij=1; data[2][3].X[0]=4;

    /* ===== BLOQUE 4 ===== */
    data[3][0].Sij=1; data[3][0].X[0]=6;
    data[3][1].Sij=1; data[3][1].X[0]=5;
    data[3][2].Sij=2; data[3][2].X[0]=7; data[3][2].X[1]=8;
    data[3][3].Sij=2; data[3][3].X[0]=6; data[3][3].X[1]=7;

    /* ===== BLOQUE 5 ===== */
    data[4][0].Sij=2; data[4][0].X[0]=8; data[4][0].X[1]=9;
    data[4][1].Sij=2; data[4][1].X[0]=7; data[4][1].X[1]=8;
    data[4][2].Sij=1; data[4][2].X[0]=6;
    data[4][3].Sij=1; data[4][3].X[0]=5;

    /* ===== BLOQUE 6 ===== */
    data[5][0].Sij=1; data[5][0].X[0]=5;
    data[5][1].Sij=2; data[5][1].X[0]=6; data[5][1].X[1]=7;
    data[5][2].Sij=2; data[5][2].X[0]=7; data[5][2].X[1]=8;
    data[5][3].Sij=1; data[5][3].X[0]=4;

    /* ===== BLOQUE 7 ===== */
    data[6][0].Sij=2; data[6][0].X[0]=9; data[6][0].X[1]=10;
    data[6][1].Sij=1; data[6][1].X[0]=6;
    data[6][2].Sij=1; data[6][2].X[0]=5;
    data[6][3].Sij=2; data[6][3].X[0]=7; data[6][3].X[1]=8;

    print_values();
    print_sizes();
    friedman();
    print_ranks();  

    return 0;
}