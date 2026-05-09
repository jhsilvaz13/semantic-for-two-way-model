/*
    rachas.h
    Rachas library header file
    Please read "Teoría de rachas.pdf" to understand the theory behind the library
    The library functions WILL NOT WORK if no pointer to error information (*err_info) is provided.
    The caller should initialize the error information struct to RACHAS_OK_INFO() before calling the first function in their code.
    --- Juan Mateo Rozo Torres, 2026 ---
*/

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <ctype.h>

/* OS-Portable library definitions*/
#ifdef _WIN32
    #include <windows.h>
#else
    #include <sys/mman.h>
    #include <sys/stat.h>
    #include <fcntl.h>
    #include <unistd.h>
#endif

/* OS-Portable threading definitions*/
#ifdef _WIN32
    typedef HANDLE thread_t;
    typedef HANDLE mutex_t;

    typedef DWORD (WINAPI *thread_fn_t)(LPVOID);

    static int thread_create(thread_t *t, thread_fn_t fn, void *arg) {
        *t = CreateThread(NULL, 0, fn, arg, 0, NULL);
        return *t == NULL;
    }

    static int thread_join(thread_t t) {
        WaitForSingleObject(t, INFINITE);
        CloseHandle(t);
        return 0;
    }

    static void mutex_init(mutex_t *m) {
        *m = CreateMutex(NULL, FALSE, NULL);
    }

    static void mutex_lock(mutex_t *m) {
        WaitForSingleObject(*m, INFINITE);
    }

    static void mutex_unlock(mutex_t *m) {
        ReleaseMutex(*m);
    }

    static void mutex_destroy(mutex_t *m) {
        CloseHandle(*m);
    }

#else
    /* POSIX */
    #include <pthread.h>

    typedef pthread_t thread_t;
    typedef pthread_mutex_t mutex_t;

    typedef void *(*thread_fn_t)(void *);

    static int thread_create(thread_t *t, thread_fn_t fn, void *arg) {
        return pthread_create(t, NULL, fn, arg);
    }

    static int thread_join(thread_t t) {
        return pthread_join(t, NULL);
    }

    static void mutex_init(mutex_t *m) {
        pthread_mutex_init(m, NULL);
    }

    static void mutex_lock(mutex_t *m) {
        pthread_mutex_lock(m);
    }

    static void mutex_unlock(mutex_t *m) {
        pthread_mutex_unlock(m);
    }

    static void mutex_destroy(mutex_t *m) {
        pthread_mutex_destroy(m);
    }
#endif

/* Library error codes. OK must be the first value (0)*/
typedef enum {
    RACHAS_OK = 0,
    RACHAS_ERR_NULL_MODEL,
    RACHAS_ERR_NULL_VECTOR,
    RACHAS_ERR_NULL_NODE,
    RACHAS_ERR_NULL_TREE,
    RACHAS_ERR_NULL_PTR,
    RACHAS_ERR_ALLOC,
    RACHAS_ERR_OUT_OF_BOUNDS,
    RACHAS_ERR_FILE,
    RACHAS_ERR_MMAP,
    RACHAS_ERR_FWRITE,
    RACHAS_ERR_FPROCESS,
    RACHAS_ERR_INVALID_ARG,
    RACHAS_ERR_INTERNAL,

    RACHAS_ERR_IO,
    RACHAS_ERR_FORMAT,
    RACHAS_ERR_MEMORY
} rachas_error_t;

/*  Library Error information structure. 
    Used to pass error information between functions.
    All functions that can fail except fprocess should receive a pointer to this struct, and will set its fields in case of error.
    Fprocess will return the struct by value.
    The caller should check the code field after the function call to see if an error occurred.
    The caller should initialize the struct to RACHAS_OK_INFO() before calling the first function in their code.
    The library functions WILL NOT WORK if no error information is provided. */
typedef struct {
    rachas_error_t code;
    const char   *func;
    const char   *detail;
} RachasErrorInfo;

/* Error information macros 
    RACHAS_ERR_INFO()
        in line creates an error info struct with the given code, function name and static detail message
    RACHAS_OK_INFO()
        in line creates an OK error info struct representing no error
    RACHAS_PERROR()
        in line prints the error information to stderr
*/

#define RACHAS_ERR_INFO(errcode, errfunc, errdetail)\
    ((RachasErrorInfo){\
        .code = (errcode),\
        .func = (errfunc),\
        .detail = (errdetail)\
    })

#define RACHAS_OK_INFO()\
    ((RachasErrorInfo){\
        .code = RACHAS_OK,\
        .func = __func__,\
        .detail = "no error"\
    })

#define RACHAS_PERROR(err_info)\
    fprintf(stderr, "%s(): %s (%s)\n",\
            (err_info)->func,\
            rachas_error_string((err_info)->code),\
            (err_info)->detail);\


/* Error code to string function, meant to be used only within the RACHAS_PERROR() macro*/
const char *rachas_error_string(rachas_error_t err) {
    switch (err) {
        case RACHAS_OK: return "no error";
        case RACHAS_ERR_NULL_MODEL: return "null pointer to model";
        case RACHAS_ERR_NULL_VECTOR: return "null pointer to vector";
        case RACHAS_ERR_NULL_NODE: return "null pointer to red-black node";
        case RACHAS_ERR_NULL_TREE: return "null pointer to red-black tree";
        case RACHAS_ERR_NULL_PTR: return "null pointer to argument";
        case RACHAS_ERR_ALLOC: return "failed to allocate memory";
        case RACHAS_ERR_OUT_OF_BOUNDS: return "index out of bounds";
        case RACHAS_ERR_FILE: return "FILE stream error";
        case RACHAS_ERR_MMAP: return "memory map error";
        case RACHAS_ERR_FWRITE: return "failed to write into file";
        case RACHAS_ERR_FPROCESS: return "input file processing error";
        case RACHAS_ERR_INVALID_ARG: return "invalid argument";
        case RACHAS_ERR_INTERNAL: return "call to function returned with error";

        case RACHAS_ERR_IO: return "I/O error";
        case RACHAS_ERR_FORMAT: return "invalid file format";
        case RACHAS_ERR_MEMORY: return "out of memory";
        default: return "unknown error";
    }
}

/* Red-Black Tree structure and functions
   used for efficient storage and retrieval of sigma indices.
   A sigma index is the position of a symbol in the sigma array of a two way model.
   The tree maintains the minimum difference between keys (epsilon)
   to allow for approximate key matching.
   The tree should not be accessed directly */

#define INF 1.0/0.0

typedef enum { RED, BLACK } Color;

typedef struct RBNode {
    double key; // entries in the two way model matrix
    Color color;
    size_t sigma_index; // index in the sigma array of the two way model its the only data stored in the node
    struct RBNode *left, *right, *parent;
} RBNode;

typedef struct RBTree {
    RBNode *root;
    RBNode *nil;  // sentinel node
    double epsilon; // minimum difference between keys
} RBTree;

RBNode* new_rb_node(RBTree *T, double key, size_t sigma_index){
    /* Provided a tree, key, and sigma index, returns a new node 
    returns NULL on allocation failure */
    RBNode *node = malloc(sizeof(RBNode));
    if (!node) return NULL;
    node->key = key;
    node->sigma_index = sigma_index;
    node->color = RED;
    node->left = node->right = node->parent = T->nil;
    return node;
}

RBTree* new_rb_tree(){
    /* Returns a new Red-Black Tree 
    returns NULL on allocation failure */
    RBTree* T = malloc(sizeof(RBTree));
    if (!T) return NULL;
    T->nil = malloc(sizeof(RBNode));
    if (!T->nil){free(T);return NULL;}
    T->nil->color = BLACK;
    T->nil->sigma_index = 0; // sigma index of keys not found at search (lambda)
    T->nil->left = T->nil->right = T->nil->parent = T->nil;
    T->root = T->nil;
    T->epsilon = INF; 
    return T;
}

/* Utility functions for Red-Black Tree. They do what you would expect */

void free_rb_branch(RBNode *node, RBNode *T_nil){
    if (!T_nil) return;
    if ( node != T_nil){
        free_rb_branch(node->left, T_nil);
        free_rb_branch(node->right, T_nil);
        free(node);
    }
}

void free_rb_tree(RBTree *T){
    if (!T) return;
    free_rb_branch(T->root, T->nil);
    if (T->nil)
        free(T->nil);
    free(T);
}

RBNode* rb_tree_minimum(RBTree *T, RBNode *x){
    while (x->left != T->nil)
        x = x->left;
    return x;
}

RBNode* rb_tree_maximum(RBTree *T, RBNode *x){
    while (x->right != T->nil)
        x = x->right;
    return x;
}

void left_rotate(RBTree *T, RBNode *x){
    RBNode *y = x->right;
    x->right = y->left;

    if (y->left != T->nil)
        y->left->parent = x;

    y->parent = x->parent;

    if (x->parent == T->nil)
        T->root = y;
    else if (x == x->parent->left)
        x->parent->left = y;
    else
        x->parent->right = y;

    y->left = x;
    x->parent = y;
}

void right_rotate(RBTree *T, RBNode *y){
    RBNode *x = y->left;
    y->left = x->right;

    if (x->right != T->nil)
        x->right->parent = y;

    x->parent = y->parent;

    if (y->parent == T->nil)
        T->root = x;
    else if (y == y->parent->right)
        y->parent->right = x;
    else
        y->parent->left = x;

    x->right = y;
    y->parent = x;
}

void rb_insert_fixup(RBTree *T, RBNode *z){
    while (z->parent->color == RED){
        if (z->parent == z->parent->parent->left){
            RBNode *y = z->parent->parent->right;
            if (y->color == RED){  
                z->parent->color = BLACK;
                y->color = BLACK;
                z->parent->parent->color = RED;
                z = z->parent->parent;
            } else {  
                if (z == z->parent->right){
                    z = z->parent;
                    left_rotate(T, z);
                }
                z->parent->color = BLACK;
                z->parent->parent->color = RED;
                right_rotate(T, z->parent->parent);
            }
        } else {  
            RBNode *y = z->parent->parent->left;
            if (y->color == RED){  
                z->parent->color = BLACK;
                y->color = BLACK;
                z->parent->parent->color = RED;
                z = z->parent->parent;
            } else {  
                if (z == z->parent->left){
                    z = z->parent;
                    right_rotate(T, z);
                }
                z->parent->color = BLACK;
                z->parent->parent->color = RED;
                left_rotate(T, z->parent->parent);
            }
        }
    }
    T->root->color = BLACK;
}

void rb_insert(RBTree *T, double key, size_t sigma_index){
    RBNode *z = new_rb_node(T, key, sigma_index);
    RBNode *y = T->nil;
    RBNode *x = T->root;
    
    while (x != T->nil){
        y = x;
        /* on insert compare new key with every key in its path
        to calculate the smallest difference between
        any two keys. (epsilon)*/
        if (z->key < x->key){
            T->epsilon = T->epsilon < x->key - z->key ? T->epsilon : x->key - z->key;
            x = x->left;
        }else if (z->key > x->key){
            T->epsilon = T->epsilon < z->key - x->key ? T->epsilon : z->key - x->key;
            x = x->right;
        }else{
            x = x->right;
        }
    }
    /* epsilon will be divided by 2 (manyfold) outside of the function */
    z->parent = y;

    if (y == T->nil)
        T->root = z;
    else if (z->key < y->key)
        y->left = z;
    else
        y->right = z;

    rb_insert_fixup(T, z);
}

