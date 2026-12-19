#pragma once
// Core/metrics.h — Cálculo de métricas de rendimiento a partir de un Scheduler ya ejecutado.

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

    int totalTime       = 0;
    int busyTime        = 0;
    int idleTime        = 0;
    double cpuUtilization = 0.0;  // porcentaje [0, 100]
    double throughput     = 0.0;  // procesos por unidad de tiempo
    int contextSwitches   = 0;
};

// Calcula todas las métricas a partir de un Scheduler que ya llamó a run().
// Lanza std::logic_error si algún proceso no ha terminado o no ha iniciado.
SystemMetrics calculateMetrics(const Scheduler& scheduler);