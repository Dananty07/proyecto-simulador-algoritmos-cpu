# Simulador de Algoritmos de Planificación de CPU

Proyecto de **Sistemas Operativos** (UCAB) en **C++20** para simular y comparar **FCFS**, **SJF (no apropiativo)**, **Round Robin** y **Prioridades** (con o sin desalojo), con cálculo de métricas, diagrama de Gantt y comparación automática.

## Requisitos
- Compilador compatible con **C++20** (`g++`) y `make`.
- Para la interfaz gráfica (`simulador_gui`): **CMake** y **Qt 6** (`Widgets`), además de servidor gráfico.

## Compilación y ejecución
Desde la raíz del repositorio:

```bash
# Consola (CLI)
make clean && make
./simulador

# Interfaz gráfica (Qt 6)
make gui
./build_qt/simulador_gui

# Limpiar artefactos de Qt
make clean-gui