void rb_delete_fixup(RBTree *T, RBNode *x){
    while (x != T->root && x->color == BLACK){
        if (x == x->parent->left){
            RBNode *w = x->parent->right;
            if (w->color == RED){  
                w->color = BLACK;
                x->parent->color = RED;
                left_rotate(T, x->parent);
                w = x->parent->right;
            }
            if (w->left->color == BLACK && w->right->color == BLACK){  
                w->color = RED;
                x = x->parent;
            } else {  
                if (w->right->color == BLACK){
                    w->left->color = BLACK;
                    w->color = RED;
                    right_rotate(T, w);
                    w = x->parent->right;
                }
                w->color = x->parent->color;
                x->parent->color = BLACK;
                w->right->color = BLACK;
                left_rotate(T, x->parent);
                x = T->root;
            }
        } else {
            RBNode *w = x->parent->left;
            if (w->color == RED){
                w->color = BLACK;
                x->parent->color = RED;
                right_rotate(T, x->parent);
                w = x->parent->left;
            }
            if (w->right->color == BLACK && w->left->color == BLACK){
                w->color = RED;
                x = x->parent;
            } else {
                if (w->left->color == BLACK){
                    w->right->color = BLACK;
                    w->color = RED;
                    left_rotate(T, w);
                    w = x->parent->left;
                }
                w->color = x->parent->color;
                x->parent->color = BLACK;
                w->left->color = BLACK;
                right_rotate(T, x->parent);
                x = T->root;
            }
        }
    }
    x->color = BLACK;
}

void rb_delete(RBTree *T, double key){
    RBNode *z = T->root;
    
    while (z != T->nil && z->key != key)
        z = (key < z->key) ? z->left : z->right;

    if (z == T->nil)
        return;

    RBNode *y = z;
    RBNode *x;
    Color yOriginalColor = y->color;

    if (z->left == T->nil){
        x = z->right;
        if (z->parent == T->nil) T->root = x;
        else if (z == z->parent->left) z->parent->left = x;
        else z->parent->right = x;
        x->parent = z->parent;
    } else if (z->right == T->nil){
        x = z->left;
        if (z->parent == T->nil) T->root = x;
        else if (z == z->parent->left) z->parent->left = x;
        else z->parent->right = x;
        x->parent = z->parent;
    } else {
        y = rb_tree_minimum(T, z->right);
        yOriginalColor = y->color;
        x = y->right;

        if (y->parent == z)
            x->parent = y;
        else {
            if (y->parent->left == y) y->parent->left = x;
            else y->parent->right = x;
            x->parent = y->parent;
            y->right = z->right;
            y->right->parent = y;
        }

        if (z->parent == T->nil) T->root = y;
        else if (z == z->parent->left) z->parent->left = y;
        else z->parent->right = y;

        y->parent = z->parent;
        y->left = z->left;
        y->left->parent = y;
        y->color = z->color;
    }

    free(z);
    if (yOriginalColor == BLACK)
        rb_delete_fixup(T, x);
}

int epsilon_equal(double epsilon, double key, double x_key){
    /* On a search consider two keys as equal if their difference is less than tree epsilon */
    double delta = key - x_key;
    delta = delta < 0 ? -delta : delta;
    return delta < epsilon;
}

RBNode* rb_search(RBTree *T, double key){
    RBNode *x = T->root;
    while (x != T->nil && !epsilon_equal(T->epsilon, key, x->key))
        x = (key < x->key) ? x->left : x->right;
    
    return x;
}

void rb_inorder(RBTree *T, RBNode *x){
    if (x != T->nil){
        rb_inorder(T, x->left);
        printf("(%f, %d) ", x->key, x->sigma_index);
        rb_inorder(T, x->right);
    }
}

/* Cell access macro for both two way model and streak model */
#define CELL(mod, i, j) (mod)->cells[(i) * (mod)->treatments + (j)]

/* Vector of double used as cell for two way models*/
typedef struct{
    double *data; //entries in the matrix cell
    size_t len;
} DoubleVector;

/* Vector of long unsigned int used for streak cell in streak model */
typedef struct{
    long unsigned int *data; /* array of streaks in the cell */
    long unsigned int data_count; /* sum of streaks in the cell */
    size_t len;
} LongVector;

/* Number structure used for two way model dot operations that return a set. (4, 5, 6)
   Contains the number itself and the position in the matrix it came from */
typedef struct{
    size_t row, col, pos;
    double key;
} NumberDat;

/* Number set used for two way model dot operations that return a set.
   Basically a vector of NumberDat */
typedef struct{
    size_t len;
    NumberDat **data;
} NumberSet;

/* Symbol structure used for streak model multicotomized strings.
   Contains the symbol itself and the position in the matrix its streak count will be inserted */
typedef struct{
    size_t row, col, pos;
    uint32_t  key;
} SymbolDat;

/* Symbol set used for streak model multicotomized strings.
   Basically a vector of SymbolDat */
typedef struct{
    size_t len;
    SymbolDat **data;
} SymbolSet;

/* Two way model structure */
typedef struct{
    size_t blocks, treatments, total_entries; /* n, m, and total entries in the matrix*/
    size_t *block_entries, *treatment_entries; /* number of entries in each block and treatment */
    
    double effect; /* alpha */
    double *block_effects, *treatment_effects; /* betas, taus */

    uint32_t *sigma;  /* alphabet numbers that correspond to unicode symbols */

    DoubleVector **cells; /* matrix cells */
    RBTree *sigma_index_tree; /* red-black tree for sigma index lookup */
} TwoWayModel;

/* Streak model structure */
typedef struct{
    size_t blocks, treatments, total_entries;
    size_t *block_entries, *treatment_entries;
    
    long unsigned int total_streaks; /* sum of all streaks in the model */
    long unsigned int *block_streaks, *treatment_streaks; /* sum of all streaks in each block and treatment */

    uint32_t *sigma;

    LongVector **cells;
    SymbolSet **multicot_strings; /* vector to store multicotomized strings */
} StreakModel;

/* Memory management functions for the above defined structs */
void free_number_set(NumberSet *number_set){
    if (!number_set) return;
    for (unsigned int dat = 0; dat < number_set->len; dat++){
        if (!number_set->data[dat]) continue;
        free(number_set->data[dat]);
    }
    free(number_set);
}

void free_symbol_set(SymbolSet *symbol_set){
    if (!symbol_set) return;
    for (unsigned int dat = 0; dat < symbol_set->len; dat++){
        if (!symbol_set->data[dat]) continue;
        free(symbol_set->data[dat]);
    }
    free(symbol_set);
}

void free_2w_model(TwoWayModel *model){
    if (!model) return;

    DoubleVector **p_cells = model->cells;
    if (p_cells){
        for (unsigned int cell_number = 0; cell_number < (model->blocks * model->treatments); cell_number++){
            if (!p_cells[cell_number]) continue;
            free(p_cells[cell_number]->data);
            free(p_cells[cell_number]);
        }
    free(p_cells);
    }

    if (model->block_entries) free(model->block_entries);
    if (model->treatment_entries) free(model->treatment_entries);
    if (model->block_effects) free(model->block_effects);
    if (model->treatment_effects) free(model->treatment_effects);
    if (model->sigma) free(model->sigma);

    if (model->sigma_index_tree) free_rb_tree(model->sigma_index_tree);

    free(model);
}

void free_streak_model(StreakModel *stk_model){
    if (!stk_model) return;

    LongVector **p_cells = stk_model->cells;
    if (p_cells){
        for (unsigned int cell_number = 0; cell_number < (stk_model->blocks * stk_model->treatments); cell_number++){
            if (!stk_model->cells[cell_number]) continue;
                free(p_cells[cell_number]->data);
                free(p_cells[cell_number]);
        }
        free(p_cells);
    }

    SymbolSet **p_multicot_strings = stk_model->multicot_strings;
    if (p_multicot_strings){
        for (unsigned int str = 0; str < stk_model->blocks; str++)
            free_symbol_set(p_multicot_strings[str]);

        free(p_multicot_strings);
    }

    if (stk_model->block_entries) free(stk_model->block_entries);
    if (stk_model->treatment_entries) free(stk_model->treatment_entries);
    if (stk_model->block_streaks) free(stk_model->block_streaks);
    if (stk_model->treatment_streaks) free(stk_model->treatment_streaks);
    if (stk_model->sigma) free(stk_model->sigma);

    free(stk_model);
}

/* Two-way model constructor
   Allocates memory for all components of a two-way model 
   Returns a pointer to the newly allocated model or NULL on failure */
TwoWayModel *new_two_way_model(size_t n, size_t m) {
    TwoWayModel *model = malloc(sizeof(TwoWayModel));
    if (!model) return NULL;

    model->blocks = n;
    model->treatments = m;

    model->total_entries = 0;
    model->effect = 0.0;

    model->block_entries = calloc(n ,sizeof(size_t));
    model->treatment_entries = calloc(m, sizeof(size_t));

    model->block_effects = calloc(n, sizeof(double));
    model->treatment_effects = calloc(m, sizeof(double));

    model->sigma = calloc(m, sizeof(uint32_t));

    model->cells = calloc(n * m, sizeof(DoubleVector *));
    model->sigma_index_tree = new_rb_tree();

    if (!(model->block_entries
        && model->treatment_entries
        && model->block_effects
        && model->treatment_effects
        && model->sigma
        && model->cells
        && model->sigma_index_tree)){
        free_2w_model(model);
        return NULL;
    }

    return model;
}

/* Streak model constructor
   Allocates memory for all components of a streak model 
   Returns a pointer to the newly allocated model or NULL on failure */
StreakModel *new_streak_model(size_t n, size_t m) {
    StreakModel *stk_model = malloc(sizeof(StreakModel));
    if (!stk_model) return NULL;

    stk_model->blocks = n;
    stk_model->treatments = m;

    stk_model->total_entries = 0;
    stk_model->total_streaks= 0;

    stk_model->block_entries = calloc(n ,sizeof(size_t));
    stk_model->treatment_entries = calloc(m, sizeof(size_t));

    stk_model->block_streaks = calloc(n, sizeof(long unsigned int));
    stk_model->treatment_streaks = calloc(m, sizeof(long unsigned int));

    stk_model->sigma= calloc(m, sizeof(uint32_t));

    stk_model->cells = calloc(n * m, sizeof(LongVector *));
    stk_model->multicot_strings = calloc(n, sizeof(SymbolSet *));

    if (!(stk_model->block_entries
        && stk_model->treatment_entries
        && stk_model->block_streaks
        && stk_model->treatment_streaks
        && stk_model->sigma
        && stk_model->cells
        && stk_model->multicot_strings)){
        free_streak_model(stk_model);
        return NULL;
    }

    return stk_model;
}

