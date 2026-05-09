# Definiciones de constantes (Macros)
#define VALOR_MINIMO 0.001
#define ALPHA 0.05

# Función para preparar los datos
function normalizar_matriz(datos) {
    n <- length(datos)
    media <- mean(datos)
    return (datos - media) / (sum(datos) + VALOR_MINIMO)
}

