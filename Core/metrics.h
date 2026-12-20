/**
 * @file Core/metrics.h
 * @brief Cálculo de métricas de rendimiento y selección automática del mejor algoritmo.
 *
 * Responsable: Valeria Mundaray (Analista de Telemetría y Rendimiento de CPU).
 * Calcula tiempos de retorno, espera y respuesta por proceso, promedios del sistema,
 * utilización de CPU, throughput y cambios de contexto a partir de un Scheduler ejecutado.
 *
 * Criterio de selección del mejor algoritmo:
 *   1. Menor tiempo promedio de espera (avgWaitingTime).
 *   2. En caso de empate, menor tiempo promedio de retorno (avgTurnaroundTime).
 */

#pragma once

#include <string>
#include <vector>

#include "Core/scheduler.h"

/**
 * @brief Datos base y métricas temporales calculadas para un proceso individual.
 */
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

/**
 * @brief Resultados globales de rendimiento para una ejecución completa del simulador.
 */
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
// Lanza std::invalid_argument si no hay procesos y std::logic_error si alguno no ha finalizado.
SystemMetrics calculateMetrics(const Scheduler& scheduler);

// Selecciona el algoritmo ganador según menor espera promedio (desempate por menor retorno).
// Lanza std::invalid_argument si el vector de resultados está vacío.
const SystemMetrics& selectBestAlgorithm(const std::vector<SystemMetrics>& results);