/* Load block effects (betas) into a two-way model from an array in RAM
   Caller MUST verify the length of the array is at least the number of blocks to avoid segfaults
   Effects_arr points to the first element of the array
   *end will point at the last read memory address and should be used to catch errors ensuring the entire array was read */
void load_2w_model_block_effects(RachasErrorInfo *err_info, TwoWayModel *model, double *effects_arr, double **end){
    if (!err_info) return;
    if (!model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (err_info->code) return;
    if (!effects_arr) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_PTR, __func__, "effects_arr");
    if (!end) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_PTR, __func__, "end");
    if (!model->block_effects) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_effects");
    if (err_info->code) return;

    for (unsigned int entry_number = 0; entry_number < model->blocks; entry_number++){
        model->block_effects[entry_number] = *(effects_arr++);
    }
    *end = effects_arr;
}

/* Load treatment effects into a two-way model from an array in RAM
   Caller MUST verify the length of the array is at least the number of treatments to avoid segfaults
   effects_arr points to the first element of the array
   *end will point at the last read memory address and should be used to catch errors ensuring the entire array was read
   other errors will be reported using the err_info structure */
void load_2w_model_treatment_effects(RachasErrorInfo *err_info, TwoWayModel *model, double *effects_arr, double **end){
    if (!err_info) return;
    if (!model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (!effects_arr) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_PTR, __func__, "effects_arr");
    if (!end) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_PTR, __func__, "end");
    if (err_info->code) return ;
    if (!model->treatment_effects) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_effects");
    if (err_info->code) return;

    for (unsigned int entry_number = 0; entry_number < model->treatments; entry_number++){
        model->treatment_effects[entry_number] = *(effects_arr++);
    }
    *end = effects_arr;
}

/* Load sigma values into a two-way model from an array in RAM
   Caller MUST verify the length of the array is at least the number of treatments to avoid segfaults
   sigma_arr points to the first element of the array
   *end will point at the last read memory address and should be used to catch errors ensuring the entire array was read
   other errors will be reported using the err_info structure */
void load_2w_model_sigma(RachasErrorInfo *err_info, TwoWayModel *model, uint32_t *sigma_arr, uint32_t **end){
    if (!err_info) return;
    if (!model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (!sigma_arr) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_PTR, __func__, "effects_arr");
    if (!end) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_PTR, __func__, "end");
    if (!sigma_arr) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_PTR, __func__, "sigma_arr");
    if (err_info->code) return;

    for (unsigned int entry_number = 0; entry_number < model->treatments; entry_number++){
        model->sigma[entry_number] = *(sigma_arr++);
    }
    *end = sigma_arr;
}

/* Set cell[i, j] vector in a two-way model from an array in RAM
   Update total, block and treatment entries accordingly
   Caller MUST verify the length of the array is at least len to avoid segfaults
   If there is a vector already in the cell, it will be replaced
   *end will point at the last read memory address and should be used to catch errors ensuring the entire array was read
   other errors will be reported using the err_info structure */
void set_2w_model_vector(RachasErrorInfo *err_info, TwoWayModel *model, size_t len, size_t i, size_t j, double *in_v, double **end){
    if (!err_info) return;
    if (!model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (err_info->code) return;
    if (!model->sigma_index_tree) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_TREE, __func__, "model.sigma_index_tree");
    if (!model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.cells");
    if (!model->block_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_entries");
    if (!model->treatment_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_entries");
    if (i >= model->blocks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "row");
    if (j >= model->treatments) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "column");
    if (!in_v) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_PTR, __func__, "input vector");
    if (!len) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_INVALID_ARG, __func__, "vector length must be non zero"); 
    if (!end) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_PTR, __func__, "end");
    if (err_info->code) return;
    
    DoubleVector *existing_vector = model->cells[i * model->treatments + j];

    size_t prev_len = 0;
    if (existing_vector){
        prev_len = existing_vector->len;
        for (unsigned int l = 0; l < prev_len; l++){
            rb_delete(model->sigma_index_tree, existing_vector->data[l]);
        }

        free(existing_vector->data);
        free(existing_vector);
    }

    DoubleVector *out_v = malloc(sizeof(DoubleVector));
    if (!out_v){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "out vector"); return;}
    out_v->data = malloc(len * sizeof(double));
    if (!out_v->data){ free(out_v); *err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "out vector.data"); return;}
    
    out_v->len = len;

    for (unsigned int l = 0; l < len; l++){
        out_v->data[l] = *in_v;
        rb_insert(model->sigma_index_tree, *in_v, j);
        ++in_v;
    }

    model->cells[i * model->treatments + j] = out_v;

    len = len - prev_len;
    model->block_entries[i] += len; 
    model->treatment_entries[j] += len;
    model->total_entries += len;

    *end = in_v;
}

/* Two way model dot operations: These are more easily understood by reading the theory "Teoría de rachas.pdf" documentation */

