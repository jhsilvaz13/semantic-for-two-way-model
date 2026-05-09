/* rachas.c
   Example of use of the rachas library 
*/
#include "rachas.h"  //include the rachas library
#include <stdio.h>

/* Utility functions for printing vectors */
void print_vector(DoubleVector *v){
    printf("len: %d\t", v->len);
    for (unsigned i = 0; i < v->len; i++){
        printf("[%d] %f ", i, v->data[i]);
    }
    printf("\n");
}

void print_long_vector(LongVector *v){
    printf("len: %d\t", v->len);
    for (unsigned i = 0; i < v->len; i++){
        printf("[%d] %d ", i, v->data[i]);
    }
    printf("\n");
}

void print_num_set(NumberSet *num_set){
    NumberDat **data_set = num_set->data;
    for (unsigned int i = 0; i < num_set->len; i++){
        NumberDat *data = data_set[i];
        printf("(%f, (%d,%d,%d)) ", data->key, data->row, data->col, data->pos);
    }
    printf("\n");
}

/* Custom multicotomization function */
uint32_t custom_f(double x, TwoWayModel *model){
    if (x < 0.0) return (uint32_t) 'l';
    if (x > 1.0) return (uint32_t) 'h';
    return (uint32_t) 'm';
}

int main(int argc, char *argv[]) {
    if (argc != 3) {
        fprintf(stderr, "Usage: %s <Two way model> <Streak model> (filename without extension)\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    const char *in_fname = argv[1];
    const char *out_fname = argv[2];

    RachasErrorInfo err_info = RACHAS_OK_INFO();
    
    err_info = fprocess_2w_model(in_fname);
    if (err_info.code) {RACHAS_PERROR(&err_info); perror("rename?"); goto cleanup;}
    
    TwoWayModel *model = fread_2w_model(&err_info, in_fname);
    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}

    /* Standard multicotomization function */
    StreakModel *stk_model = t_multicotomize_2w_model(&err_info, model, rachas_std_f, 4);

    /* Custom multicotomization function */
    //StreakModel *stk_model = t_multicotomize_2w_model(&err_info, model, custom_f, 8);

    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}

    unload_stk_model(&err_info, stk_model, out_fname);
    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}

    //============== 2W  MODEL ================//
    printf("TWO WAY MODEL OPERATIONS\n");

    //Dot operation 1:
    size_t total_entries = prod_total_entries(&err_info, model);
    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}
    printf("1. n[.][.] = %d\n", total_entries);

    //Dot operation 2:
    size_t block_entries = prod_block_entries(&err_info, model, 0);
    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}
    printf("2. n[0][.] = %d\n", block_entries);

    //Dot operation 3:
    size_t treatment_entries = prod_treatment_entries(&err_info, model, 2);
    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}
    printf("3. n[.][2] = %d\n", treatment_entries);

    //Dot operation 4:
    NumberSet *total_num_set = prod_total_num_set(&err_info, model);
    if (!total_num_set) {perror("prod_total_num_set()"); goto cleanup;}
    printf("4. X[.][.] = ");
    print_num_set(total_num_set);
    free_number_set(total_num_set);

    //Dot operation 5:
    NumberSet *block_num_set = prod_block_num_set(&err_info, model, 1);
    if (!block_num_set) {perror("prod_total_num_set()"); goto cleanup;}
    printf("5. X[1][.] = ");
    print_num_set(block_num_set);
    free_number_set(block_num_set);

    //Dot operation 6:
    NumberSet *treatment_num_set = prod_treatment_num_set(&err_info, model, 1);
    if (!treatment_num_set) {perror("prod_total_num_set()"); goto cleanup;}
    printf("6. X[.][1] = ");
    print_num_set(treatment_num_set);
    free_number_set(treatment_num_set);

   //!!Print Vector ( Unsafe debug only, for example's sake, will segfault if out of bounds):
    printf("-. X[1][2][.] = ");
    print_vector(CELL(model, 1,2));
    
    //==============STREAK MODEL================//
        
    printf("\n\nSTREAK MODEL OPERATIONS\n");

    //Dot operation 1:
    long unsigned int streak = streak_at(&err_info, stk_model, 0, 2, 1);
    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}
    printf("1. r[0][2][1] = %d\n", streak);

    //Dot operation 2:
    long unsigned int cell_streaks = streaks_in_cell(&err_info, stk_model, 0, 1);
    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}
    printf("2. r[0][1][.] = %d\n", cell_streaks);
    
    //Dot operation 3:
    double cell_avg_streaks = streak_avg_in_cell(&err_info, stk_model, 1, 1);
    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}
    printf("3. ¬r[1][1][.] = %f\n", cell_avg_streaks);

    //Dot operation 4:
    long unsigned int b_streaks = streaks_in_block(&err_info, stk_model, 0);
    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}
    printf("4. r[0][.][.] = %d\n", b_streaks);

    //Dot operation 5:
    long unsigned int t_streaks = streaks_in_treatment(&err_info, stk_model, 0);
    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}
    printf("5. r[.][0][.] = %d\n", t_streaks);

    //Dot operation 6:
    double b_avg_streaks = streak_avg_in_block(&err_info, stk_model, 0);
    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}
    printf("6. ¬r[0][.][.] = %f\n", b_avg_streaks);

    //Dot operation 7:
    double t_avg_streaks = streak_avg_in_treatment(&err_info, stk_model, 0);
    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}
    printf("7. ¬r[.][0][.] = %f\n", t_avg_streaks);

    //Dot operation 8:
    long unsigned int total_streaks = streaks_total(&err_info, stk_model);
    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}
    printf("8. r[.][.][.] = %d\n", total_streaks); 

    //Dot operation 9:
    double total_avg_streaks = streak_avg_total(&err_info, stk_model);
    if (err_info.code) {RACHAS_PERROR(&err_info); goto cleanup;}
    printf("9. ¬r[.][.][.] = %f\n", total_avg_streaks);

   //!!Print Vector ( Unsafe debug only, for example's sake, will segfault if out of bounds):
    printf("-. X[1][2][.] = ");
    print_long_vector(CELL(stk_model, 1,2));

    cleanup:
    free_2w_model(model);
    free_streak_model(stk_model);
    if (err_info.code) return 1;

    return 0;
}
