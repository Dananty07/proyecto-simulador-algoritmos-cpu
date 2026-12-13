/**
 * @file tests/test_non_preemptive.cpp
 * @brief Suite de pruebas unitarias aisladas para los módulos FCFS y SJF.
 *
 * Responsable: Miguel Veliz (Estratega de Despacho No Apropiativo).
 * Valida:
 *   - Conjunto 1 del enunciado (Procesos Básicos).
 *   - Conjunto 2 del enunciado (Procesos Variados).
 *   - Conjunto 3 (Caso Personal con huecos IDLE, empates y entrada desordenada).
 *   - Desempates por PID, caso de un solo proceso e idempotencia de run().
 *   - Validación de entradas inválidas delegada a Process y Scheduler.
 */

#include <cmath>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "Core/algorithms/fcfs.h"
#include "Core/algorithms/sjf.h"

namespace {

void check(bool condition, const char* expr, int line) {
    if (!condition) {
        std::cerr << "[FALLO] Línea " << line << ": " << expr << '\n';
        std::exit(EXIT_FAILURE);
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

int turnaroundTime(const Process& p) { return p.completionTime - p.arrivalTime; }
int waitingTime(const Process& p)    { return turnaroundTime(p) - p.burstTime; }
int responseTime(const Process& p)   { return p.startTime - p.arrivalTime; }

double cpuUtilization(const Scheduler& s) {
    if (s.totalTime() == 0) return 0.0;
    int busy = 0;
    for (const auto& e : s.gantt()) {
        if (!e.isIdle()) busy += e.duration();
    }
    return (static_cast<double>(busy) / static_cast<double>(s.totalTime())) * 100.0;
}

bool approxEqual(double a, double b, double eps = 1e-6) {
    return std::fabs(a - b) < eps;
}

// ---------------------------------------------------------------------------
// 1. Conjunto 1 del enunciado: Procesos Básicos
//    P1(arr=0, burst=8, prio=3), P2(1, 4, 1), P3(2, 9, 4), P4(3, 5, 2)
// ---------------------------------------------------------------------------
void testConjunto1Basicos() {
    const std::vector<Process> procesos = {
        Process(1, 0, 8, 3, "P1"),
        Process(2, 1, 4, 1, "P2"),
        Process(3, 2, 9, 4, "P3"),
        Process(4, 3, 5, 2, "P4"),
    };

    // --- FCFS: P1[0,8) -> P2[8,12) -> P3[12,21) -> P4[21,26) ---
    {
        FCFS fcfs(procesos);
        fcfs.run();

        CHECK(fcfs.totalTime() == 26);
        CHECK(fcfs.contextSwitches() == 3);
        CHECK(approxEqual(cpuUtilization(fcfs), 100.0));
        CHECK(fcfs.gantt().size() == 4);
        CHECK(fcfs.gantt()[0].pid == 1 && fcfs.gantt()[0].start == 0  && fcfs.gantt()[0].end == 8);
        CHECK(fcfs.gantt()[1].pid == 2 && fcfs.gantt()[1].start == 8  && fcfs.gantt()[1].end == 12);
        CHECK(fcfs.gantt()[2].pid == 3 && fcfs.gantt()[2].start == 12 && fcfs.gantt()[2].end == 21);
        CHECK(fcfs.gantt()[3].pid == 4 && fcfs.gantt()[3].start == 21 && fcfs.gantt()[3].end == 26);

        const Process* p1 = fcfs.findProcess(1);
        const Process* p2 = fcfs.findProcess(2);
        const Process* p3 = fcfs.findProcess(3);
        const Process* p4 = fcfs.findProcess(4);
        CHECK(p1 && p2 && p3 && p4);

        CHECK(turnaroundTime(*p1) == 8  && waitingTime(*p1) == 0  && responseTime(*p1) == 0);
        CHECK(turnaroundTime(*p2) == 11 && waitingTime(*p2) == 7  && responseTime(*p2) == 7);
        CHECK(turnaroundTime(*p3) == 19 && waitingTime(*p3) == 10 && responseTime(*p3) == 10);
        CHECK(turnaroundTime(*p4) == 23 && waitingTime(*p4) == 18 && responseTime(*p4) == 18);
    }

    // --- SJF No Apropiativo: P1[0,8) -> P2[8,12) -> P4[12,17) -> P3[17,26) ---
    {
        SJF sjf(procesos);
        sjf.run();

        CHECK(sjf.totalTime() == 26);
        CHECK(sjf.contextSwitches() == 3);
        CHECK(approxEqual(cpuUtilization(sjf), 100.0));
        CHECK(sjf.gantt().size() == 4);
        CHECK(sjf.gantt()[0].pid == 1 && sjf.gantt()[0].start == 0  && sjf.gantt()[0].end == 8);
        CHECK(sjf.gantt()[1].pid == 2 && sjf.gantt()[1].start == 8  && sjf.gantt()[1].end == 12);
        CHECK(sjf.gantt()[2].pid == 4 && sjf.gantt()[2].start == 12 && sjf.gantt()[2].end == 17);
        CHECK(sjf.gantt()[3].pid == 3 && sjf.gantt()[3].start == 17 && sjf.gantt()[3].end == 26);

        const Process* p1 = sjf.findProcess(1);
        const Process* p2 = sjf.findProcess(2);
        const Process* p3 = sjf.findProcess(3);
        const Process* p4 = sjf.findProcess(4);
        CHECK(p1 && p2 && p3 && p4);

        CHECK(turnaroundTime(*p1) == 8  && waitingTime(*p1) == 0  && responseTime(*p1) == 0);
        CHECK(turnaroundTime(*p2) == 11 && waitingTime(*p2) == 7  && responseTime(*p2) == 7);
        CHECK(turnaroundTime(*p4) == 14 && waitingTime(*p4) == 9  && responseTime(*p4) == 9);
        CHECK(turnaroundTime(*p3) == 24 && waitingTime(*p3) == 15 && responseTime(*p3) == 15);
    }
}

// ---------------------------------------------------------------------------
// 2. Conjunto 2 del enunciado: Procesos Variados
//    P1(0,10,2), P2(2,3,1), P3(4,6,3), P4(6,1,1), P5(8,4,2)
// ---------------------------------------------------------------------------
void testConjunto2Variados() {
    const std::vector<Process> procesos = {
        Process(1, 0, 10, 2, "P1"),
        Process(2, 2,  3, 1, "P2"),
        Process(3, 4,  6, 3, "P3"),
        Process(4, 6,  1, 1, "P4"),
        Process(5, 8,  4, 2, "P5"),
    };

    // --- FCFS: P1[0,10) -> P2[10,13) -> P3[13,19) -> P4[19,20) -> P5[20,24) ---
    {
        FCFS fcfs(procesos);
        fcfs.run();

        CHECK(fcfs.totalTime() == 24);
        CHECK(fcfs.contextSwitches() == 4);
        CHECK(fcfs.gantt().size() == 5);
        CHECK(turnaroundTime(*fcfs.findProcess(1)) == 10 && waitingTime(*fcfs.findProcess(1)) == 0);
        CHECK(turnaroundTime(*fcfs.findProcess(2)) == 11 && waitingTime(*fcfs.findProcess(2)) == 8);
        CHECK(turnaroundTime(*fcfs.findProcess(3)) == 15 && waitingTime(*fcfs.findProcess(3)) == 9);
        CHECK(turnaroundTime(*fcfs.findProcess(4)) == 14 && waitingTime(*fcfs.findProcess(4)) == 13);
        CHECK(turnaroundTime(*fcfs.findProcess(5)) == 16 && waitingTime(*fcfs.findProcess(5)) == 12);
    }

    // --- SJF: P1[0,10) -> P4[10,11) -> P2[11,14) -> P5[14,18) -> P3[18,24) ---
    {
        SJF sjf(procesos);
        sjf.run();

        CHECK(sjf.totalTime() == 24);
        CHECK(sjf.contextSwitches() == 4);
        CHECK(sjf.gantt().size() == 5);
        CHECK(sjf.gantt()[0].pid == 1);
        CHECK(sjf.gantt()[1].pid == 4);
        CHECK(sjf.gantt()[2].pid == 2);
        CHECK(sjf.gantt()[3].pid == 5);
        CHECK(sjf.gantt()[4].pid == 3);

        CHECK(turnaroundTime(*sjf.findProcess(1)) == 10 && waitingTime(*sjf.findProcess(1)) == 0);
        CHECK(turnaroundTime(*sjf.findProcess(4)) == 5  && waitingTime(*sjf.findProcess(4)) == 4);
        CHECK(turnaroundTime(*sjf.findProcess(2)) == 12 && waitingTime(*sjf.findProcess(2)) == 9);
        CHECK(turnaroundTime(*sjf.findProcess(5)) == 10 && waitingTime(*sjf.findProcess(5)) == 6);
        CHECK(turnaroundTime(*sjf.findProcess(3)) == 20 && waitingTime(*sjf.findProcess(3)) == 14);
    }
}

// ---------------------------------------------------------------------------
// 3. Conjunto 3 (Caso Personal): huecos IDLE, empates y entrada desordenada
//    P1(2,5,2), P2(2,3,1), P3(4,3,3), P4(5,3,2), P5(20,2,1)
// ---------------------------------------------------------------------------
void testConjunto3Personal() {
    // Se entrega intencionalmente desordenado para verificar la ordenación estable.
    const std::vector<Process> procesos = {
        Process(5, 20, 2, 1, "P5"),
        Process(3,  4, 3, 3, "P3"),
        Process(2,  2, 3, 1, "P2"),
        Process(4,  5, 3, 2, "P4"),
        Process(1,  2, 5, 2, "P1"),
    };

    // --- FCFS: IDLE[0,2) -> P1[2,7) -> P2[7,10) -> P3[10,13) -> P4[13,16) -> IDLE[16,20) -> P5[20,22) ---
    {
        FCFS fcfs(procesos);
        fcfs.run();

        CHECK(fcfs.totalTime() == 22);
        CHECK(fcfs.contextSwitches() == 4);
        CHECK(approxEqual(cpuUtilization(fcfs), (16.0 / 22.0) * 100.0));
        CHECK(fcfs.gantt().size() == 7);
        CHECK(fcfs.gantt()[0].isIdle() && fcfs.gantt()[0].start == 0  && fcfs.gantt()[0].end == 2);
        CHECK(fcfs.gantt()[1].pid == 1 && fcfs.gantt()[1].start == 2  && fcfs.gantt()[1].end == 7);
        CHECK(fcfs.gantt()[2].pid == 2 && fcfs.gantt()[2].start == 7  && fcfs.gantt()[2].end == 10);
        CHECK(fcfs.gantt()[3].pid == 3 && fcfs.gantt()[3].start == 10 && fcfs.gantt()[3].end == 13);
        CHECK(fcfs.gantt()[4].pid == 4 && fcfs.gantt()[4].start == 13 && fcfs.gantt()[4].end == 16);
        CHECK(fcfs.gantt()[5].isIdle() && fcfs.gantt()[5].start == 16 && fcfs.gantt()[5].end == 20);
        CHECK(fcfs.gantt()[6].pid == 5 && fcfs.gantt()[6].start == 20 && fcfs.gantt()[6].end == 22);

        CHECK(waitingTime(*fcfs.findProcess(5)) == 0 && responseTime(*fcfs.findProcess(5)) == 0);
    }

    // --- SJF: IDLE[0,2) -> P2[2,5) -> P3[5,8) -> P4[8,11) -> P1[11,16) -> IDLE[16,20) -> P5[20,22) ---
    {
        SJF sjf(procesos);
        sjf.run();

        CHECK(sjf.totalTime() == 22);
        CHECK(sjf.contextSwitches() == 4);
        CHECK(approxEqual(cpuUtilization(sjf), (16.0 / 22.0) * 100.0));
        CHECK(sjf.gantt().size() == 7);
        CHECK(sjf.gantt()[0].isIdle() && sjf.gantt()[0].end == 2);
        CHECK(sjf.gantt()[1].pid == 2 && sjf.gantt()[1].start == 2  && sjf.gantt()[1].end == 5);
        CHECK(sjf.gantt()[2].pid == 3 && sjf.gantt()[2].start == 5  && sjf.gantt()[2].end == 8);
        CHECK(sjf.gantt()[3].pid == 4 && sjf.gantt()[3].start == 8  && sjf.gantt()[3].end == 11);
        CHECK(sjf.gantt()[4].pid == 1 && sjf.gantt()[4].start == 11 && sjf.gantt()[4].end == 16);
        CHECK(sjf.gantt()[5].isIdle() && sjf.gantt()[5].start == 16 && sjf.gantt()[5].end == 20);
        CHECK(sjf.gantt()[6].pid == 5 && sjf.gantt()[6].start == 20 && sjf.gantt()[6].end == 22);

        CHECK(turnaroundTime(*sjf.findProcess(1)) == 14 && waitingTime(*sjf.findProcess(1)) == 9);
        CHECK(turnaroundTime(*sjf.findProcess(2)) == 3  && waitingTime(*sjf.findProcess(2)) == 0);
        CHECK(turnaroundTime(*sjf.findProcess(3)) == 4  && waitingTime(*sjf.findProcess(3)) == 1);
        CHECK(turnaroundTime(*sjf.findProcess(4)) == 6  && waitingTime(*sjf.findProcess(4)) == 3);
        CHECK(turnaroundTime(*sjf.findProcess(5)) == 2  && waitingTime(*sjf.findProcess(5)) == 0);
    }
}

// ---------------------------------------------------------------------------
// 4. Casos borde: desempate total por PID, un solo proceso e idempotencia
// ---------------------------------------------------------------------------
void testCasosBordeYReejecucion() {
    // Empate total en arrivalTime y burstTime -> debe desempatar por PID ascendente.
    const std::vector<Process> empateTotal = {
        Process(9, 0, 4),
        Process(3, 0, 4),
        Process(5, 0, 4),
    };

    SJF sjf(empateTotal);
    sjf.run();
    CHECK(sjf.gantt().size() == 3);
    CHECK(sjf.gantt()[0].pid == 3);
    CHECK(sjf.gantt()[1].pid == 5);
    CHECK(sjf.gantt()[2].pid == 9);

    // Reejecución (idempotencia): llamar a run() de nuevo produce exactamente lo mismo.
    sjf.run();
    CHECK(sjf.totalTime() == 12);
    CHECK(sjf.gantt().size() == 3);
    CHECK(sjf.gantt()[0].pid == 3 && sjf.gantt()[2].pid == 9);

    // Un solo proceso: 0 cambios de contexto.
    FCFS single({Process(1, 0, 7)});
    single.run();
    CHECK(single.totalTime() == 7);
    CHECK(single.contextSwitches() == 0);
    CHECK(single.findProcess(1)->isFinished());
    CHECK(single.findProcess(1)->remainingTime == 0);
}

// ---------------------------------------------------------------------------
// 5. Robustez: entradas inválidas capturadas por Process y Scheduler
// ---------------------------------------------------------------------------
void testValidacionEntradas() {
    bool threw = false;
    try {
        FCFS vacio({});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);

    threw = false;
    try {
        SJF duplicado({Process(1, 0, 5), Process(1, 2, 3)});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);

    threw = false;
    try {
        Process invalido(1, -1, 5);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);

    threw = false;
    try {
        Process rafagaCero(1, 0, 0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

}  // namespace

int main() {
    testConjunto1Basicos();
    testConjunto2Variados();
    testConjunto3Personal();
    testCasosBordeYReejecucion();
    testValidacionEntradas();

    std::cout << "[OK] Todas las pruebas unitarias de FCFS y SJF pasaron correctamente.\n";
    return EXIT_SUCCESS;
}