/*2W Dot operation 1*/
size_t prod_total_entries(RachasErrorInfo *err_info, TwoWayModel *model){
    if (!err_info) return 0;
    if (!model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");

    if (err_info->code) return 0;
    return  model->total_entries;
}

/*2W Dot operation 2*/
size_t prod_block_entries(RachasErrorInfo *err_info, TwoWayModel *model, unsigned int i){
    if (!err_info) return 0;
    if (!model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (err_info->code) return 0;
    if (!model->block_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_entries");
    if (i >= model->blocks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "row");

    if (err_info->code) return 0;
    return model->block_entries[i];
}

/*2W Dot operation 3*/
size_t prod_treatment_entries(RachasErrorInfo *err_info, TwoWayModel *model, unsigned int j){
    if (!err_info) return 0;
    if (!model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (err_info->code) return 0;
    if (!model->treatment_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_entries");
    if (j >= model->treatments) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "column");

    if (err_info->code) return 0;
    return model->treatment_entries[j];
}

/*2W Dot operation 4*/
NumberSet *prod_total_num_set(RachasErrorInfo *err_info, TwoWayModel *model){
    if (!err_info) return NULL;
    if (!model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (err_info->code) return 0;
    if (!model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.cells");
    if (err_info->code) return NULL;

    NumberDat **total_data_set = calloc(model->total_entries, sizeof(NumberDat *));
    if (!total_data_set) {*err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "total_data_set"); return NULL;}

    int entry_number = 0;
    for (unsigned int current_row = 0; current_row < model->blocks; current_row++){
        for (unsigned int current_col = 0; current_col < model->treatments; current_col++){
            for (unsigned int pos = 0;  pos < model->cells[current_row * model->treatments + current_col]->len; pos++){
                total_data_set[entry_number] = malloc(sizeof(NumberDat));
                if (!total_data_set[entry_number]) {*err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "total_data_set[entry_number]"); return NULL;}

                total_data_set[entry_number]->row = current_row;
                total_data_set[entry_number]->col = current_col;
                total_data_set[entry_number]->pos = pos;
                total_data_set[entry_number]->key = model->cells[current_row * model->treatments + current_col]->data[pos];

                ++entry_number;
            }
        }
    }

    NumberSet *total_number_set = malloc(sizeof(NumberSet));
    if (!total_number_set) {*err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "total_number_set"); return NULL;}

    total_number_set->data = total_data_set;
    total_number_set->len = model->total_entries;

    return total_number_set;
}

/*2W Dot operation 5*/
NumberSet *prod_block_num_set(RachasErrorInfo *err_info, TwoWayModel *model, unsigned int i){
    if (!err_info) return NULL;
    if (!model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (err_info->code) return NULL;
    if (!model->block_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_entries");
    if (!model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.cells");
    if (i >= model->blocks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "row");
    if (err_info->code) return NULL;

    NumberDat **block_data_set = calloc(model->block_entries[i], sizeof(NumberDat *));
    if (!block_data_set) {*err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "block_data_set"); return NULL;}

    int entry_number = 0;
    for (unsigned int current_col = 0; current_col < model->treatments; current_col++){
        for (unsigned int pos = 0;  pos < model->cells[i * model->treatments + current_col]->len; pos++){
            block_data_set[entry_number] = malloc(sizeof(NumberDat));
            if (!block_data_set[entry_number]) {*err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "block_data_set[entry_number]"); return NULL;}

            block_data_set[entry_number]->row = i;
            block_data_set[entry_number]->col = current_col;
            block_data_set[entry_number]->pos = pos;
            block_data_set[entry_number]->key = model->cells[i * model->treatments + current_col]->data[pos];
            ++entry_number;
        }
    }

    NumberSet *block_number_set = malloc(sizeof(NumberSet));
    if (!block_number_set) {*err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "block_number_set"); return NULL;}

    block_number_set->data = block_data_set;
    block_number_set->len = model->block_entries[i];

    return block_number_set;
}

/*2W Dot operation 6*/
NumberSet *prod_treatment_num_set(RachasErrorInfo *err_info, TwoWayModel *model, unsigned int j){
    if (!err_info) return NULL;
    if (!model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (err_info->code) return NULL;
    if (!model->treatment_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_entries");
    if (j >= model->treatments) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "column");
    if (err_info->code) return NULL;

    NumberDat **treatment_data_set = calloc(model->treatment_entries[j], sizeof(NumberDat *));
    if (!treatment_data_set) {*err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "treatment_data_set"); return NULL;}

    int entry_number = 0;
    for (unsigned int current_row = 0; current_row < model->blocks; current_row++){
        for (unsigned int pos = 0; pos < model->cells[current_row * model->treatments + j]->len; pos++){
            treatment_data_set[entry_number] = malloc(sizeof(NumberDat));
            if (!treatment_data_set[entry_number]) {*err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "treatment_data_set[entry_number]"); return NULL;}

            treatment_data_set[entry_number]->row = current_row;
            treatment_data_set[entry_number]->col = j;
            treatment_data_set[entry_number]->pos = pos;
            treatment_data_set[entry_number]->key = model->cells[current_row * model->treatments + j]->data[pos];
            ++entry_number;
        }
    }

    NumberSet *treatment_number_set = malloc(sizeof(NumberSet));
    if (!treatment_number_set) {*err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "treatment_number_set"); return NULL;}

    treatment_number_set->data = treatment_data_set;
    treatment_number_set->len = model->treatment_entries[j];

    return treatment_number_set;
}

/* Comparison function for qsort with NumberDat by key ascending */
int comp_key_asc(const void *a, const void *b) {
    const NumberDat *na = *(const NumberDat **)a;
    const NumberDat *nb = *(const NumberDat **)b;

    if (na->key < nb->key) return -1;
    else if (na->key > nb->key) return 1;
    else return 0;
}

/* Comparison function for qsort with NumberDat by key descending */
int comp_key_desc(const void *a, const void *b) {
    const NumberDat *na = *(const NumberDat **)a;
    const NumberDat *nb = *(const NumberDat **)b;

    if (na->key > nb->key) return -1;
    else if (na->key < nb->key) return 1;
    else return 0;
}

/* Standard default function for multicotomization 
   Returns the sigma value for a given x 
   WARNING: This function assumes that the sigma_index_tree is properly initialized and that the key is within the range of the tree 
   This function has low error detection capability */
uint32_t rachas_std_f(const double x, TwoWayModel *two_w_model){
    if (!two_w_model) return 0;
    if (!two_w_model->sigma_index_tree) return 0;
    
    RBTree *T = two_w_model->sigma_index_tree;
    RBNode *result_node = rb_search(T, x);

    return two_w_model->sigma[result_node->sigma_index];
}

/* Set streak count in a streak model matrix[i,j,k] updating also the counts in the cell, and block i. 
   DOES NOT UPDATE THE COUNT OF THE TREATMENT j, THAT SHOULD BE DONE AFTERWARDS
   Allocates a new LongVector if needed
   Errors are reported using the err_info structure */
void set_streak_count(RachasErrorInfo *err_info, TwoWayModel *two_w_model, StreakModel *stk_model, unsigned int i, unsigned int j, unsigned int k, unsigned long stk_count){
    if (!err_info) return;
    if (!two_w_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (!stk_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (err_info->code) return;

    if (two_w_model->blocks != stk_model->blocks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_INVALID_ARG, __func__, "mismatched model block counts");
    if (two_w_model->treatments != stk_model->treatments) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_INVALID_ARG, __func__, "mismatched model treatment counts");
    if (!two_w_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.cells");
    if (!stk_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.cells");
    if (!stk_model->block_streaks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_streaks");
    if (i >= two_w_model->blocks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "row");
    if (j >= two_w_model->treatments) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "column");
    if (err_info->code) return; 

    LongVector *existing_vector = stk_model->cells[i * stk_model->treatments + j];

    if (!existing_vector){
        existing_vector = malloc(sizeof(LongVector));
        if (!existing_vector){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "existing_vector"); return;}
        existing_vector->len = two_w_model->cells[i * two_w_model->treatments + j]->len;
        existing_vector->data = calloc(existing_vector->len, sizeof(long unsigned int));
        if (!existing_vector->data){ free(existing_vector); *err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "existing_vector.data"); return;}
        existing_vector->data_count = 0;
    }

    long unsigned int count = stk_count - existing_vector->data[k];
    existing_vector->data[k] = stk_count;

    existing_vector->data_count += count;
    stk_model->block_streaks[i] += count;
    stk_model->total_streaks += count;

    stk_model->cells[i * stk_model->treatments + j] = existing_vector;
}

/* Multicotomize block i of a two-way model, set the proper streak counts in the streak model using f(), 
   On success return the policotomized string of the block i.
    On failure return NULL and set err_info accordingly.  
    NOTE: THIS FUNCTION IS SAFER THAN THE THREADED VERSION */
SymbolSet *multicotomize_2w_block(RachasErrorInfo *err_info, TwoWayModel *two_w_model, StreakModel *stk_model, unsigned int i, uint32_t (*f)(const double, TwoWayModel *)){
    if (!err_info) return NULL;
    if (!two_w_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (!stk_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "stk_model");
    if (!f) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_PTR, __func__, "function pointer");
    if (err_info->code) return NULL;

    if (two_w_model->blocks != stk_model->blocks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_INVALID_ARG, __func__, "mismatched model block counts");
    if (two_w_model->treatments != stk_model->treatments) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_INVALID_ARG, __func__, "mismatched model treatment counts");
    if (i >= two_w_model->blocks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "row");
    if (!two_w_model->block_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_entries");
    if (!two_w_model->treatment_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_entries");
    if (!two_w_model->block_effects) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_effects");
    if (!two_w_model->treatment_effects) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_effects");
    if (!two_w_model->sigma) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.sigma");
    if (!two_w_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.cells");
    if (!two_w_model->sigma_index_tree) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_TREE, __func__, "model.sigma_index_tree");
    if (!stk_model->block_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.block_entries");
    if (!stk_model->treatment_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.treatment_entries");
    if (!stk_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.cells");
    if (!stk_model->block_streaks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_streaks");
    if (!stk_model->treatment_streaks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_streaks");
    if (!stk_model->sigma) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.sigma");
    if (!stk_model->multicot_strings) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.multicot_strings");
    if (!stk_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.cells");
    if (err_info->code) return NULL;

    SymbolSet *multicot_str = malloc(sizeof(SymbolSet));
    multicot_str->data = calloc(stk_model->block_entries[i], sizeof(SymbolDat *));
    multicot_str->len = stk_model->block_entries[i];

    NumberSet *block_number_set = prod_block_num_set(err_info, two_w_model, i);
    qsort(block_number_set->data, block_number_set->len, sizeof(NumberDat *), comp_key_asc);

    int stk_count = 1;
    NumberDat *next_num = block_number_set->data[0];
    uint32_t next_symbol_key = f(next_num->key, two_w_model);

    SymbolDat *new_symbol = malloc(sizeof(SymbolDat));

    new_symbol->row = next_num->row;
    new_symbol->col = next_num->col;
    new_symbol->pos = next_num->pos;
    new_symbol->key = next_symbol_key;
    
    multicot_str->data[0] = new_symbol;
    set_streak_count(err_info, two_w_model, stk_model, new_symbol->row, new_symbol->col, new_symbol->pos, stk_count);
    if (err_info->code){
        *err_info = RACHAS_ERR_INFO(RACHAS_ERR_INTERNAL, __func__, "set_streak_count()");
        free_symbol_set(multicot_str);
        free_number_set(block_number_set);
        return NULL;
    }

    SymbolDat *prev_symbol = new_symbol;

    for (unsigned int dat = 1; dat < block_number_set->len; dat++){
        next_num = block_number_set->data[dat];
        next_symbol_key = f(next_num->key, two_w_model);

        if (prev_symbol->key != next_symbol_key) ++stk_count;
        new_symbol = malloc(sizeof(SymbolDat));

        new_symbol->row = next_num->row;
        new_symbol->col = next_num->col;
        new_symbol->pos = next_num->pos;
        new_symbol->key = next_symbol_key;
        
        multicot_str->data[dat] = new_symbol;
        set_streak_count(err_info, two_w_model, stk_model, new_symbol->row, new_symbol->col, new_symbol->pos, stk_count);
        if (err_info->code){
            *err_info = RACHAS_ERR_INFO(RACHAS_ERR_INTERNAL, __func__, "set_streak_count()");
            free_symbol_set(multicot_str);
            free_number_set(block_number_set);
            return NULL;
        }
        prev_symbol = new_symbol;
    }
    free_number_set(block_number_set);

    return multicot_str;
}

/* Multicotomize a two-way model into a streak model using f() as the multicotomization function. 
   return a pointer to the newly allocated streak model on success, or NULL on failure setting err_info accordingly. 
   NOTE: THIS FUNCTION IS SAFER THAN THE THREADED VERSION */
StreakModel *multicotomize_2w_model(RachasErrorInfo *err_info, TwoWayModel *two_w_model, uint32_t (*f)(const double, TwoWayModel*)){
    if (!err_info) return NULL;
    if (!two_w_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (err_info->code) return NULL;

    if (!two_w_model->block_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_entries");
    if (!two_w_model->treatment_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_entries");
    if (!two_w_model->block_effects) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_effects");
    if (!two_w_model->treatment_effects) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_effects");
    if (!two_w_model->sigma) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.sigma");
    if (!two_w_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.cells");
    if (!two_w_model->sigma_index_tree) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_TREE, __func__, "model.sigma_index_tree");
    if (err_info->code) return NULL;

    StreakModel *stk_model = new_streak_model(two_w_model->blocks, two_w_model->treatments);
    if (!stk_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "stk_model");
    if (err_info->code) return NULL;

    stk_model->total_entries = two_w_model->total_entries;

    /* inherit the entries and alphabet from the two-way model to the streak model */
    for (unsigned int col = 0; col < stk_model->treatments; col++)
        stk_model->treatment_entries[col] = two_w_model->treatment_entries[col];

    for (unsigned int row = 0; row < stk_model->blocks; row++)
        stk_model->block_entries[row] = two_w_model->block_entries[row];

    for (unsigned int col = 0; col < stk_model->treatments; col++)
        stk_model->sigma[col] = two_w_model->sigma[col];

    /* Multicotomize each block and set the streak counts in the streak model */
    for (unsigned int i = 0; i < two_w_model->blocks; i++){
        stk_model->multicot_strings[i] = multicotomize_2w_block(err_info, two_w_model, stk_model, i, f); 
    }

    /* Count and set the total number of streaks in each treatment */
    size_t count = 0;
    for (unsigned int j = 0; j < stk_model->treatments; j += 1){
        count = 0;
        for (unsigned int i = 0; i < stk_model->blocks; i++){
            count += stk_model->cells[i * stk_model->treatments + j]->data_count;
        }
        stk_model->treatment_streaks[j] = count;
    }

    if (err_info->code){
        free_streak_model(stk_model);
        return NULL;
    }
    return stk_model;
}

/* Thread data structure for multicotomization and treatment streak counting*/
typedef struct{
    unsigned int thread_id;
    int thread_count;
    RachasErrorInfo *err_info;
    TwoWayModel *two_w_model;
    StreakModel *stk_model;
    size_t *shared_index;
    uint32_t (*f)(const double, TwoWayModel *);
    mutex_t *shared_index_mutex;
} ThreadData;

/* Multicotomize a block of a two-way model, set the proper streak counts in the streak model using f(), set the policotomized string of the block in the streak model.
   This function is designed to be run in multiple threads simultaneously. 
   Each thread will obtain the next block to multicotomize from the shared index until all blocks are done.
   Errors are reported using the err_info structure in the ThreadData. 
   NOTE: The caller MUST ensure that the two-way model and streak model are properly initialized and compatible before calling this function. 
   Also, the caller MUST ensure that the shared_index and shared_index_mutex are properly initialized and shared among all threads. */
#ifdef _WIN32
DWORD WINAPI multicotomize_worker(void *args)
#else
void *multicotomize_worker(void *args)
#endif
{
    ThreadData *data = (ThreadData*) args;

    RachasErrorInfo *err_info = data->err_info;
    TwoWayModel *two_w_model = data->two_w_model;
    StreakModel *stk_model = data->stk_model;
    uint32_t (*f)(const double, TwoWayModel *) = data->f;

#ifdef _WIN32
    if (!err_info) return 0;
#else
    if (!err_info) return;
#endif

    if (!two_w_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (!stk_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "stk_model");
    if (!f) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_PTR, __func__, "function pointer");

#ifdef _WIN32
    if (err_info->code) return 0;
#else
    if (err_info->code) return;
#endif

    if (two_w_model->blocks != stk_model->blocks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_INVALID_ARG, __func__, "mismatched model block counts");
    if (two_w_model->treatments != stk_model->treatments) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_INVALID_ARG, __func__, "mismatched model treatment counts");
    if (!two_w_model->block_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_entries");
    if (!two_w_model->treatment_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_entries");
    if (!two_w_model->block_effects) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_effects");
    if (!two_w_model->treatment_effects) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_effects");
    if (!two_w_model->sigma) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.sigma");
    if (!two_w_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.cells");
    if (!two_w_model->sigma_index_tree) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_TREE, __func__, "model.sigma_index_tree");
    if (!stk_model->block_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.block_entries");
    if (!stk_model->treatment_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.treatment_entries");
    if (!stk_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.cells");
    if (!stk_model->block_streaks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_streaks");
    if (!stk_model->treatment_streaks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_streaks");
    if (!stk_model->sigma) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.sigma");
    if (!stk_model->multicot_strings) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.multicot_strings");
    if (!stk_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.cells");

#ifdef _WIN32
    if (err_info->code) return 0;
#else
    if (err_info->code) return;
#endif
    
    while (1){
        mutex_lock(data->shared_index_mutex);
        size_t i = *(data->shared_index);

        if (i >= two_w_model->blocks){
            mutex_unlock(data->shared_index_mutex);
            break;
        }

        *(data->shared_index) = i+1;
        mutex_unlock(data->shared_index_mutex);

        SymbolSet *multicot_str = malloc(sizeof(SymbolSet));
        multicot_str->data = calloc(stk_model->block_entries[i], sizeof(SymbolDat *));
        multicot_str->len = stk_model->block_entries[i];

        NumberSet *block_number_set = prod_block_num_set(err_info, two_w_model, i);
        qsort(block_number_set->data, block_number_set->len, sizeof(NumberDat *), comp_key_asc);

        int stk_count = 1;
        NumberDat *next_num = block_number_set->data[0];
        uint32_t next_symbol_key = f(next_num->key, two_w_model);

        SymbolDat *new_symbol = malloc(sizeof(SymbolDat));

        new_symbol->row = next_num->row;
        new_symbol->col = next_num->col;
        new_symbol->pos = next_num->pos;
        new_symbol->key = next_symbol_key;
        
        multicot_str->data[0] = new_symbol;
        set_streak_count(err_info, two_w_model, stk_model, new_symbol->row, new_symbol->col, new_symbol->pos, stk_count);

        SymbolDat *prev_symbol = new_symbol;

        for (unsigned int dat = 1; dat < block_number_set->len; dat++){
            next_num = block_number_set->data[dat];
            next_symbol_key = f(next_num->key, two_w_model);

            if (prev_symbol->key != next_symbol_key) ++stk_count; 

            new_symbol = malloc(sizeof(SymbolDat));

            new_symbol->row = next_num->row;
            new_symbol->col = next_num->col;
            new_symbol->pos = next_num->pos;
            new_symbol->key = next_symbol_key;
            
            multicot_str->data[dat] = new_symbol;
            set_streak_count(err_info, two_w_model, stk_model, new_symbol->row, new_symbol->col, new_symbol->pos, stk_count);

            prev_symbol = new_symbol;
        }
        free_number_set(block_number_set);

       stk_model->multicot_strings[i] = multicot_str;
    }
    
#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif
}

/* Threaded function to add treatment streak counts */
#ifdef _WIN32
DWORD WINAPI add_treatment_stk_count_worker(void *args)
#else
void *add_treatment_stk_count_worker(void *args)
#endif
{
    ThreadData *data = (ThreadData*) args;

    RachasErrorInfo *err_info = data->err_info;
    unsigned int thread_id = data->thread_id;
    StreakModel *stk_model = data->stk_model;
    int thread_count = data->thread_count;

#ifdef _WIN32
    if (!err_info) return 0;
#else
    if (!err_info) return;
#endif

    if (!stk_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "stk_model");

#ifdef _WIN32
    if (err_info->code) return 0;
#else
    if (err_info->code) return;
#endif

    if (!stk_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.cells");
    if (!stk_model->treatment_streaks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_streaks");
    if (!stk_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.cells");

#ifdef _WIN32
    if (err_info->code) return 0;
#else
    if (err_info->code) return;
#endif

    size_t count = 0;
    for (unsigned int j = thread_id; j < stk_model->treatments; j += thread_count){
        count = 0;
        for (unsigned int i = 0; i < stk_model->blocks; i++){
            count += stk_model->cells[i * stk_model->treatments + j]->data_count;
        }
        stk_model->treatment_streaks[j] = count;
    }

#ifdef _WIN32
    return 0;
#else
    return NULL;
#endif 
}

/* Threaded multicotomize a two-way model into a streak model using f() as the multicotomization function */
StreakModel *t_multicotomize_2w_model(RachasErrorInfo *err_info, TwoWayModel *two_w_model,  uint32_t (*f)(const double, TwoWayModel*), int thread_count){
    if (!err_info) return NULL;
    if (thread_count < 1) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_INVALID_ARG, __func__, "thread_count must be at least 1");
    if (!two_w_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "model");
    if (err_info->code) return NULL;

    if (!two_w_model->block_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_entries");
    if (!two_w_model->treatment_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_entries");
    if (!two_w_model->block_effects) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.block_effects");
    if (!two_w_model->treatment_effects) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.treatment_effects");
    if (!two_w_model->sigma) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.sigma");
    if (!two_w_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "model.cells");
    if (!two_w_model->sigma_index_tree) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_TREE, __func__, "model.sigma_index_tree");
    if (err_info->code) return NULL;

    StreakModel *stk_model = new_streak_model(two_w_model->blocks, two_w_model->treatments);
    if (!stk_model){ *err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "stk_model"); goto cleanup;}

    stk_model->total_entries = two_w_model->total_entries;
    /* Inherit treatment_entries, block_entries and alphabet*/
    for (unsigned int col = 0; col < stk_model->treatments; col++)
        stk_model->treatment_entries[col] = two_w_model->treatment_entries[col];

    for (unsigned int row = 0; row < stk_model->blocks; row++)
        stk_model->block_entries[row] = two_w_model->block_entries[row];

    for (unsigned int col = 0; col < stk_model->treatments; col++)
        stk_model->sigma[col] = two_w_model->sigma[col];

    thread_t *threads = calloc(thread_count, sizeof(thread_t));
    if (!threads){ *err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "threads"); goto cleanup;}
    ThreadData **thread_args = calloc(thread_count, sizeof(ThreadData*));
    if (!thread_args){ *err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "thread_args"); goto cleanup;}

    size_t shared_index = 0;
    mutex_t index_mutex;
    int index_mutex_initialized = 0;
    mutex_init(&index_mutex);
    index_mutex_initialized = 1;

    for (unsigned int i = 0; i < thread_count; i++){
    thread_args[i] = malloc(sizeof(ThreadData));
        thread_args[i]->thread_id = i,
        thread_args[i]->thread_count = thread_count,
        thread_args[i]->err_info = err_info,
        thread_args[i]->two_w_model = two_w_model,
        thread_args[i]->stk_model = stk_model,
        thread_args[i]->shared_index = &shared_index,
        thread_args[i]->f = f,
        thread_args[i]->shared_index_mutex = &index_mutex;
    }

    for (unsigned int i = 0; i < thread_count; i++) {
        thread_create(&threads[i], multicotomize_worker, (void*) thread_args[i]);
    }

    for (unsigned int i = 0; i < thread_count; i++) {
        thread_join(threads[i]);
    }

    for (unsigned int i = 0; i < thread_count; i++) {
        thread_create(&threads[i], add_treatment_stk_count_worker, (void*) thread_args[i]);
    }

    for (unsigned int i = 0; i < thread_count; i++) {
        thread_join(threads[i]);
    }

    cleanup:
    if (thread_args){
    for (unsigned int arg = 0; arg < arg; arg++){
        free(thread_args[arg]);
    }
    free(thread_args);
    }

    if (threads) free(threads);

    if (index_mutex_initialized) mutex_destroy(&index_mutex);

    if (err_info->code){
        free_streak_model(stk_model);
        return NULL;
    }
    return stk_model;
}

/* Streak Model dot operations: These are better understood after reading the theorical documentarion "Teoría de Rachas.pdf"*/

/*STK Dot operation 1*/
long unsigned int streak_at(RachasErrorInfo *err_info, StreakModel *stk_model, unsigned int i, unsigned int j, unsigned int k){
    if (!err_info) return 0;
    if (!stk_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "stk_model");
    if (err_info->code) return 0;
    if (i >= stk_model->blocks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "row");
    if (j >= stk_model->treatments) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "column");
    if (!stk_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.cells");
    if (err_info->code) return 0;

    LongVector *result_cell = CELL(stk_model, i, j);
    if (!result_cell) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "cell");
    if (k >= result_cell->len) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "cell[k]");
    if (err_info->code) return 0;

    return result_cell->data[k];
}

/*STK Dot operation 2*/
long unsigned int streaks_in_cell(RachasErrorInfo *err_info, StreakModel *stk_model, unsigned int i, unsigned int j){
    if (!err_info) return 0;
    if (!stk_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "stk_model");
    if (err_info->code) return 0;
    if (i >= stk_model->blocks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "row");
    if (j >= stk_model->treatments) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "column");
    if (!stk_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.cells");
    if (err_info->code) return 0;

    LongVector *result_cell = CELL(stk_model, i, j);
    if (!result_cell) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "cell");
    if (err_info->code) return 0;

    return CELL(stk_model, i,j )->data_count;
}

/*STK Dot operation 3*/
double streak_avg_in_cell(RachasErrorInfo *err_info, StreakModel *stk_model, unsigned int i, unsigned int j){
    if (!err_info) return 0;
    if (!stk_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "stk_model");
    if (err_info->code) return 0;
    if (i >= stk_model->blocks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "row");
    if (j >= stk_model->treatments) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "column");
    if (!stk_model->cells) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.cells");
    if (err_info->code) return 0;

    LongVector *result_cell = CELL(stk_model, i, j);
    if (!result_cell) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "cell");
    if (err_info->code) return 0;

    return (double) result_cell->data_count / (double) result_cell->len;
}

/*STK Dot operation 4*/
long unsigned int streaks_in_block(RachasErrorInfo *err_info, StreakModel *stk_model, unsigned int i){
    if (!err_info) return 0;
    if (!stk_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "stk_model");
    if (err_info->code) return 0;
    if (!stk_model->block_streaks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.block_streaks");
    if (i >= stk_model->blocks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "row");
    if (err_info->code) return 0;

    return stk_model->block_streaks[i];
}

/*STK Dot operation 5*/
long unsigned int streaks_in_treatment(RachasErrorInfo *err_info, StreakModel *stk_model, unsigned int j){
    if (!err_info) return 0;
    if (!stk_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "stk_model");
    if (err_info->code) return 0;
    if (j >= stk_model->treatments) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "column");
    if (!stk_model->treatment_streaks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.treatment_streaks");
    if (err_info->code) return 0;

    return stk_model->treatment_streaks[j];
}
/*STK Dot operation 6*/
double streak_avg_in_block(RachasErrorInfo *err_info, StreakModel *stk_model, unsigned int i){
    if (!err_info) return 0;
    if (!stk_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "stk_model");
    if (err_info->code) return 0;
    if (!stk_model->block_streaks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.block_streaks");
    if (!stk_model->block_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.block_entries");
    if (i >= stk_model->blocks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "row");
    if (err_info->code) return 0;

    return (double) stk_model->block_streaks[i] / (double) stk_model->block_entries[i];
}
/*STK Dot operation 7*/
double streak_avg_in_treatment(RachasErrorInfo *err_info, StreakModel *stk_model, unsigned int j){
    if (!err_info) return 0;
    if (!stk_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "stk_model");
    if (err_info->code) return 0;
    if (!stk_model->treatment_entries) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.treatment_entries");
    if (!stk_model->treatment_streaks) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_VECTOR, __func__, "stk_model.treatment_streaks");
    if (j >= stk_model->treatments) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_OUT_OF_BOUNDS, __func__, "column");
    if (err_info->code) return 0;

    return (double) stk_model->treatment_streaks[j] / (double) stk_model->treatment_entries[j];
}
/*STK Dot operation 8*/
long unsigned int streaks_total(RachasErrorInfo *err_info, StreakModel *stk_model){
    if (!err_info) return 0;
    if (!stk_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "stk_model");
    if (err_info->code) return 0;

    return stk_model->total_streaks;
}
/*STK Dot operation 9*/
double streak_avg_total(RachasErrorInfo *err_info, StreakModel *stk_model){
    if (!err_info) return 0;
    if (!stk_model) *err_info = RACHAS_ERR_INFO(RACHAS_ERR_NULL_MODEL, __func__, "stk_model");
    if (err_info->code) return 0;

    return (double) stk_model->total_streaks / (double) stk_model->total_entries;
}

#define READBUFSIZE 4096    /* must be at least 1, recommended 4KB or 8KB */
#define PATHBUFSIZE 512     /* max path length for input/output filenames */
#define LEXBUFSIZE 128      /* max amount of characters for a single number in the 2w model csv. LAST PLACE IS RESERVED FOR NULL CHAR 00 */
#define ERRBUFSIZE 256      /* max amount of characters for .log file error messages LAST PLACE IS RESERVED FOR NULL CHAR 00 */
#define EPSILON_MAX_REF 2e-16 /* ~1.5*10^-5 epsilon shall not be larger than this */
#define TRUE 1
#define FALSE 0

/* list of characters considered as whitespace */
int is_space(int c){
    switch (c){
        case ' ':
        case '\f':
        case '\r':
        case '\t':
        case '\v':
        return 1;
        
        default:
        return 0;
    }
}
/* list of characters considered as separators */
int is_separator(int c){
    switch (c){
        case ' ':
        case '\f':
        case '\r':
        case '\t':
        case '\v':
        case '|':
        case '\n':
        case ',':
        return 1;
        
        default:
        return 0;
    }
}

/* list of characters that can begin a number */
int begins_num(int c){
    switch (c){
        case '0':
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
        case '+':
        case '-':
        case '.':
        return 1;

        default:
        return 0;
    }
}

/* Macro to push a character from a number to the lexical buffer in fprocess_2_w_model() */
#define LEXBUF_PUSH()                                                     \
        if (lb_load < LEXBUFSIZE - 1) {                                   \
            lex_buf[lb_load] = *s;                                        \
            lb_load++;                                                    \
            col++;                                                        \
            s++;                                                          \
        } else {                                                          \
        state = 0;                                                        \
            err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,      \
                "Error: line %d, column %d. Number too long, "            \
                "a maximum of 127 characters is accepted\n",              \
                line, col);                                               \
        }                                                                 \

/* Process a two-way model csv file into a binary file:
   The csv must contain only ASCII characters, numbers separated by spaces, tabs, commas or new lines.
   Lines starting with # are comments and ignored.
   The first non-comment, non-whitespace character must be a number or a UTF-8 Byte Order Mark.
   Numbers are read as double precision floating point values.
   The first line must contain two numbers: the number of blocks (n) and the number of treatments (m).
   The next n lines must contain m numbers each, representing the effects of each treatment in each block.
   The total number of entries is n*m.
   The output binary file will contain the following data in order:
   - size_t n: number of blocks
   - size_t m: number of treatments
   - model effect (alpha)
   - double block_effects[n]: effects of each block
   - double treatment_effects[m]: effects of each treatment

   - long unsigned int cells[n*m]: (len) number of entries in each cell
   - double entries[n*m]: the entries of the model in row-major order as [len][data... (len times)] for each cell

   0-length cells are not permitted.
   - double sigma[m]: alphabet of the model
   The function returns a RachasErrorInfo structure containing error information if any error occurs.
   Each case in the switch is a state in a finite state machine
   const char *filename must match the input .csv file name with no extension 
   Further (almost all) information on this function is found on docs.md */
RachasErrorInfo fprocess_2w_model(const char* filename){
    char in_name[PATHBUFSIZE];
    char out_name[PATHBUFSIZE];
    char tmp_name[PATHBUFSIZE];

    char err_buf[ERRBUFSIZE];
    size_t err_len = 0;
    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"%s(): ", __func__);

    snprintf(out_name, sizeof(out_name), "%s.log", filename);
    remove(out_name);

    snprintf(in_name, sizeof(in_name), "%s.csv", filename);
    snprintf(tmp_name, sizeof(tmp_name), "%s.bin.tmp", filename);
    snprintf(out_name, sizeof(out_name), "%s.bin", filename);

    size_t placeholder = 0;

    unsigned int state = 1;
    unsigned int line = 1;
    unsigned int col = 1;
    
    size_t n = 0, m = 0, len = 0;
    unsigned int count_n = 0, count_m = 0;

    char lex_buf[LEXBUFSIZE];
    size_t lb_load = 0;
    char *l = lex_buf;

    size_t read_bytes = 0;
    char buf[READBUFSIZE];
    char *s, *end; /* state machine reading head, error checking pointer for strtod() and strtoul()*/

    FILE *f_in = fopen(in_name, "rb");
    if (!f_in){ return RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "input csv");}

    FILE *f_out = fopen(tmp_name, "wb+");
    if (!f_out){ if (f_in) fclose(f_in); return RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "output bin");}

    long size_pos = ftell(f_out);
    fwrite(&placeholder, sizeof(size_t), 1, f_out); /* placeholder space in file for n */
    fwrite(&placeholder, sizeof(size_t), 1, f_out); /* placeholder space in file for m */

    /* syscall to read buffered input file*/
    while (read_bytes = fread(buf, sizeof(char), READBUFSIZE, f_in)){
        s = buf; /* return machine reading head to beginning of buffer */

        /* state machine */
        while(s-buf < read_bytes && state && state != 30){
            switch (state){
                case 1: /* initial state */
                if (is_space(*s)){
                    state = 4;
               } 
                else if (begins_num(*s)){
                    state = 6;
                    LEXBUF_PUSH();
                }
                else if (*s == 0xFFFFFFEF || *s == 0xEF){
                    state = 2;
                }
                else if (*s == '#'){
                    state = 5;
                }
                else{
                    state = 0;
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len ,"Error: Expected file start with number, comment or UTF-8 Byte Order Mark.\n");
                }
                s++;

                break;

                case 2: /* UTF-8 Byte Order Mark second byte*/
                if (*s == 0xFFFFFFBB || *s == 0xBB)
                    state = 3;

                else{
                    state = 0;
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len, "Error: Expected file start with number, comment or UTF-8 Byte Order Mark.\n");
                }
                s++;

                break;
                 
                case 3: /* UTF-8 Byte Order Mark third byte */
                if (*s == 0xFFFFFFBF || *s == 0xBF)
                    state = 4;

                else{
                    state = 0;
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len, "Error: Expected file start with number, comment or UTF-8 Byte Order Mark.\n");
                }
                s++;

                break;

                case 4: /* begin comment or alpha*/
                if (is_space(*s)){
                    state = 4;
                    s++;
                    col++;
                }
                else if (*s == '#'){
                    state = 5;
                    s++;
                    col++;
                }
                else if (begins_num(*s)){
                    state = 6;
                    LEXBUF_PUSH();
                }else{
                    state = 0;
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len, "Error at line %d, column %d : Read \'%c\'; expected \'#\' or number.\n",line, col, *s);
                }

                break;

                case 5: /* skip comment 5*/
                if (*s == '\n'){
                    state = 4;
                    col = 1;
                    line++;
                }
                s++;

                break;

                case 6: /* load alpha in buffer */
                if (is_separator(*s)){
                    lex_buf[lb_load] = 0x00;
                    double alpha = strtod(l, &end);
                    if (end-lex_buf != lb_load){
                        state = 0;
                        err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len, "Error: line %d, column %d. Unknown number.\n", line, col);

                    }else{
                    lb_load = 0;
                    l = lex_buf;
                    state = 7;
                    fwrite(&alpha, sizeof(double), 1, f_out);
                    }

                }else{
                    LEXBUF_PUSH();
                }

                break;

                case 7: /* skip spaces and commas 7 */

                if (is_space(*s) || *s == ','){
                    s++;
                    col++;
                }else if (*s == '\n'){
                    s++;
                    line++;
                    col = 1;
                    state = 8;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len, "Error: line %d, column %d. Expected \',\' and got \'%c\'.\n", line, col, *s);
                    state = 0;
                }

                break;

                case 8: /* begin comment or betas vector */
                if (is_space(*s)){
                    s++;
                    col++;
                }else if (*s == '#'){
                    s++;
                    col ++;
                    state = 9;
                }else if (begins_num(*s)){
                    LEXBUF_PUSH();
                    state = 10;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected \'#\' or number.\n", line, col, *s);
                    state = 0;
                }
                break;

                case 9: /* skip comment 9*/
                if (*s == '\n'){
                    s++;
                    line++;
                    col = 1;
                    state = 8;
                }else{
                    s++;
                    col++;
                }
                break;

                case 10: /* load beta in buffer */
                if (is_separator(*s)){
                    lex_buf[lb_load] = 0x00;
                    double beta = strtod(l, &end);
                    if (end-lex_buf != lb_load){
                        state = 0;
                        err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len, "Error: line %d, column %d. Unknown number.\n", line, col);
                    }else{
                        lb_load = 0;
                        l = lex_buf;
                        state = 11;
                        fwrite(&beta, sizeof(double), 1, f_out);
                        n++;
                    }
                }else{
                    LEXBUF_PUSH();
                }
                
                break;

                case 11: /* skip spaces 11*/
                if (is_space(*s)){
                    s++;
                    col++;
                }else if (*s == ','){
                    state = 12;
                    s++;
                    col++;
                }else if (*s == '\n'){
                    state = 14;
                    s++;
                    col = 1;
                    line++;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected \',\'\n", line, col, *s);
                    state = 0;
                }
                break;

                case 12: /* begin another beta or finish betas vector */
                if (is_space(*s)){
                    s++;
                    col++;
                }else if (*s == ','){
                    state = 13;
                    s++;
                    col++;
                }else if (begins_num(*s)){
                    LEXBUF_PUSH();
                    state = 10;
                }else if (*s == '\n'){
                    state = 14;
                    s++;
                    col = 1;
                    line++;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected \',\' or number.\n", line, col, *s);
                    state = 0;
                }

                break;

                case 13: /* skip spaces and commas 13 */
                if (is_space(*s) || *s == ','){
                    s++;
                    col++;
                }else if (*s == '\n'){
                    s++;
                    line++;
                    col = 1;
                    state = 14;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected \',\' or Line Feed.\n", line, col, *s);
                    state = 0;
                }

                break;

                case 14: /* begin comment or tau vector */
                if (is_space(*s)){
                    s++;
                    col++;
                }else if (*s == '#'){
                    s++;
                    col ++;
                    state = 15;
                }else if (begins_num(*s)){
                    LEXBUF_PUSH();
                    state = 16;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected \'#\' or number.\n", line, col, *s);
                    state = 0;
                }
                break;

                case 15: /* skip comment 15 */
                if (*s == '\n'){
                    s++;
                    line++;
                    col = 1;
                    state = 14;
                }else{
                    s++;
                    col++;
                }

                break;

                case 16: /* load tau in buffer */
                if (is_separator(*s)){
                    lex_buf[lb_load] = 0x00;
                    double tau = strtod(l, &end);
                    if (end-lex_buf != lb_load){
                        state = 0;
                        err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len, "Error: line %d, column %d. Unknown number.\n", line, col);
                    }else{
                        lb_load = 0;
                        l = lex_buf;
                        state = 17;
                        fwrite(&tau, sizeof(double), 1, f_out);
                        m++;
                    }
                }else{
                    LEXBUF_PUSH();
                }
                
                break;

                case 17: /* skip spaces 17 */
                if (is_space(*s)){
                    s++;
                    col++;
                }else if (*s == ','){
                    state = 18;
                    s++;
                    col++;
                }else if (*s == '\n'){

                    fseek(f_out, size_pos, SEEK_SET);
                    fwrite(&n, sizeof(size_t), 1, f_out);
                    fwrite(&m, sizeof(size_t), 1, f_out);
                    fseek(f_out, 0, SEEK_END);
                    count_m = m-1;
                    count_n = n;

                    state = 20;
                    s++;
                    col = 1;
                    line++;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected \',\'\n", line, col, *s);
                    state = 0;
                }
                break;

                case 18: /* begin another tau or finish taus vector */
                if (is_space(*s)){
                    s++;
                    col++;
                }else if (*s == ','){
                    state = 19;
                    s++;
                    col++;
                }else if (begins_num(*s)){
                    LEXBUF_PUSH();
                    state = 16;
                }else if (*s == '\n'){
                    fseek(f_out, size_pos, SEEK_SET);
                    fwrite(&n, sizeof(size_t), 1, f_out);
                    fwrite(&m, sizeof(size_t), 1, f_out);
                    fseek(f_out, 0, SEEK_END);
                    count_m = m-1;
                    count_n = n;

                    state = 20;
                    s++;
                    col = 1;
                    line++;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected \',\' or number.\n", line, col, *s);
                    state = 0;
                }

                break;

                case 19: /* skip spaces and commas 19 */
                if (is_space(*s) || *s == ','){
                    s++;
                    col++;
                }else if (*s == '\n'){
                    fseek(f_out, size_pos, SEEK_SET);
                    fwrite(&n, sizeof(size_t), 1, f_out);
                    fwrite(&m, sizeof(size_t), 1, f_out);
                    fseek(f_out, 0, SEEK_END);
                    count_m = m-1;
                    count_n = n;

                    s++;
                    line++;
                    col = 1;
                    state = 20;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected \',\' or Line Feed.\n", line, col, *s);
                    state = 0;
                }

                break;

                case 20: /* begin comment, matrix cells, or sigma vector*/
                if (is_space(*s)){
                    s++;
                    col++;
                }else if (*s == '#'){
                    s++;
                    col ++;
                    state = 21;
                }else if (begins_num(*s) && count_n > 0){
                    LEXBUF_PUSH();
                    state = 22;
                }else if (begins_num(*s) && count_n == 0){
                    LEXBUF_PUSH();
                    count_m = m;
                    state = 26;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected \'#\' or number.\n", line, col, *s);
                    state = 0;
                }
                break;

                case 21: /* skip comment 21 */
                if (*s == '\n'){
                    s++;
                    line++;
                    col = 1;
                    state = 20;
                }else{
                    s++;
                    col++;
                }

                break;

                case 22: /* load data in buffer */
                if (is_separator(*s)){
                    lex_buf[lb_load] = 0x00;
                    double data = strtod(l, &end);
                    if (end-lex_buf != lb_load){
                        state = 0;
                        err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len, "Error: line %d, column %d. Unknown number.\n", line, col);
                    }else{
                        if (len == 0){
                            size_pos = ftell(f_out);
                            fwrite(&placeholder, sizeof(size_t), 1, f_out);
                        }
                        len++;

                        lb_load = 0;
                        l = lex_buf;
                        state = 23;
                        fwrite(&data, sizeof(double), 1, f_out);


                    }
                }else{
                    LEXBUF_PUSH();
                }
                
                break;

                case 23: /* begin new cell, new entry in same cell, new row, or finish reading matrix */
                if (is_space(*s)){
                    s++;
                    col++;
                }else if (*s == ',' && count_m > 0){
                    fseek(f_out, size_pos, SEEK_SET);
                    fwrite(&len, sizeof(size_t), 1, f_out);
                    fseek(f_out, 0, SEEK_END);
                    len = 0;

                    s++;
                    col++;
                    state = 31;
                }else if (*s == ',' && count_m == 0){
                    s++;
                    col++;
                    state = 24;
                }else if (*s == '\n' && count_m == 0){
                    fseek(f_out, size_pos, SEEK_SET);
                    fwrite(&len, sizeof(size_t), 1, f_out);
                    fseek(f_out, 0, SEEK_END);
                    len = 0;

                    s++;
                    line ++;
                    col = 1;
                    state = 20;
                    count_m = m-1;
                    count_n--;
                }else if (*s == '|'){
                    s++;
                    col++;
                    state = 25;
                }else if (*s == '\n' && count_m > 0){
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected number, row  %d incomplete.\n", line, col, *s, n-count_n+1);
                    state = 0;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected \',\', \'|\' or Line Feed.\n", line, col, *s);
                    state = 0;
                }
                 
                break;

                case 24: /* skip spaces and commas 24 */
                if (is_space(*s) || *s == ','){
                    s++;
                    col++;
                }else if (*s == '\n'){
                    fseek(f_out, size_pos, SEEK_SET);
                    fwrite(&len, sizeof(size_t), 1, f_out);
                    fseek(f_out, 0, SEEK_END);
                    len = 0;

                    s++;
                    line ++;
                    col = 1;
                    state = 20;
                    count_m = m-1;
                    count_n--;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected \',\' or Line Feed.\n", line, col, *s);
                    state = 0;
                }

                break;

                case 25: /* skip spaces and commas 25 */
                if (is_space(*s)){
                    s++;
                    col++;
                }else if (begins_num(*s)){
                    LEXBUF_PUSH();
                    state = 22;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected number.\n", line, col, *s);
                    state = 0;
                }


                break;

                case 26: /* load data in same cell into buffer*/
                if (is_separator(*s)){
                    lex_buf[lb_load] = 0x00;
                    uint32_t sigma = (uint32_t) strtoul(l, &end, 16);
                    if (end-lex_buf != lb_load){
                        state = 0;
                        err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len, "Error: line %d, column %d. Unknown number.\n", line, col);
                    }else{
                        lb_load = 0;
                        l = lex_buf;
                        state = 27;
                        fwrite(&sigma, sizeof(uint32_t), 1, f_out);
                        count_m--;
                    }
                }else{
                    LEXBUF_PUSH();
                }
                break;

                case 27: /* skip spaces and commas 27 */
                if (is_space(*s)){
                    s++;
                    col++;
                }else if (*s == ','){
                    state = 28;
                    s++;
                    col++;
                }else if (*s == '\n' && count_m == 0){
                    state = 30;
                    s++;
                    col = 1;
                    line++;
                }else if (*s == '\n' && count_m > 0){
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'\\n\'; expected hex number, alphabet incomplete.\n", line, col);
                    state = 0;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected \',\'\n", line, col, *s);
                    state = 0;
                }
                break;

                case 28: /* begin reading sigma, or finish reading file with success*/
                if (is_space(*s)){
                    s++;
                    col++;
                }else if (*s == ',' && count_m == 0){
                    state = 29;
                    s++;
                    col++;
                }else if (begins_num(*s) && count_m > 0){
                    LEXBUF_PUSH();
                    state = 26;
                }else if (*s == '\n' && count_m == 0){
                    state = 30;
                    s++;
                    col = 1;
                    line++;
                }else if (*s == '\n' && count_m > 0){
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'\\n\'; expected hex number, alphabet incomplete.\n", line, col);
                    state = 0;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected \',\' or number.\n", line, col, *s);
                    state = 0;
                }

                break;

                case 29: /* skip spaces and commas 29 */
                if (is_space(*s) || *s == ','){
                    s++;
                    col++;
                }else if (*s == '\n' && count_m == 0){
                    s++;
                    line++;
                    col = 1;
                    state = 30;
                }else if (*s == '\n' && count_m > 0){
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'\\n\'; expected hex number, alphabet incomplete.\n", line, col);
                    state = 0;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected \',\' or Line Feed.\n", line, col, *s);
                    state = 0;
                }

                break;

                case 30: /* please let me out */
                // do nothing, success state
                break;

                case 31: /* begin reading data in a new row */
                if (is_space(*s)){
                    s++;
                    col++;
                }else if (begins_num(*s)){
                    LEXBUF_PUSH();
                    count_m--;
                    state = 22;
                }else{
                    err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Error at line %d, column %d : Read \'%c\'; expected number, row  %d incomplete.\n", line, col, *s, n-count_n+1);
                    state = 0;
                }
                break;

                default:
                state = 0;
                err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len,"Unknown error.\n");
            }
        }
    }

    /* Check if the file was processed correctly (success, known error, success) */
    if (state !=30 && state != 0 && (state != 28 && count_m != 0)){
        err_len += snprintf(err_buf+err_len, ERRBUFSIZE-err_len, "Error: reached EOF without finishing, missing information. Maybe skipped a row?. %d\n", state);
        state = 0;
    }

    cleanup:
    if (f_out) {fflush(f_out); fclose(f_out); f_out = NULL;}
    if (f_in) {fflush(f_in); fclose(f_in); f_in = NULL;}

    if (state == 0){
        remove(tmp_name);

        snprintf(out_name, sizeof(out_name), "%s.log", filename);
        FILE *f_log = fopen(out_name,"wb+");
        if (f_log){
            fputs(err_buf, f_log);
            fclose(f_log);
        }
        return RACHAS_ERR_INFO(RACHAS_ERR_FPROCESS, __func__, "details: fprocess.log");
    }
    
    #ifdef _WIN32
        if (!MoveFileExA(tmp_name, out_name,
                 MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        return RACHAS_ERR_INFO(RACHAS_ERR_FPROCESS, __func__, "MoveFileEx failed");
        }
    #else   
        if (rename(tmp_name, out_name) != 0) {
            remove(tmp_name);
            return RACHAS_ERR_INFO(RACHAS_ERR_FPROCESS, __func__, "rename temp file");
        }
    #endif

    return RACHAS_OK_INFO();
}

/* OS-Portable memory-mapped file structure */
typedef struct {
    uint8_t *data;
    size_t   size;

#ifdef _WIN32
    void *hFile;
    void *hMapping;
#else
    int fd;
#endif
} file_map;

/* Portable memory-mapped open file read-only */
int map_file_readonly(const char *path, file_map *fm, RachasErrorInfo *err){
#ifdef _WIN32
    HANDLE hFile = CreateFileA(
        path,
        GENERIC_READ,
        FILE_SHARE_READ,
        NULL,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        NULL
    );

    if (hFile == INVALID_HANDLE_VALUE) {
        *err = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "CreateFile failed");
        return -1;
    }

    LARGE_INTEGER size;
    if (!GetFileSizeEx(hFile, &size)) {
        CloseHandle(hFile);
        *err = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "GetFileSizeEx failed");
        return -1;
    }

    HANDLE hMap = CreateFileMappingA(
        hFile,
        NULL,
        PAGE_READONLY,
        0, 0,
        NULL
    );

    if (!hMap) {
        CloseHandle(hFile);
        *err = RACHAS_ERR_INFO(RACHAS_ERR_MMAP, __func__, "CreateFileMapping failed");
        return -1;
    }

    uint8_t *p = MapViewOfFile(
        hMap,
        FILE_MAP_READ,
        0, 0, 0
    );

    if (!p) {
        CloseHandle(hMap);
        CloseHandle(hFile);
        *err = RACHAS_ERR_INFO(RACHAS_ERR_MMAP, __func__, "MapViewOfFile failed");
        return -1;
    }

    fm->data = p;
    fm->size = (size_t)size.QuadPart;
    fm->hFile = hFile;
    fm->hMapping = hMap;

