#pragma once
// UI/results_display.h — Visualizacion de resultados en consola:
// diagrama de Gantt, tabla de metricas y comparacion entre algoritmos.

#include <string>
#include <vector>

#include "Core/metrics.h"
#include "Core/scheduler.h"

namespace UI {

// Dibuja el diagrama de Gantt en texto (con colores ANSI si la terminal los admite).
void printGantt(const std::vector<GanttEntry>& gantt, const std::string& title);

// Tabla con las metricas de cada proceso y sus promedios.
void printMetricsTable(const SystemMetrics& metrics);

// Resumen del sistema: tiempo total, utilizacion de CPU, throughput, cambios de contexto.
void printSummary(const SystemMetrics& metrics);

// Reporte completo de una simulacion: Gantt + tabla + resumen.
void printReport(const Scheduler& scheduler, const SystemMetrics& metrics);

// Comparacion entre algoritmos: tabla, graficos de barras y conclusion automatica.
void printComparison(const std::vector<SystemMetrics>& results);

}  // namespace UI
