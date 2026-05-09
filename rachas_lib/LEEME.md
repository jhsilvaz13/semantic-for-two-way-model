# rachas.h

Para compilar la librería  en MS Windows`rachas.h` y el ejemplo `rachas.c` se recomienda utilizar **MS Visual Studio Code**, junto con la consola MSYS2 *(gcc / MINGW) https://www.mingw-w64.org/getting-started/msys2/*

**Comando de compilación:**
```bash
$ gcc rachas.c rachas.h
```
## Creando modelos de dos vías
El documento `sample\2w_model.csv` sirve como ejemplo para crear modelos de dos vías, en MS Windows se puede utilizar Excel para editarlo. MS Excel sin embargo presenta limitaciones para dibujar caracteres Unicode, por lo que no es óptimo para visualizar resultados en modelos de rachas multicotomizados. Libre office calc es una alternativa viable para este fin. (ver: https://www.libreoffice.org/)

El orden de aparición de la información es: 
`COMMENTS ALPHA COMMENTS BETAS COMMENTS TAUS COMMENTS MATRIX COMMENTS SIGMA`

Los comentarios son opcionales, se guarda el archivo como .csv separando celdas con comas. Desactivar el uso de comillas para delimitar cadenas dentro de las celdas.

## Utilizando el ejemplo a.exe
1. Abrir la carpeta `sample`
2. Hacer click en la barra superior que contiene la dirección de la carpeta. Aparece al lado izquierdo de la opción de búsqueda en la carpeta.
3. Escribir "cmd" para abrir una consola en el directorio.
4. Utilizar el siguiente comando:
```cl
a.exe 2w_model stk_model
```
5. En la carpeta aparecerán los archivos `2w_model.bin` y `stk_model.csv`. En la consola se verán ejemplos de operaciones punto realizadas sobre el modelo.
## Documentación adicional
La carpeta `docs` contiene información adicional sobre la librería en varios formatos.