#else
    /* POSIX */
    int fd = open(path, O_RDONLY);
    if (fd < 0) {
        *err = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "open failed");
        return -1;
    }

    struct stat st;
    if (fstat(fd, &st) < 0) {
        close(fd);
        *err = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "fstat failed");
        return -1;
    }

    uint8_t *p = mmap(NULL, st.st_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (p == MAP_FAILED) {
        close(fd);
        *err = RACHAS_ERR_INFO(RACHAS_ERR_MMAP, __func__, "mmap failed");
        return -1;
    }

    fm->data = p;
    fm->size = (size_t)st.st_size;
    fm->fd   = fd;
#endif

    return 0;
}

/* Portable memory-mapped unmap file */
void unmap_file(file_map *fm){
#ifdef _WIN32
    if (fm->data) UnmapViewOfFile(fm->data);
    if (fm->hMapping) CloseHandle(fm->hMapping);
    if (fm->hFile) CloseHandle(fm->hFile);
#else
    /* POSIX */
    if (fm->data && fm->size)
        munmap(fm->data, fm->size);
    if (fm->fd >= 0)
        close(fm->fd);
#endif
}

/* Read a two-way model from a binary file
   .bin file MUST be created with fprocess_2w_model() and follow the binary format, or else...
   Returns a pointer to a new TwoWayModel or NULL on error 
   Memory map the .bin file and pass the pointer to the respective loading functions ensuring filesize is correct and all information is read
   If the data on the .bin is corrupted the function will still interpret it as a valid model. */
