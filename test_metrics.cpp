/**
 * @file test_metrics.cpp
 * @brief Pruebas unitarias y matriz de validación del módulo Core/metrics.
 *
 * Responsable: Valeria Mundaray (Analista de Telemetría y Rendimiento de CPU).
 * Valida calculateMetrics() y selectBestAlgorithm() usando el Lote 1 de pruebas
 * (Procesos Básicos) frente a los valores de referencia de Comparacion.csv:
 * FCFS, SJF, Prioridades (sin y con desalojo) y Round Robin (q=2 y q=4).
 */

#include <cassert>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <vector>

#include "Core/metrics.h"
#include "Core/process.h"
#include "Core/scheduler.h"

namespace {

bool approxEqual(double a, double b, double eps = 1e-2) {
    return std::fabs(a - b) <= eps;
}

struct Step {
    int pid;
    int duration;
};

class ReplayScheduler : public Scheduler {
public:
    ReplayScheduler(std::string algoName, std::vector<Process> processes, std::vector<Step> plan)
        : Scheduler(std::move(processes)), name_(std::move(algoName)), plan_(std::move(plan)) {}

    std::string name() const override { return name_; }

protected:
    void schedule() override {
        for (const auto& step : plan_) {
            Process* target = nullptr;
            for (auto& p : processes_) {
                if (p.pid == step.pid) {
                    target = &p;
                    break;
                }
            }
            assert(target != nullptr);
            execute(*target, step.duration);
        }
    }

private:
    std::string name_;
    std::vector<Step> plan_;
};

void printMetrics(const SystemMetrics& m) {
    std::cout << "\n=== " << m.algorithmName << " ===\n";
    std::cout << std::fixed << std::setprecision(2)
              << "Prom. Espera: " << m.avgWaitingTime
              << " | Prom. Retorno: " << m.avgTurnaroundTime
              << " | Prom. Respuesta: " << m.avgResponseTime
              << " | CPU: " << m.cpuUtilization << "%"
              << " | Cambios ctx: " << m.contextSwitches << "\n";
}

}  // namespace

int main() {
    // Lote 1: P1(0,8,3), P2(1,4,1), P3(2,9,4), P4(3,5,2)
    const std::vector<Process> lote1 = {
        Process(1, 0, 8, 3),
        Process(2, 1, 4, 1),
        Process(3, 2, 9, 4),
        Process(4, 3, 5, 2),
    };

    // 1. FCFS
    ReplayScheduler fcfs("FCFS", lote1, {{1, 8}, {2, 4}, {3, 9}, {4, 5}});
    fcfs.run();
    SystemMetrics mFcfs = calculateMetrics(fcfs);
    assert(approxEqual(mFcfs.avgWaitingTime, 8.75));
    assert(approxEqual(mFcfs.avgTurnaroundTime, 15.25));
    assert(approxEqual(mFcfs.avgResponseTime, 8.75));
    assert(mFcfs.contextSwitches == 3);
    assert(approxEqual(mFcfs.cpuUtilization, 100.0));

    // 2. SJF (No apropiativo)
    ReplayScheduler sjf("SJF", lote1, {{1, 8}, {2, 4}, {4, 5}, {3, 9}});
    sjf.run();
    SystemMetrics mSjf = calculateMetrics(sjf);
    assert(approxEqual(mSjf.avgWaitingTime, 7.75));
    assert(approxEqual(mSjf.avgTurnaroundTime, 14.25));
    assert(approxEqual(mSjf.avgResponseTime, 7.75));
    assert(mSjf.contextSwitches == 3);
    assert(approxEqual(mSjf.cpuUtilization, 100.0));

    // 3. Prioridad sin desalojo
    ReplayScheduler prioNo("Prioridad sin desalojo", lote1, {{1, 8}, {2, 4}, {4, 5}, {3, 9}});
    prioNo.run();
    SystemMetrics mPrioNo = calculateMetrics(prioNo);
    assert(approxEqual(mPrioNo.avgWaitingTime, 7.75));
    assert(approxEqual(mPrioNo.avgTurnaroundTime, 14.25));
    assert(approxEqual(mPrioNo.avgResponseTime, 7.75));
    assert(mPrioNo.contextSwitches == 3);
    assert(approxEqual(mPrioNo.cpuUtilization, 100.0));

    // 4. Prioridad con desalojo
    ReplayScheduler prioPre("Prioridad con desalojo", lote1,
                            {{1, 1}, {2, 4}, {4, 5}, {1, 7}, {3, 9}});
    prioPre.run();
    SystemMetrics mPrioPre = calculateMetrics(prioPre);
    assert(approxEqual(mPrioPre.avgWaitingTime, 6.50));
    assert(approxEqual(mPrioPre.avgTurnaroundTime, 13.00));
    assert(approxEqual(mPrioPre.avgResponseTime, 4.25));
    assert(mPrioPre.contextSwitches == 4);
    assert(approxEqual(mPrioPre.cpuUtilization, 100.0));

    // 5. Round Robin (q=2) — alineado con arrivalsIn(turnStart, now()] de Core/algorithms/round_robin.cpp
    ReplayScheduler rr2("Round Robin (q=2)", lote1,
                        {{1, 2}, {2, 2}, {3, 2}, {1, 2}, {4, 2}, {2, 2},
                         {3, 2}, {1, 2}, {4, 2}, {3, 2}, {1, 2}, {4, 1}, {3, 3}});
    rr2.run();
    SystemMetrics mRr2 = calculateMetrics(rr2);
    assert(approxEqual(mRr2.avgWaitingTime, 12.75));
    assert(approxEqual(mRr2.avgTurnaroundTime, 19.25));
    assert(approxEqual(mRr2.avgResponseTime, 2.00));
    assert(mRr2.contextSwitches == 12);
    assert(approxEqual(mRr2.cpuUtilization, 100.0));

    // 6. Round Robin (q=4) — alineado con arrivalsIn(turnStart, now()] de Core/algorithms/round_robin.cpp
    ReplayScheduler rr4("Round Robin (q=4)", lote1,
                        {{1, 4}, {2, 4}, {3, 4}, {4, 4}, {1, 4}, {3, 4}, {4, 1}, {3, 1}});
    rr4.run();
    SystemMetrics mRr4 = calculateMetrics(rr4);
    assert(approxEqual(mRr4.avgWaitingTime, 11.75));
    assert(approxEqual(mRr4.avgTurnaroundTime, 18.25));
    assert(approxEqual(mRr4.avgResponseTime, 4.50));
    assert(mRr4.contextSwitches == 7);
    assert(approxEqual(mRr4.cpuUtilization, 100.0));

    std::vector<SystemMetrics> all = {mFcfs, mSjf, mPrioNo, mPrioPre, mRr2, mRr4};
    for (const auto& m : all) {
        printMetrics(m);
    }

    const SystemMetrics& winner = selectBestAlgorithm(all);
    std::cout << "\n>>> Mejor algoritmo Lote 1: " << winner.algorithmName << "\n";
    assert(winner.algorithmName == "Prioridad con desalojo");

    std::cout << ">>> Todas las validaciones coincidieron al 100% con Comparacion.csv.\n";
    return 0;
}