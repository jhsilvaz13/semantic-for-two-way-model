# Rachas — Referencia (rachas_doc.md)

> Referencia concisa y orientada al uso para la API pública definida en `rachas.h`.

---

## Propósito

Biblioteca para representar **modelos numéricos de dos vías** y convertirlos en **representaciones de rachas / policotomizadas** (multicotomización), con utilidades de operaciones punto y manejo seguro de memoria.

Se recomienda leer "Teoría de rachas.pdf" para una descripción comprensiva de la teoría matemática tras la librería.

---

## Inicio rápido / convenciones

- **Reporte de errores:** todas las funciones de la API que pueden fallar reciben `RachasErrorInfo *err_info` (el llamador debe inicializarlo con `RACHAS_OK_INFO()`). Las funciones configuran `err_info` en caso de error. (La variante `fprocess_*` retorna la información de error por valor).
- **Propiedad de memoria:** el llamador es dueño de la memoria, a menos que una función retorne explícitamente objetos recién asignados. Libere los modelos/conjuntos retornados con las funciones `free_*` correspondientes.
- **Seguridad en hilos:** la biblioteca provee utilidades con hilos, pero la mayoría de las funciones públicas suponen sincronización manejada por el llamador y modelos compatibles al usar APIs con hilos.
- **Indexación:** filas = bloques (`n`), columnas = tratamientos (`m`). Las celdas se almacenan en orden row-major. El macro `CELL(mod,i,j)` obtiene el apuntador a la celda.

---

## Códigos de error y manejo de errores (`RachasErrorInfo`)

Esta sección describe **qué errores puede producir la librería**, **cómo se propagan internamente** y **cómo deben manejarse desde la API pública**.  
El objetivo es que los errores sean **explícitos, rastreables y consistentes**, sin depender de `errno` ni de mensajes implícitos.

---

### Estructura `RachasErrorInfo`

La librería utiliza una estructura explícita para transportar información de error:

- **`code`**: código de error (`rachas_error_t`)
- **`func`**: nombre de la función donde ocurrió el error (`__func__`)
- **`msg`**: mensaje descriptivo corto (contexto)

Convenciones:
- Un error está presente **si y solo si** `err_info.code != RACHAS_OK`
- Las funciones **no limpian errores previos**: el llamador debe inicializar
- Ante error, la función **no continúa ejecución** y retorna inmediatamente

Inicialización estándar:
```c
RachasErrorInfo err_info = RACHAS_OK_INFO();
```

Creación de error:
```c
*err_info = RACHAS_ERR_INFO(RACHAS_ERR_INVALID_ARG, __func__, "thread_count must be at least 1");
```

Impresión:
```c
RACHAS_PERROR(&err_info);
```

---

### Códigos de error disponibles

| Código                     | Significado                                 | Cuándo ocurre                               |
| -------------------------- | ------------------------------------------- | ------------------------------------------- |
| `RACHAS_OK`                | Sin error                                   | Operación exitosa                           |
| `RACHAS_ERR_INVALID_ARG`   | Argumento inválido                          | Valores fuera de rango, flags incorrectos   |
| `RACHAS_ERR_NULL_MODEL`    | Modelo nulo                                 | `TwoWayModel *` o `StreakModel *` es `NULL` |
| `RACHAS_ERR_NULL_VECTOR`   | Vector interno nulo                         | Campos obligatorios no inicializados        |
| `RACHAS_ERR_NULL_TREE`     | Árbol interno nulo                          | Índice `sigma_index_tree` no presente       |
| `RACHAS_ERR_ALLOC`         | Fallo de memoria                            | `malloc`, `calloc`, `realloc` fallan        |
| `RACHAS_ERR_OUT_OF_BOUNDS` | Índice fuera de rango                       | Acceso inválido a bloques/tratamientos      |
| `RACHAS_ERR_FILE`          | Error de archivo                            | Fallos de apertura/lectura/escritura        |
| `RACHAS_ERR_MMAP`          | Error de mapeo                              | Fallos al usar `mmap` / `CreateFileMapping` |
| `RACHAS_ERR_FPROCESS`      | Error de procesamiento de lenguaje          | Fallo lógico durante serialización          |
| `RACHAS_ERR_INTERNAL`      | Error en una función llamada dentro de otra | Estado imposible / bug defensivo            |

> Nota: **violar precondiciones documentadas** puede resultar en estos errores o en comportamiento indefinido si así se especifica en el contrato.

---

## Uso interno (dentro de funciones de la librería)

Patrón estándar:
1. Verificar `err_info`
2. Validar argumentos
3. Salir inmediatamente si `err_info->code != 0`
4. Continuar solo si el código es válido

Ejemplo:

