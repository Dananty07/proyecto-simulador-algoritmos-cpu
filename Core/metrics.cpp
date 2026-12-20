/**
 * @file Core/metrics.cpp
 * @brief Implementación del cálculo de métricas de rendimiento y selección del ganador.
 *
 * Responsable: Valeria Mundaray (Analista de Telemetría y Rendimiento de CPU).
 * Procesa el vector de procesos y el historial del diagrama de Gantt de Core/scheduler.h
 * para obtener indicadores individuales, globales y comparar múltiples algoritmos.
 */

#include "Core/metrics.h"

#include <cmath>
#include <stdexcept>

SystemMetrics calculateMetrics(const Scheduler& scheduler) {
    const auto& processes = scheduler.processes();
    if (processes.empty()) {
        throw std::invalid_argument("calculateMetrics: no hay procesos para evaluar");
    }

    SystemMetrics result;
    result.algorithmName   = scheduler.name();
    result.totalTime       = scheduler.totalTime();
    result.contextSwitches = scheduler.contextSwitches();
    result.perProcess.reserve(processes.size());

    double sumTurnaround = 0.0;
    double sumWaiting    = 0.0;
    double sumResponse   = 0.0;

    // Calcular métricas individuales y acumular sumatorias para los promedios.
    for (const auto& p : processes) {
        if (!p.isFinished() || !p.hasStarted()) {
            throw std::logic_error("calculateMetrics: el proceso " + p.name +
                                   " no ha finalizado. Ejecuta scheduler.run() primero.");
        }

        ProcessMetrics pm{};
        pm.pid            = p.pid;
        pm.name           = p.name;
        pm.arrivalTime    = p.arrivalTime;
        pm.burstTime      = p.burstTime;
        pm.priority       = p.priority;
        pm.startTime      = p.startTime;
        pm.completionTime = p.completionTime;

        pm.turnaroundTime = p.completionTime - p.arrivalTime;
        pm.waitingTime    = pm.turnaroundTime - p.burstTime;
        pm.responseTime   = p.startTime - p.arrivalTime;

        sumTurnaround += pm.turnaroundTime;
        sumWaiting    += pm.waitingTime;
        sumResponse   += pm.responseTime;

        result.perProcess.push_back(pm);
    }

    const double n = static_cast<double>(processes.size());
    result.avgTurnaroundTime = sumTurnaround / n;
    result.avgWaitingTime    = sumWaiting / n;
    result.avgResponseTime   = sumResponse / n;

    // Tiempo ocupado calculado desde el diagrama de Gantt (excluyendo bloques ociosos).
    int busy = 0;
    for (const auto& entry : scheduler.gantt()) {
        if (!entry.isIdle()) {
            busy += entry.duration();
        }
    }
    result.busyTime = busy;
    result.idleTime = result.totalTime - result.busyTime;

    if (result.totalTime > 0) {
        result.cpuUtilization =
            (static_cast<double>(result.busyTime) / static_cast<double>(result.totalTime)) * 100.0;
        result.throughput = n / static_cast<double>(result.totalTime);
    }

    return result;
}

const SystemMetrics& selectBestAlgorithm(const std::vector<SystemMetrics>& results) {
    if (results.empty()) {
        throw std::invalid_argument("selectBestAlgorithm: no hay resultados para comparar");
    }

    constexpr double kEps = 1e-9;  // Tolerancia para comparar valores double.
    std::size_t bestIndex = 0;

    // Recorrido lineal: gana menor espera promedio; si empatan, menor retorno promedio.
    for (std::size_t i = 1; i < results.size(); ++i) {
        const auto& candidate = results[i];
        const auto& best      = results[bestIndex];

        if (candidate.avgWaitingTime + kEps < best.avgWaitingTime) {
            bestIndex = i;
        } else if (std::fabs(candidate.avgWaitingTime - best.avgWaitingTime) <= kEps &&
                   candidate.avgTurnaroundTime + kEps < best.avgTurnaroundTime) {
            bestIndex = i;
        }
    }

    return results[bestIndex];
}