TwoWayModel *fread_2w_model(RachasErrorInfo *err_info, const char *filename){
    if (!err_info) return NULL;
    uint8_t *map = NULL; 
    TwoWayModel *model = NULL;
    int fd = 0;

    char in_name[PATHBUFSIZE];
    snprintf(in_name, sizeof(in_name), "%s.bin", filename);
    file_map fm;
    if (map_file_readonly(in_name, &fm, err_info) < 0) {
        return NULL;
    }

    size_t filesize = fm.size;
    map = fm.data;
    uint8_t *p = map;
    void *end = map;
    uint8_t *file_end = map + filesize;

    size_t n, m, len;  

    if (p + sizeof(size_t) > file_end){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "file truncated at number of blocks"); goto cleanup;}
    memcpy(&n, p, sizeof(size_t));
    p += sizeof(size_t);
    
    if (p + sizeof(size_t) > file_end){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "file truncated at m number of treatments"); goto cleanup;}
    memcpy(&m, p, sizeof(size_t));
    p += sizeof(size_t);

    model = new_two_way_model(n, m);
    if (!model) {*err_info = RACHAS_ERR_INFO(RACHAS_ERR_ALLOC, __func__, "new_two_way_model()"); goto cleanup;}

    if (p + sizeof(double) > file_end){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "file truncated at alpha"); goto cleanup;}
    memcpy(&(model->effect), (double *) p, sizeof(double));
    p += sizeof(double);

    if (p + sizeof(double) * n > file_end){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "file truncated at block effects"); goto cleanup;}
    load_2w_model_block_effects(err_info, model, (double*) p, (double**) &end);
    if (err_info->code){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_INTERNAL, __func__, "load_2w_model_block_effects()"); goto cleanup;}
    if ((uint8_t*) end != p + sizeof(double) *n){
        *err_info = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "load_2w_model_block_effects() could not parse full vector"); goto cleanup;}
    p += sizeof(double) * n;

    if (p + sizeof(double) * m > file_end){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "file truncated at treatment effects"); goto cleanup;}
    load_2w_model_treatment_effects(err_info, model, (double*) p, (double**) &end);
    if (err_info->code){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_INTERNAL, __func__, "load_2w_model_treatment_effects()"); goto cleanup;}
    if ((uint8_t*) end != p + sizeof(double) *m){
        *err_info = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "load_2w_model_treatment_effects() could not parse full vector"); goto cleanup;}
    p += sizeof(double) * m;

    for (unsigned int entry_number = 0; entry_number < (model->blocks * model->treatments); entry_number++){
        size_t i =  entry_number / model->treatments;
        size_t j =  entry_number % model->treatments;

        if (p + sizeof(size_t)  > file_end){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "file truncated at cells"); goto cleanup;}
        memcpy(&len, p, sizeof(size_t));
        p += sizeof(size_t);

        if (p + sizeof(double) * len  > file_end){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "file truncated at cells"); goto cleanup;}
        set_2w_model_vector(err_info, model, len, i, j, (double *) p, (double**) &end);
        if (err_info->code){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_INTERNAL, __func__, "set_2w_model_vector()"); goto cleanup;}
        if ((uint8_t*) end != p + sizeof(double) *len){
            *err_info = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "set_2w_model_vector() could not parse full vector"); goto cleanup;}

        p = (unsigned char*) end;
    }

    model->sigma_index_tree->epsilon /= 2;

    while (model->sigma_index_tree->epsilon > EPSILON_MAX_REF){
        model->sigma_index_tree->epsilon /= 2;
    }

    if (p + sizeof(uint32_t) * m > file_end){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "file truncated at sigma"); goto cleanup;}
    load_2w_model_sigma(err_info, model, (uint32_t*) p, (uint32_t**) &end);
    if (err_info->code){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_INTERNAL, __func__, "load_2w_model_sigma()"); goto cleanup;}
    if ((uint8_t*) end != p + sizeof(uint32_t) *m){
        *err_info = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "set_2w_model_sigma() could not parse full vector"); goto cleanup;}
    p += sizeof(uint32_t) * m;

    cleanup:
    if (map) unmap_file(&fm);

    if (err_info->code){
        if (model) {free_2w_model(model);}
        return NULL;
    }

    return model;
}