```c
StreakModel *t_multicotomize_2w_model(
    RachasErrorInfo *err_info,
    TwoWayModel *two_w_model,
    uint32_t (*f)(const double, TwoWayModel*),
    int thread_count
){
    if (!err_info) return NULL;

    if (thread_count < 1)
        *err_info = RACHAS_ERR_INFO(
            RACHAS_ERR_INVALID_ARG,
            __func__,
            "thread_count must be at least 1"
        );

    if (!two_w_model)
        *err_info = RACHAS_ERR_INFO(
            RACHAS_ERR_NULL_MODEL,
            __func__,
            "model"
        );

    if (err_info->code) return NULL;

    if (!two_w_model->block_entries)
        *err_info = RACHAS_ERR_INFO(
            RACHAS_ERR_NULL_VECTOR,
            __func__,
            "model.block_entries"
        );

    if (!two_w_model->treatment_entries)
        *err_info = RACHAS_ERR_INFO(
            RACHAS_ERR_NULL_VECTOR,
            __func__,
            "model.treatment_entries"
        );

    if (!two_w_model->block_effects)
        *err_info = RACHAS_ERR_INFO(
            RACHAS_ERR_NULL_VECTOR,
            __func__,
            "model.block_effects"
        );

    if (!two_w_model->treatment_effects)
        *err_info = RACHAS_ERR_INFO(
            RACHAS_ERR_NULL_VECTOR,
            __func__,
            "model.treatment_effects"
        );

    if (!two_w_model->sigma)
        *err_info = RACHAS_ERR_INFO(
            RACHAS_ERR_NULL_VECTOR,
            __func__,
            "model.sigma"
        );

    if (!two_w_model->cells)
        *err_info = RACHAS_ERR_INFO(
            RACHAS_ERR_NULL_VECTOR,
            __func__,
            "model.cells"
        );

    if (!two_w_model->sigma_index_tree)
        *err_info = RACHAS_ERR_INFO(
            RACHAS_ERR_NULL_TREE,
            __func__,
            "model.sigma_index_tree"
        );

    if (err_info->code) return NULL;

    /* ... resto de la implementación ... */
}
```

---

## Uso externo (API pública)

Desde el punto de vista del usuario de la librería, el manejo de errores es lineal y explícito.

Ejemplo típico:

```c
RachasErrorInfo err_info = RACHAS_OK_INFO();

/* Procesar archivo de entrada */
err_info = fprocess_2w_model(in_fname);
if (err_info.code) {
    RACHAS_PERROR(&err_info);
    perror("rename?");
    goto cleanup;
}

/* Leer modelo */
TwoWayModel *model = fread_2w_model(&err_info, in_fname);
if (err_info.code) {
    RACHAS_PERROR(&err_info);
    goto cleanup;
}

/* Multicotomizar con 4 hilos */
StreakModel *stk_model =
    t_multicotomize_2w_model(&err_info, model, rachas_std_f, 4);

if (err_info.code) {
    RACHAS_PERROR(&err_info);
    goto cleanup;
}

/* Uso normal del modelo */

cleanup:
    free_streak_model(stk_model);
    free_2w_model(model);
```

---

## Principios de diseño del sistema de errores

- **Explícito > implícito**
- **Un solo canal de error**
- **Sin excepciones**
- **Sin estado global**
- **Depurable** (función + mensaje)

Este diseño permite:
- Depuración precisa
- Tests deterministas
- Uso seguro en código concurrente
- APIs claras y profesionales en C

---
## Árbol Rojo-Negro con comparación por epsilon

Esta librería implementa un **árbol rojo-negro (Red-Black Tree)** especializado para manejar claves de tipo `double` con **comparación tolerante mediante epsilon**.  
El objetivo principal es permitir búsquedas consistentes aun cuando las claves provienen de **expresiones matemáticas en C**, donde errores de precisión hacen que comparaciones exactas (`==`) no sean fiables (por ejemplo, `0.1 == 0.1 * 0.2 * 5.0` evalúa a falso).

Por esta razón:
- No es viable usar tablas hash con claves `double`.
- Se utiliza un árbol balanceado con comparación aproximada.
- La estructura acepta consultas con valores calculados, no solo literales exactos.

El árbol se usa principalmente para:
- **Inserción (`rb_insert`)**: cada vez que se lee un valor numérico del `TwoWayModel`.
- **Búsqueda (`rb_search`)**: durante la policotomización, para mapear valores numéricos a índices `sigma`.

### Epsilon
- `epsilon` representa la **mínima diferencia observada entre dos claves distintas** insertadas en el árbol.
- Se mantiene dinámicamente durante las inserciones.
- Posteriormente se divide (externamente) para definir un margen seguro de igualdad que a lo sumo será `EPSILON_MAX_REF`.
- Dos claves se consideran iguales si `|a - b| < epsilon`.

---

## Estructuras principales

- `RBNode`  
  Nodo del árbol. Almacena:
  - `key`: valor numérico (`double`) proveniente del modelo.
  - `sigma_index`: índice asociado en el vector sigma del `TwoWayModel`.
  - `color`, `left`, `right`, `parent`: campos estándar del árbol rojo-negro.

- `RBTree`  
  Árbol rojo-negro con:
  - `root`: raíz del árbol.
  - `nil`: nodo centinela compartido.
  - `epsilon`: tolerancia mínima para comparación de claves.

---

## Funciones públicas y utilitarias

### Creación y destrucción
- `new_rb_tree()`  
  Crea e inicializa un árbol rojo-negro vacío con nodo centinela y `epsilon = +INF`.

- `new_rb_node(RBTree *T, double key, size_t sigma_index)`  
  Crea un nodo rojo asociado a una clave y su índice sigma.

- `free_rb_tree(RBTree *T)`  
  Libera completamente el árbol y todos sus nodos.

- `free_rb_branch(RBNode *node, RBNode *T_nil)`  
  Liberación recursiva de una rama del árbol.

### Operaciones básicas del árbol
- `rb_insert(RBTree *T, double key, size_t sigma_index)`  
  Inserta una nueva clave en el árbol y:
  - Actualiza `epsilon` como la mínima diferencia observada entre claves.
  - Mantiene las propiedades del árbol rojo-negro.
  - Se utiliza al leer números del `TwoWayModel`.

- `rb_delete(RBTree *T, double key)`  
  Elimina un nodo asociado a una clave exacta.

- `rb_search(RBTree *T, double key)`  
  Busca una clave usando comparación por `epsilon`.  
  Se utiliza durante la multicotomización para resolver símbolos sigma a partir de valores calculados.

