/**
 * @file Core/metrics.h
 * @brief Cálculo de métricas de rendimiento y selección automática del mejor algoritmo.
 *
 * Responsable: Valeria Mundaray (Analista de Telemetría y Rendimiento de CPU).
 * Calcula tiempos de retorno, espera y respuesta por proceso, promedios del sistema,
 * utilización de CPU, throughput y cambios de contexto a partir de un Scheduler ejecutado.
 * El mejor algoritmo se selecciona por menor tiempo promedio de espera y desempate
 * por menor tiempo promedio de retorno.
 */

#pragma once

#include <string>
#include <vector>

#include "Core/scheduler.h"

struct ProcessMetrics {
    int pid;
    std::string name;
    int arrivalTime;
    int burstTime;
    int priority;
    int startTime;
    int completionTime;

    int turnaroundTime;  // completionTime - arrivalTime
    int waitingTime;     // turnaroundTime - burstTime
    int responseTime;    // startTime - arrivalTime
};

struct SystemMetrics {
    std::string algorithmName;
    std::vector<ProcessMetrics> perProcess;

    double avgTurnaroundTime = 0.0;
    double avgWaitingTime    = 0.0;
    double avgResponseTime   = 0.0;

    int totalTime         = 0;
    int busyTime          = 0;
    int idleTime          = 0;
    double cpuUtilization = 0.0;  // porcentaje [0, 100]
    double throughput     = 0.0;  // procesos por unidad de tiempo
    int contextSwitches   = 0;
};

// Calcula todas las métricas a partir de un Scheduler que ya llamó a run().
// Lanza std::logic_error si algún proceso no ha terminado o no ha iniciado.
SystemMetrics calculateMetrics(const Scheduler& scheduler);

// Selecciona el algoritmo ganador según el menor tiempo promedio de espera.
// En caso de empate, desempata por el menor tiempo promedio de retorno.
// Lanza std::invalid_argument si el vector de resultados está vacío.
const SystemMetrics& selectBestAlgorithm(const std::vector<SystemMetrics>& results);