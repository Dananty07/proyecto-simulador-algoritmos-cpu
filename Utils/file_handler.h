#pragma once
/**
 * @file Utils/file_handler.h
 * @brief Lectura/escritura de lotes de procesos y exportación de reportes CSV/TXT.
 *
 * Responsable: Roberto Ramírez (UI y Utilidades).
 * Permite cargar y guardar conjuntos de procesos en archivos de texto plano o CSV,
 * así como exportar resultados individuales (métricas + diagrama de Gantt) y
 * tablas comparativas entre algoritmos.
 */

#include <string>
#include <vector>

#include "Core/metrics.h"
#include "Core/process.h"
#include "Core/scheduler.h"

namespace Utils::FileHandler {

/**
 * @brief Resultado estructurado de la carga de procesos desde un archivo.
 */
struct LoadResult {
    bool success = false;
    std::vector<Process> processes;
    std::vector<std::string> warnings;
    std::string errorMessage;
};

/**
 * @brief Carga procesos desde un archivo de configuración (CSV, TXT u otro texto plano).
 *
 * Ignora líneas vacías, comentarios ('#' o '//') y encabezados.
 * Acepta separadores ',', ';', '|' o espacios, y PIDs en formato "P1" o "1".
 */
LoadResult loadProcessesFromFile(const std::string& filepath);

/**
 * @brief Guarda una lista de procesos en formato CSV (si termina en .csv) o tabular TXT.
 */
bool saveProcessesToFile(
    const std::string& filepath,
    const std::vector<Process>& processes,
    std::string& errorMsg);

/**
 * @brief Exporta las métricas completas y el diagrama de Gantt de una simulación.
 */
bool exportSimulationReport(
    const std::string& filepath,
    const SystemMetrics& metrics,
    const std::vector<GanttEntry>& gantt,
    std::string& errorMsg);

/**
 * @brief Exporta la tabla comparativa de varios algoritmos y la conclusión del ganador.
 */
bool exportComparisonReport(
    const std::string& filepath,
    const std::vector<SystemMetrics>& results,
    const SystemMetrics& best,
    std::string& errorMsg,
    const std::string& rationale = "");

}  // namespace Utils::FileHandler