### Comparación por tolerancia
- `epsilon_equal(double epsilon, double key, double x_key)`  
  Determina si dos claves son consideradas iguales bajo la tolerancia del árbol.

### Rotaciones y balanceo (internas)
- `left_rotate(RBTree *T, RBNode *x)`
- `right_rotate(RBTree *T, RBNode *y)`
- `rb_insert_fixup(RBTree *T, RBNode *z)`
- `rb_delete_fixup(RBTree *T, RBNode *x)`

Estas funciones mantienen las invariantes del árbol rojo-negro tras inserciones y eliminaciones.

### Utilidades
- `rb_tree_minimum(RBTree *T, RBNode *x)`  
  Retorna el nodo con la clave mínima desde un subárbol.

- `rb_tree_maximum(RBTree *T, RBNode *x)`  
  Retorna el nodo con la clave máxima desde un subárbol.

- `rb_inorder(RBTree *T, RBNode *x)`  
  Recorrido inorder, usado principalmente para depuración.

---

## Justificación del diseño

El uso de un árbol rojo-negro con comparación por epsilon permite:
- Consultar claves definidas por expresiones matemáticas.
- Mantener orden total y búsquedas logarítmicas.
- Evitar fallos inherentes a comparaciones exactas de `double`.
- Asociar valores continuos a índices discretos (`sigma_index`) de forma robusta.

Este enfoque es esencial para garantizar la consistencia numérica de la librería.

---

## Tipos de datos principales

### `TwoWayModel`
Modelo en memoria de dos vías con valores numéricos, contadores por bloque y tratamiento, alfabeto `sigma` y un árbol rojo-negro para búsquedas rápidas de índices sigma.

### `StreakModel`
Resultado de la multicotomización: almacena cadenas policotomizadas y conteos de rachas por celda, bloque y tratamiento.

### `NumberDat`, `NumberSet`, `SymbolDat`, `SymbolSet`
Estructuras auxiliares usadas por operaciones punto y multicotomización.

---

## Utilidades de manejo de memoria

- `TwoWayModel *new_two_way_model(size_t n, size_t m);`  
  Asigna e inicializa un modelo de dos vías. Retorna `NULL` si falla la asignación.

- `void free_2w_model(TwoWayModel *model);`  
  Libera el modelo y todas sus asignaciones internas. Seguro con `NULL`.

- `StreakModel *new_streak_model(size_t n, size_t m);`  
  Asigna un modelo de rachas. Retorna `NULL` en error.

- `void free_streak_model(StreakModel *stk_model);`  
  Libera el modelo de rachas. Seguro con `NULL`.

- `void free_number_set(NumberSet *number_set);`  
- `void free_symbol_set(SymbolSet *symbol_set);`  
  Liberan los conjuntos retornados por operaciones punto o multicotomización.

---

## Cargadores y *setters* de `TwoWayModel`

- `load_2w_model_block_effects`
Carga los efectos por bloque desde un arreglo contiguo de `double`.

- `load_2w_model_treatment_effects`
Carga los efectos por tratamiento desde un arreglo contiguo de `double`.

- `load_2w_model_sigma`
Carga el alfabeto `sigma` desde un arreglo de `uint32_t`.

- `set_2w_model_vector`
Define el vector asociado a una celda `(i,j)`, actualizando contadores internos y el árbol RB.

---

## Operaciones punto sobre `TwoWayModel` (consultas de solo lectura)

Las **operaciones punto** (dot-operations) permiten consultar y extraer información agregada de un `TwoWayModel` **sin modificar su estado interno**.  
Todas estas operaciones requieren que el modelo de dos vías haya sido **cargado exitosamente en memoria** y se encuentre en un estado consistente.

El **costo computacional** de cada operación se describe **independientemente del costo de carga del modelo** desde disco  
(ver sección `fread_2w_model()` — *placeholder de enlace*).

---

### Operaciones que retornan valor

Estas funciones realizan consultas directas sobre contadores internos del modelo, por lo que su **complejidad temporal es O(1)**.

1. **`prod_total_entries`**  
   Retorna por valor (`size_t`) el número total de datos almacenados en la matriz del modelo.  
   En caso de error, retorna `0` y escribe la información correspondiente en `err_info`.

2. **`prod_block_entries`**  
   Retorna por valor (`size_t`) el número de datos asociados al bloque `i` del modelo.  
   En caso de error (índice fuera de rango, modelo inválido), retorna `0` y reporta el error vía `err_info`.

3. **`prod_treatment_entries`**  
   Retorna por valor (`size_t`) el número de datos asociados al tratamiento `j` del modelo.  
   En caso de error, retorna `0` y reporta el error vía `err_info`.

Estas funciones **no realizan asignaciones dinámicas** y no generan efectos colaterales.

### Operaciones que retornan conjuntos

Estas funciones construyen y retornan **copias explícitas de subconjuntos de datos** del modelo, empaquetadas en estructuras `NumberSet`.

Su **complejidad temporal es O(n)**, donde `n` corresponde a:
- el número total de entradas del modelo,
- el número de entradas de un bloque específico,
- o el número de entradas de un tratamiento específico,

según la operación invocada.

4. **`prod_total_num_set`**  
   Retorna un puntero a `NumberSet` que contiene una copia de **todos los datos** del modelo.  
   En caso de error, retorna `NULL` y escribe el diagnóstico en `err_info`.

5. **`prod_block_num_set`**  
   Retorna un puntero a `NumberSet` con una copia de los datos correspondientes al bloque `i`.  
   Retorna `NULL` en caso de error, reportando el motivo en `err_info`.

6. **`prod_treatment_num_set`**  
   Retorna un puntero a `NumberSet` con una copia de los datos correspondientes al tratamiento `j`.  
   Retorna `NULL` en caso de error, reportando el motivo en `err_info`.

 **Propiedad de memoria:**  