/* Encode a 32 bit word into UTF-8 bytes*/
int utf8_encode(uint32_t cp, unsigned char out[4]) {
    if (cp < 0x80) {
        out[0] = cp;
        return 1;
    } else if (cp < 0x800) {
        out[0] = 0xC0 | (cp >> 6);
        out[1] = 0x80 | (cp & 0x3F);
        return 2;
    } else if (cp < 0x10000) {
        out[0] = 0xE0 | (cp >> 12);
        out[1] = 0x80 | ((cp >> 6) & 0x3F);
        out[2] = 0x80 | (cp & 0x3F);
        return 3;
    } else {
        out[0] = 0xF0 | (cp >> 18);
        out[1] = 0x80 | ((cp >> 12) & 0x3F);
        out[2] = 0x80 | ((cp >> 6) & 0x3F);
        out[3] = 0x80 | (cp & 0x3F);
        return 4;
    }
}

/* Unload a StreakModel to a CSV file 
   Honestly just an organized series of fprintf calls */
void unload_stk_model(RachasErrorInfo *err_info, StreakModel *stk_model, const char* filename){
    char f_name[PATHBUFSIZE];
    snprintf(f_name, sizeof(f_name), "%s.csv", filename);

    FILE *f_out = fopen(f_name, "wb+");
    if (!f_out){*err_info = RACHAS_ERR_INFO(RACHAS_ERR_FILE, __func__, "open output file"); fclose(f_out); return;}

    unsigned char utf8[sizeof(uint32_t)];
    int len = 0;

    fprintf(f_out, "#TOTAL ENTRIES\n");
    fprintf(f_out, "%d", stk_model->total_entries); 

    fprintf(f_out, "\n#BLOCK STREAKS\n");
    for (unsigned int row = 0; row < stk_model->blocks; row++)
        fprintf(f_out, "%d,",stk_model->block_streaks[row]);
    
    fprintf(f_out, "\n#TREATMENT STREAKS\n");
    for (unsigned int col = 0; col < stk_model->treatments; col++)
        fprintf(f_out, "%d,",stk_model->treatment_streaks[col]);

    fprintf(f_out, "\n#STREAK MATRIX\n");
    for (unsigned int row = 0; row < stk_model->blocks; row++){
        for (unsigned int col = 0; col < stk_model->treatments; col++){
            LongVector *cell = stk_model->cells[row * stk_model->treatments + col];
            for(unsigned int r = 0; r < cell->len; r++){
                fprintf(f_out, "%d", cell->data[r]);
                if (r < cell->len - 1) fprintf(f_out, "|");
            }
        fprintf(f_out, ",");
        }
        fprintf(f_out, "\n");
    }

    fprintf(f_out, "#SIGMA\n");
    for (unsigned int col = 0; col < stk_model->treatments; col++)
        fprintf(f_out, "0x%X,",stk_model->sigma[col]);

    fprintf(f_out, "\n#STRINGS\n");
    for (unsigned int row = 0; row < stk_model->blocks; row++){
        SymbolSet *multicot_string = stk_model->multicot_strings[row];
        for (unsigned int col = 0; col < multicot_string->len; col++){
            len = utf8_encode(multicot_string->data[col]->key, utf8);
            fwrite(utf8, 1, len, f_out);
            fprintf(f_out,",");
        }
        fprintf(f_out, "\n");
    }
    fprintf(f_out, "\n");
    fclose(f_out);

}