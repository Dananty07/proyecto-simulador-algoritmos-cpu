# Manual de usuario: archivos de entrada y generación

Esta guía muestra el uso de los archivos para cargar y crear procesos. No muestra el código interno.

## file_handler.cpp

Permite usar datos guardados fuera del programa y exportar los resultados.

### Cargar procesos

El archivo puede ser `.txt` o `.csv`. Cada línea debe contener un proceso con cuatro valores:

```text

Identificador, Tiempo de llegada, Duración, Prioridad

```

Ejemplo:

```text

P1,0,8,3

P2,1,4,1

P3,2,9,4

P4,3,5,2

```

Los valores pueden separarse con comas, punto y coma, barras o espacios. Las líneas vacías y las que inician con `#` o `//` no se cuentan como procesos.

Al cargar:

- Los procesos válidos pasan a la lista del simulador.

- Los procesos repetidos se omiten.

- Los datos incorrectos se omiten y se muestran como avisos.

- Si no queda ningún proceso válido, el archivo no se carga.

### Guardar procesos

Crea un archivo `.txt` o `.csv` con la lista de procesos actual. Sirve para guardar un lote o usarlo en otra simulación.

### Exportar una simulación

Guarda los resultados de un algoritmo tras ejecutarlo. El reporte contiene:

- Nombre del algoritmo.

- Datos de cada proceso.

- Inicio y finalización.

- Tiempo de retorno.

- Tiempo de espera.

- Tiempo de respuesta.

- Orden de ejecución en Gantt.

- Promedios y utilización de CPU.

### Exportar una comparación

Guarda los resultados de comparar todos los algoritmos. El reporte muestra una tabla con los promedios de cada método y el método recomendado.

## process_generator.cpp

Genera procesos de prueba con valores aleatorios.

El usuario puede establecer:

- Cantidad de procesos.

- Tiempo máximo de llegada.

- Duración mínima.

- Duración máxima.

- Prioridad máxima.

- Semilla.

La semilla permite decidir si se desea una generación nueva o repetible:

- **Semilla 0:** genera un lote diferente cada vez.

- **Otra semilla:** vuelve a crear los mismos valores si se conservan las demás opciones.

El proceso P1 inicia con tiempo de llegada 0. Los siguientes procesos reciben nombres como P2, P3, P4, con tiempos y prioridades dentro de los rangos elegidos.

Este archivo no carga archivos ni ejecuta simulaciones. Su objetivo es preparar rápido una lista de procesos para probar el simulador.

## Uso básico entre ambos archivos

1. Use `process_generator.cpp` para generar automáticamente un lote de prueba.

2. Use `file_handler.cpp` para cargar un lote guardado.

3. Ejecute los algoritmos con el menú del simulador.

4. Use `file_handler.cpp` nuevamente para guardar procesos o exportar resultados.