Todos los `NumberSet*` retornados por estas funciones **son propiedad del llamador** y **deben liberarse explícitamente** mediante `free_number_set()` una vez que dejan de ser necesarios.

### Ejemplo de uso

```c
/* Operación punto 4: conjunto total de datos */

NumberSet *total_num_set = prod_total_num_set(&err_info, model);

if (!total_num_set) {
    RACHAS_PERROR(&err_info);
    goto cleanup;
}

printf("X[.][.] = ");
print_num_set(total_num_set);

free_number_set(total_num_set);

```

---

# Multicotomización

- `set_streak_count`

- `multicotomize_2w_block`  
  Multicotomiza un bloque usando la función `f(x, model)` y actualiza el `StreakModel`.

- `multicotomize_2w_model`  
  Versión mono-hilo: construye un `StreakModel` completo.

- `t_multicotomize_2w_model`  
  Versión multi-hilo: divide el trabajo entre `thread_count` hilos.

---

## Operaciones punto sobre `StreakModel` (consultas de solo lectura)

Las **operaciones punto sobre `StreakModel`** permiten consultar métricas agregadas y valores individuales de rachas **sin modificar el estado interno del modelo**.

Todas las operaciones descritas en esta sección tienen **costo computacional O(1)**, **independiente del tamaño del modelo**, una vez que el `StreakModel` ha sido construido.  
El costo asociado a la **policotomización y construcción del modelo** no está incluido aquí  
(ver `t_multicotomize_2w_model()` — *placeholder de enlace*).

Estas funciones están diseñadas para ser:
- deterministas,
- libres de asignaciones dinámicas,
- seguras para consultas repetidas.

1. **`streak_at`**  
   Retorna por valor la racha almacenada en la posición `(i, j, k)` de la matriz de rachas.  
   - `i`: bloque  
   - `j`: tratamiento  
   - `k`: índice dentro de la celda  

   En caso de error (índices fuera de rango, modelo inválido), retorna `0` y escribe el diagnóstico correspondiente en `err_info`.

2. **`streaks_in_cell`**  
   Retorna por valor la **suma total de las rachas** almacenadas en la celda `(i, j)`.

3. **`streak_avg_in_cell`**  
   Retorna por valor el **promedio de rachas** en la celda `(i, j)`.  
   En caso de error, retorna `0` y reporta el motivo en `err_info`.

4. **`streaks_in_block`**  
   Retorna por valor la **suma de todas las rachas** asociadas al bloque `i`.

5. **`streak_avg_in_block`**  
   Retorna por valor el **promedio de rachas** del bloque `i`.

5. **`streaks_in_treatment`**  
   Retorna por valor la **suma de todas las rachas** asociadas al tratamiento `j`.

6. **`streak_avg_in_treatment`**  
   Retorna por valor el **promedio de rachas** del tratamiento `j`.

8. **`streaks_total`**  
   Retorna por valor la **suma total de todas las rachas** contenidas en el `StreakModel`.

9. **`streak_avg_total`**  
   Retorna por valor el **promedio global de rachas** en el modelo completo.

---

### Manejo de errores y garantías

- Todas las funciones:
  - retornan `0` ante error,
  - reportan información detallada mediante `err_info`,
  - **no modifican** el modelo ni asignan memoria.

- Los errores típicos incluyen:
  - índices fuera de rango,
  - modelos nulos,
  - celdas no inicializadas.


---

## Búsqueda sigma

- `uint32_t rachas_std_f(const double x, TwoWayModel *two_w_model);`  
  Función estándar de multicotomización basada en el árbol RB.

---

## Entrada / salida de archivos

- `TwoWayModel *fread_2w_model(RachasErrorInfo *err_info, const char *filename);`  
  Lee un archivo binario `.bin` y reconstruye un `TwoWayModel`.

- No revisa que la información sea correcta, únicamente que el archivo .bin tenga la información suficiente de acuerdo a las dimensiones interpretadas.

- `fprocess_2w_model(...)`  
  Función de serialización binaria compleja..

### `fprocess_2w_model()` — Máquina de estados finitos

La función `fprocess_2w_model()` implementa una máquina de estados finitos que se encarga de convertir un archivo .csv con la información de un modelo de dos vías a un archivo .bin tal que este puede ser interpretado por `fread_2w_model()`.

La función escribe el archivo .bin en disco y retorna la estructura`RACHAS_OK_INFO()` por valor. En caso de error se crea un archivo .log describiendo el problema encontrado y retorna `RACHAS_ERR_INFO()` respectivamente.

El argumento `filename` debe ser el nombre o *PATH* al archivo sin extensión .csv.
Se recomienda utilizar una herramienta de hoja de calculo para generar el archivo .csv configurando el separador de celdas como `','`.

> **Notas:**
> - `LEXBUF_PUSH()` es usada en la función para apilar el carácter en `lex_buf`, incrementar `lb_load`, avanzar la cabeza de lectura `s` e incrementar `col` (contador de columna). El código gestiona la administración de un *buffer* de bajo nivel.
> - `is_space()`, `begins_num()` and `is_separator()` son predicados básicos auxiliares para distinguir caracteres.
> - `placeholder` es un valor cero `size_t` que luego será reemplazado con los valores de las dimensiones del modelo `n` y `m`.
> - `size_pos` mantiene el corrimiento en el archivo binario para escribir la longitud de cada celda respectiva luego de interpretar su contenido,  y también para sobre escribir `n` y `m`.
> - Las dimensiones del modelo `n` y `m` se infieren de la longitud de los vectores efectos de los bloques y efectos de los tratamientos. Se supone que la matriz y el vector alfabeto deben conformarse a ello.
> - `count_n`, `count_m` llevan cuenta de las filas y columnas restantes al momento de interpretar la matriz y el vector alfabeto sigma.
> - El estado `0`  es el estado error (terminal), implícito en cada transición no definida en la tabla de transiciones, el estado `30` es éxito (terminal).

#### Sobre el archivo .bin
El archivo .bin contiene palabras binarias de 4 bytes (`unsigned int`) para las medidas dimensionales `n`, `m`, y la longitud individual de cada celda `len`, y palabras binarias de 8 bytes (`double`) para los datos en el siguiente orden:
`n` `m` `alpha` `block_effects [n times]` `treatment_effects [m times]` `matrix data:` `(row 1: len cell_data [len times] len cell_data [len times] ... [m times])` 
`(row 2: len cell_data [len times] len cell_data [len times] ... [m times])` 
`...`
`(row n: len cell_data [len times] len cell_data [len times] ... [m times])`
`sigma [m times]`
### Lenguaje aceptado por `fprocess_2w_model()`
#### Especificación Formal de Expresiones del Modelo
> **Alfabeto (Φ):** ASCII  
> **m, n:** enteros con m > 0, n > 0  
> **Dialecto de regex:** POSIX / flex (sin lookahead ni lookbehind)
 
### 1. Definiciones primitivas

#### SPACE  
Conjunto de caracteres de espacio reconocidos:
`[ \t\r\f\v]`
#### BOM (Byte Order Mark UTF-8)
`\xEF\xBB\xBF`
#### NUM
Números aceptados por la función estándar de C `strtod()`.
Documentación oficial:  
[https://man7.org/linux/man-pages/man3/strtod.3.html](https://man7.org/linux/man-pages/man3/strtod.3.html)

> **Nota:** Esta expresión cubre notación decimal y científica.  
> No incluye `nan`, `inf` ni flotantes hexadecimales.

`[+-]?([0-9]+(\.[0-9]*)?|\.[0-9]+)([eE][+-]?[0-9]+)?`

Ejemplos válidos:
- `1`
- `-3.14`
- `.5`
- `2.`
- `6.022e23`
- `1E-9`

#### HEX
Números hexadecimales aceptados por `strtoul()` usando base 16.
Documentación oficial:  
[https://man7.org/linux/man-pages/man3/strtoul.3.html](https://man7.org/linux/man-pages/man3/strtoul.3.html)

`[+-]?(0[xX])?[0-9A-Fa-f]+`

Ejemplos válidos:
- `FF`
- `0x1A`
- `-0XdeadBEEF`
### 2. Construcciones de alto nivel

#### COMMENTS
Cero o más líneas de comentario.  
Cada comentario inicia con `#` y termina en salto de línea.

`( SPACE* # [Φ - \n]* \n)*`

#### ALPHA
Una línea que contiene un solo número.
`SPACE* NUM (SPACE* | ,)* \n`

#### BETAS
Lista de exactamente **n** números.

> **Expresión parametrizada:** no es expresable como regex puro sin generación.

`( SPACE* NUM SPACE* , ){n-1} SPACE* NUM (SPACE* | ,)* \n`

#### TAUS
Lista de exactamente **m** números.
`( SPACE* NUM SPACE* , ){m-1} SPACE* NUM (SPACE* | ,)* \n`

#### MATRIX
Matriz de tamaño **m × m**.
- Los valores de una celda se separan con `|`
- Las celdas se separan con `,`
- Las filas se separan con `\n` (`Line Feed`)
- Entre filas pueden aparecer comentarios

`((( SPACE* NUM SPACE* \| SPACE* )* SPACE* NUM SPACE* , ){m-1} (SPACE* NUM SPACE* \| SPACE* )* SPACE* NUM (SPACE | ,)* \n COMMENTS ){n}`

### SIGMA
Lista de **m** números hexadecimales.
`(   ( SPACE* HEX SPACE* , ){m-1}   SPACE* HEX (SPACE* | ,)* \n )?`

### 3. Definición completa del MODELO
`BOM? COMMENTS ALPHA COMMENTS BETAS COMMENTS TAUS COMMENTS MATRIX COMMENTS SIGMA`

### Tabla de transiciones de `fprocess_2w_model()`

| Estado | Descripción                                                           | Entradas / Condiciones                         | Acciones / Salidas                                                                                                                                                   | Siguiente estado(s)                    | Notas                                                                                              |
| -----: | --------------------------------------------------------------------- | ---------------------------------------------- | -------------------------------------------------------------------------------------------------------------------------------------------------------------------- | -------------------------------------- | -------------------------------------------------------------------------------------------------- |
|      0 | Error (terminal)                                                      | Cualquier entrada inesperada o fallo de parseo | Se agrega mensaje al log (`err_buf`); en cleanup se escribe `.log` y se elimina el archivo temporal                                                                  | (terminal)                             | Ruta de salida por fallo usada ante entrada inválida                                               |
|      1 | Estado inicial                                                        | `is_space(c)`                                  | omitir → `state=4`                                                                                                                                                   | 4                                      | espacios en blanco al inicio del archivo                                                           |
|      1 |                                                                       | `begins_num(c)`                                | `LEXBUF_PUSH()` y `state=6`                                                                                                                                          | 6                                      | inicio de lectura del efecto del modelo (alpha)                                                    |
|      1 |                                                                       | primer byte BOM (`0xEF`)                       | `state=2`                                                                                                                                                            | 2                                      | inicio del reconocimiento BOM                                                                      |
|      1 |                                                                       | `#`                                            | `state=5`                                                                                                                                                            | 5                                      | inicio de comentario                                                                               |
|      1 |                                                                       | otro                                           | `state=0`, agregar error                                                                                                                                             | 0                                      | se esperaba número/comentario/BOM                                                                  |
|      2 | BOM: segundo byte                                                     | espera `0xBB`                                  | si coincide `state=3`                                                                                                                                                | 3                                      | si no, error → estado 0                                                                            |
|      3 | BOM: tercer byte                                                      | espera `0xBF`                                  | si coincide `state=4`                                                                                                                                                | 4                                      | si no, error → estado 0                                                                            |
|      4 | Después de BOM / espacios iniciales                                   | `is_space(c)`                                  | permanecer en `4` (`s++`, `col++`)                                                                                                                                   | 4                                      | omitir espacios iniciales                                                                          |
|      4 |                                                                       | `#`                                            | `state=5` (`s++`,`col++`)                                                                                                                                            | 5                                      | entrar en comentario                                                                               |
|      4 |                                                                       | `begins_num(c)`                                | `LEXBUF_PUSH()`; `state=6`                                                                                                                                           | 6                                      | comenzar lectura de alpha                                                                          |
|      4 |                                                                       | otro                                           | error → `state=0`                                                                                                                                                    | 0                                      | carácter inesperado                                                                                |
|      5 | Omitir comentario (línea)                                             | hasta `\n`                                     | consumir caracteres                                                                                                                                                  | en `\n`: `state=4`, `col=1`, `line++`  | 4                                                                                                  |
|      6 | Cargar alpha (efecto del modelo) en el buffer léxico                  | `is_separator(c)`                              | terminar lexema, parsear `alpha = strtod(l,&end)`; validar; `fwrite(&alpha,sizeof(double),1,f_out)`; resetear `lb_load`                                              | éxito → `state=7`; fallo → `state=0`   | escribe el efecto del modelo en el archivo de salida                                               |
|      6 |                                                                       | otro                                           | `LEXBUF_PUSH()`                                                                                                                                                      | 6                                      | acumular caracteres del número                                                                     |
|      7 | Omitir separadores entre alpha y siguientes elementos                 | `is_space(c)` o `,`                            | omitir (`s++`,`col++`)                                                                                                                                               | 7                                      | tolera espacios/comas                                                                              |
|      7 |                                                                       | `\n`                                           | `s++`, `line++`, `col=1`, `state=8`                                                                                                                                  | 8                                      | nueva línea inicia vector de betas                                                                 |
|      7 |                                                                       | otro                                           | error → `state=0`                                                                                                                                                    | 0                                      | se esperaba coma o salto de línea                                                                  |
|      8 | Inicio del vector de betas (efectos de bloque) o comentario           | `is_space(c)`                                  | omitir → permanecer en `8`                                                                                                                                           | 8                                      | omitir espacios                                                                                    |
|      8 |                                                                       | `#`                                            | `state=9`                                                                                                                                                            | 9                                      | comentario antes de betas                                                                          |
|      8 |                                                                       | `begins_num(c)`                                | `LEXBUF_PUSH()`, `state=10`                                                                                                                                          | 10                                     | comenzar lectura de una beta                                                                       |
|      8 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|      9 | Omitir comentario (betas)                                             | hasta `\n`                                     | consumir caracteres, `col++`                                                                                                                                         | en `\n`: `state=8`, `line++`,`col=1`   | 8                                                                                                  |
|     10 | Cargar beta en el buffer léxico                                       | `is_separator(c)`                              | parsear `beta=strtod()`; validar; `fwrite(&beta,sizeof(double),1,f_out)`; `n++`; resetear lexema; `state=11`                                                         | 11                                     | cada beta escrita incrementa `n` (#bloques)                                                        |
|     10 |                                                                       | otro                                           | `LEXBUF_PUSH()`                                                                                                                                                      | 10                                     |                                                                                                    |
|     11 | Omitir espacios después de beta                                       | `is_space(c)`                                  | omitir                                                                                                                                                               | 11                                     | omitir espacios                                                                                    |
|     11 |                                                                       | `,`                                            | `state=12` (`s++`,`col++`)                                                                                                                                           | 12                                     | más betas o separadores                                                                            |
|     11 |                                                                       | `\n`                                           | `state=14`, `s++`,`line++`,`col=1`                                                                                                                                   | 14                                     | fin de la línea de betas → pasar a taus                                                            |
|     11 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|     12 | Entre betas o finalizando el vector de betas                          | `is_space(c)`                                  | omitir                                                                                                                                                               | 12                                     | tolerar espacios                                                                                   |
|     12 |                                                                       | `,`                                            | `state=13`                                                                                                                                                           | 13                                     | coma extra                                                                                         |
|     12 |                                                                       | `begins_num(c)`                                | `LEXBUF_PUSH()`, `state=10`                                                                                                                                          | 10                                     | otra beta                                                                                          |
|     12 |                                                                       | `\n`                                           | `state=14`, `s++`,`line++`,`col=1`                                                                                                                                   | 14                                     | finalizar betas                                                                                    |
|     12 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|     13 | Omitir espacios y comas entre betas                                   | `is_space(c)` o `,`                            | omitir                                                                                                                                                               | 13                                     | tolera secuencias de separadores                                                                   |
|     13 |                                                                       | `\n`                                           | `state=14`,`s++`,`line++`,`col=1`                                                                                                                                    | 14                                     | salto de línea termina betas                                                                       |
|     13 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|     14 | Inicio de comentario o vector de taus (efectos de tratamiento)        | `is_space(c)`                                  | omitir                                                                                                                                                               | 14                                     |                                                                                                    |
|     14 |                                                                       | `#`                                            | `state=15`                                                                                                                                                           | 15                                     | comentario antes de taus                                                                           |
|     14 |                                                                       | `begins_num(c)`                                | `LEXBUF_PUSH()`, `state=16`                                                                                                                                          | 16                                     | comenzar lectura de taus                                                                           |
|     14 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|     15 | Omitir comentario (taus)                                              | hasta `\n`                                     | consumir                                                                                                                                                             | en `\n`: `state=14`, `line++`, `col=1` | 14                                                                                                 |
|     16 | Cargar tau en el buffer léxico                                        | `is_separator(c)`                              | parsear `tau=strtod()`; validar; `fwrite(&tau,sizeof(double),1,f_out)`; `m++`; resetear lexema; `state=17`                                                           | 17                                     | cada tau escrita incrementa `m` (#tratamientos)                                                    |
|     16 |                                                                       | otro                                           | `LEXBUF_PUSH()`                                                                                                                                                      | 16                                     |                                                                                                    |
|     17 | Omitir espacios después de tau                                        | `is_space(c)`                                  | omitir                                                                                                                                                               | 17                                     |                                                                                                    |
|     17 |                                                                       | `,`                                            | `state=18`                                                                                                                                                           | 18                                     | pueden venir más taus                                                                              |
|     17 |                                                                       | `\n`                                           | _finalizar encabezado_: `fseek(size_pos)`, escribir `n` y `m`, volver al final; setear `count_m=m-1`, `count_n=n`; `state=20`; `s++`,`line++`,`col=1`                | 20                                     | fin del encabezado; preparar lectura de matriz y sigma                                             |
|     17 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|     18 | Entre taus o finalizando vector de taus                               | `is_space(c)`                                  | omitir                                                                                                                                                               | 18                                     |                                                                                                    |
|     18 |                                                                       | `,`                                            | `state=19`                                                                                                                                                           | 19                                     | omitir comas extra                                                                                 |
|     18 |                                                                       | `begins_num(c)`                                | `LEXBUF_PUSH()`, `state=16`                                                                                                                                          | 16                                     | otro tau                                                                                           |
|     18 |                                                                       | `\n`                                           | finalizar encabezado (mismas acciones que en estado 17), `state=20`                                                                                                  | 20                                     |                                                                                                    |
|     18 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|     19 | Omitir espacios y comas tras una coma entre taus                      | `is_space(c)` o `,`                            | omitir                                                                                                                                                               | 19                                     |                                                                                                    |
|     19 |                                                                       | `\n`                                           | finalizar encabezado (escribir `n`,`m`), setear `count_m=m-1`, `count_n=n`, `state=20`                                                                               | 20                                     |                                                                                                    |
|     19 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|     20 | Inicio de lectura de celdas de la matriz o vector sigma o comentarios | `is_space(c)`                                  | omitir                                                                                                                                                               | 20                                     |                                                                                                    |
|     20 |                                                                       | `#`                                            | `state=21`                                                                                                                                                           | 21                                     | comentario en área de matriz/sigma                                                                 |
|     20 |                                                                       | `begins_num(c)` y `count_n > 0`                | `LEXBUF_PUSH()`, `state=22`                                                                                                                                          | 22                                     | lectura de datos de celdas de la matriz (filas restantes)                                          |
|     20 |                                                                       | `begins_num(c)` y `count_n == 0`               | `LEXBUF_PUSH()`, `count_m=m`, `state=26`                                                                                                                             | 26                                     | filas de la matriz finalizadas; comenzar lectura de sigma (alfabeto)                               |
|     20 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|     21 | Omitir comentario (área de matriz)                                    | hasta `\n`                                     | consumir                                                                                                                                                             | en `\n`: `state=20`, `line++`, `col=1` | 20                                                                                                 |
|     22 | Cargar dato numérico de la matriz en el buffer léxico                 | `is_separator(c)`                              | terminar lexema; `data=strtod(l,&end)` validar; si `len==0` escribir placeholder de longitud; `len++`; `fwrite(&data,sizeof(double),1,f_out)`; `lb_load=0; state=23` | 23                                     | las entradas de una celda se escriben consecutivamente; la longitud de la celda se escribe una vez |
|     22 |                                                                       | otro                                           | `LEXBUF_PUSH()`                                                                                                                                                      | 22                                     |                                                                                                    |
|     23 | Después de escribir un dato numérico en una celda                     | `is_space(c)`                                  | omitir                                                                                                                                                               | 23                                     |                                                                                                    |
|     23 |                                                                       | `,` y `count_m > 0`                            | escribir `len` en `size_pos`; `len=0`; `state=31`                                                                                                                    | 31                                     | la coma separa celdas en la misma fila                                                             |
|     23 |                                                                       | `,` y `count_m == 0`                           | `state=24`                                                                                                                                                           | 24                                     | coma al final de la fila                                                                           |
|     23 |                                                                       | `\n` y `count_m == 0`                          | escribir `len`; `len=0`; `state=20`; `count_m=m-1`; `count_n--`                                                                                                      | 20                                     | fin de la fila; actualizar contadores                                                              |
|     23 |                                                                       | `                                              | `                                                                                                                                                                    | `state=25`                             | 25                                                                                                 |
|     23 |                                                                       | `\n` y `count_m > 0`                           | error → `0`                                                                                                                                                          | 0                                      | fila incompleta                                                                                    |
|     23 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|     24 | Omitir espacios y comas tras la coma de fin de fila                   | `is_space(c)` o `,`                            | omitir                                                                                                                                                               | 24                                     |                                                                                                    |
|     24 |                                                                       | `\n`                                           | escribir `len`; `len=0`; `state=20`; `count_m=m-1`; `count_n--`                                                                                                      | 20                                     | finalizar manejo de la fila                                                                        |
|     24 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|     25 | Después de `                                                          | ` dentro de una celda                          | `is_space(c)`                                                                                                                                                        | omitir                                 | 25                                                                                                 |
|     25 |                                                                       | `begins_num(c)`                                | `LEXBUF_PUSH()`, `state=22`                                                                                                                                          | 22                                     | leer siguiente entrada de la misma celda                                                           |
|     25 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|     26 | Cargar sigma (alfabeto) en hexadecimal en el buffer léxico            | `is_separator(c)`                              | terminar lexema; `sigma=(uint32_t)strtoul(l,&end,16)` validar; `fwrite(&sigma,sizeof(uint32_t),1,f_out)`; `count_m--`; `lb_load=0; state=27`                         | 27                                     | cada valor hex corresponde a un símbolo del alfabeto                                               |
|     26 |                                                                       | otro                                           | `LEXBUF_PUSH()`                                                                                                                                                      | 26                                     |                                                                                                    |
|     27 | Omitir espacios y comas tras un sigma                                 | `is_space(c)`                                  | omitir                                                                                                                                                               | 27                                     |                                                                                                    |
|     27 |                                                                       | `,`                                            | `state=28`                                                                                                                                                           | 28                                     | pueden venir más valores sigma                                                                     |
|     27 |                                                                       | `\n` y `count_m==0`                            | `state=30` (éxito)                                                                                                                                                   | 30                                     | lectura de sigma completada correctamente                                                          |
|     27 |                                                                       | `\n` y `count_m>0`                             | error → `0`                                                                                                                                                          | 0                                      | faltan entradas sigma                                                                              |
|     27 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|     28 | Continuar lectura del vector sigma o finalizar archivo                | `is_space(c)`                                  | omitir                                                                                                                                                               | 28                                     |                                                                                                    |
|     28 |                                                                       | `,` y `count_m==0`                             | `state=29`                                                                                                                                                           | 29                                     | coma final permitida antes del salto de línea                                                      |
|     28 |                                                                       | `begins_num(c)` y `count_m>0`                  | `LEXBUF_PUSH()`, `state=26`                                                                                                                                          | 26                                     | otro valor sigma                                                                                   |
|     28 |                                                                       | `\n` y `count_m==0`                            | `state=30` (éxito)                                                                                                                                                   | 30                                     | salto de línea final tras sigma                                                                    |
|     28 |                                                                       | `\n` y `count_m>0`                             | error → `0`                                                                                                                                                          | 0                                      | alfabeto incompleto                                                                                |
|     28 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|     29 | Omitir espacios y comas tras una coma final en sigma                  | `is_space(c)` o `,`                            | omitir                                                                                                                                                               | 29                                     |                                                                                                    |
|     29 |                                                                       | `\n` y `count_m==0`                            | `state=30`                                                                                                                                                           | 30                                     | salto de línea final → éxito                                                                       |
|     29 |                                                                       | `\n` y `count_m>0`                             | error → `0`                                                                                                                                                          | 0                                      | faltan entradas sigma                                                                              |
|     29 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |
|     30 | Éxito (terminal)                                                      | cualquier entrada                              | sin acción                                                                                                                                                           | (terminal)                             | el parseo se completó correctamente                                                                |
|     31 | Inicio de lectura de una nueva fila tras cerrar la celda previa       | `is_space(c)`                                  | omitir                                                                                                                                                               | 31                                     |                                                                                                    |
|     31 |                                                                       | `begins_num(c)`                                | `LEXBUF_PUSH()`, `count_m--`, `state=22`                                                                                                                             | 22                                     | comenzar lectura de la primera celda de la siguiente columna                                       |
|     31 |                                                                       | otro                                           | error → `0`                                                                                                                                                          | 0                                      |                                                                                                    |

### Diagrama de transiciones de `fprocess_2w_model()`
La figura `figures/fprocess_diagram_figure.svg` resume la tabla de transiciones gráficamente. Las transiciones al estado `0` son implícitas cuando se lee un carácter cuya transición no está definida. Este diagrama fue generado utilizando `Graphviz` ; el código fuente se encuentra en `figures/fprocess_diagram.dot` para posterior tratamiento.

---

### Notas adicionales de implementación

- El parser escribe los valores en un archivo binario temporal (`%s.bin.tmp`) a medida que va parseando. Tras un parseo exitoso (`state == 30`), el archivo temporal se renombra al definitivo (`%s.bin`). Ante cualquier error, el archivo temporal se elimina y se escribe un archivo `.log` con el contenido de `err_buf`.

- Comportamiento de escritura del encabezado: inicialmente se reservan dos valores `size_t` de tipo _placeholder_ al inicio del archivo de salida. Después de leer el encabezado (betas y taus), cuando ya se conocen `n` y `m`, estos se escriben de vuelta en ese espacio reservado usando `fseek` y `fwrite`.

- Formato de las celdas de la matriz: para cada celda se escribe un `size_t` con la longitud (`len`), seguido de `len` valores `double`. Cuando el parser comienza una nueva celda, escribe un placeholder para la longitud, luego escribe los `len` valores `double`, y finalmente vuelve atrás para sobrescribir la longitud cuando la celda termina.

- El parseo hexadecimal de sigma utiliza `strtoul` con base 16 y escribe valores de tipo `uint32_t`.

---

## Recomendaciones finales
- Inicialice siempre `RachasErrorInfo`.
- Verifique dimensiones y contadores.
- Pruebe primero la versión mono-hilo.
- Defina y documente claramente el formato binario antes de implementar `fprocess_2w_model`.

---
**Autor:** Juan Mateo Rozo Torres.