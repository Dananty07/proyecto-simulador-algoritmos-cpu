// Pruebas independientes de Prioridad y Round Robin (C++20).
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <vector>

#include "Core/algorithms/priority.h"
#include "Core/algorithms/round_robin.h"

namespace {

void check(bool cumple, const char* expresion, int linea) {
    if (!cumple) {
        std::cerr << "[FALLO] Línea " << linea << ": " << expresion << '\n';
        std::exit(EXIT_FAILURE);
    }
}

#define CHECK(expr) check((expr), #expr, __LINE__)

// Cada fila esperada contiene {PID, inicio, fin}. La segunda ejecución comprueba
// que run() reinicia el reloj, el Gantt, la cola de listos y los PCB.
void verificar(Scheduler& plan, const std::vector<Process>& lote,
               const std::vector<GanttEntry>& esperado) {
    for (int intento = 1; intento <= 2; ++intento) {
        plan.run();
        const auto& real = plan.gantt();
        CHECK(real.size() == esperado.size());
        for (std::size_t i = 0; i < esperado.size(); ++i) {
            const auto& a = real[i];
            const auto& b = esperado[i];
            if (a.pid != b.pid || a.start != b.start || a.end != b.end) {
                std::cerr << "[FALLO] " << plan.name() << ", ejecución " << intento
                          << ", bloque " << i << ": se esperaba P" << b.pid
                          << " [" << b.start << ", " << b.end << "), se obtuvo P"
                          << a.pid << " [" << a.start << ", " << a.end << ")\n";
                std::exit(EXIT_FAILURE);
            }
        }
        CHECK(plan.totalTime() == esperado.back().end);
        CHECK(plan.processes().size() == lote.size());

        // Usar el Gantt de referencia para comprobar el primer despacho y
        // la terminación de cada proceso, incluso si tuvo varias interrupciones.
        for (const auto& original : lote) {
            int inicio = -1, fin = -1, cpu = 0;
            for (const auto& bloque : esperado) {
                if (bloque.pid != original.pid) continue;
                if (inicio == -1) inicio = bloque.start;
                fin = bloque.end;
                cpu += bloque.duration();
            }
            const Process* p = plan.findProcess(original.pid);
            CHECK(p != nullptr);
            CHECK(p->name == original.name);
            CHECK(p->arrivalTime == original.arrivalTime);
            CHECK(p->priority == original.priority);
            CHECK(p->burstTime == original.burstTime && cpu == original.burstTime);
            CHECK(p->startTime == inicio && p->completionTime == fin);
            CHECK(p->state == ProcessState::Terminated && p->remainingTime == 0);
        }
    }
}

void testConjunto1Basicos() {
    const std::vector<Process> lote = {
        {1, 0, 8, 3}, {2, 1, 4, 1}, {3, 2, 9, 4}, {4, 3, 5, 2}
    };

    Priority sinDesalojo(lote, false);
    verificar(sinDesalojo, lote, {{1, 0, 8}, {2, 8, 12}, {4, 12, 17}, {3, 17, 26}});

    Priority conDesalojo(lote);
    verificar(conDesalojo, lote, {
        {1, 0, 1}, {2, 1, 5}, {4, 5, 10}, {1, 10, 17}, {3, 17, 26}
    });
    CHECK(conDesalojo.contextSwitches() == 4);

    // P2 y P3 llegan durante el turno de P1. P4 llega justo al vencer el
    // quantum (t = 3). Los tres quedan en la cola antes de reencolar a P1.
    RoundRobin rr(lote, 3);
    verificar(rr, lote, {
        {1, 0, 3}, {2, 3, 6}, {3, 6, 9}, {4, 9, 12}, {1, 12, 15},
        {2, 15, 16}, {3, 16, 19}, {4, 19, 21}, {1, 21, 23}, {3, 23, 26}
    });
    CHECK(rr.contextSwitches() == 9);
}

void testConjunto2Variados() {
    const std::vector<Process> lote = {
        {1, 0, 10, 2}, {2, 2, 3, 1}, {3, 4, 6, 3}, {4, 6, 1, 1}, {5, 8, 4, 2}
    };

    Priority sinDesalojo(lote, false);
    verificar(sinDesalojo, lote, {
        {1, 0, 10}, {2, 10, 13}, {4, 13, 14}, {5, 14, 18}, {3, 18, 24}
    });

    // P1 sufre dos desalojos. P5 tiene su misma prioridad y debe esperar.
    Priority conDesalojo(lote);
    verificar(conDesalojo, lote, {
        {1, 0, 2}, {2, 2, 5}, {1, 5, 6}, {4, 6, 7},
        {1, 7, 14}, {5, 14, 18}, {3, 18, 24}
    });

    // En t = 4, P1 ya esperaba. P3 entra detrás de P1 y delante de P2.
    RoundRobin rr(lote, 2);
    verificar(rr, lote, {
        {1, 0, 2}, {2, 2, 4}, {1, 4, 6}, {3, 6, 8}, {2, 8, 9}, {4, 9, 10},
        {1, 10, 12}, {5, 12, 14}, {3, 14, 16}, {1, 16, 18}, {5, 18, 20},
        {3, 20, 22}, {1, 22, 24}
    });
}

void testConjunto3Personal() {
    // Mismo caso personal que las pruebas de FCFS y SJF del equipo.
    constexpr int idle = GanttEntry::kIdlePid;
    const std::vector<Process> lote = {
        {5, 20, 2, 1}, {3, 4, 3, 3}, {2, 2, 3, 1}, {4, 5, 3, 2}, {1, 2, 5, 2}
    };
    for (bool apropiativo : {false, true}) {
        Priority plan(lote, apropiativo);
        verificar(plan, lote, {
            {idle, 0, 2}, {2, 2, 5}, {1, 5, 10}, {4, 10, 13}, {3, 13, 16},
            {idle, 16, 20}, {5, 20, 22}
        });
    }
    RoundRobin rr(lote, 2);
    verificar(rr, lote, {
        {idle, 0, 2}, {1, 2, 4}, {2, 4, 6}, {3, 6, 8}, {1, 8, 10},
        {4, 10, 12}, {2, 12, 13}, {3, 13, 14}, {1, 14, 15}, {4, 15, 16},
        {idle, 16, 20}, {5, 20, 22}
    });
}

void testHuecosYEmpates() {
    constexpr int idle = GanttEntry::kIdlePid;
    const std::vector<Process> lote = {
        {9, 2, 5, 2}, {2, 11, 1, 1}, {1, 3, 1, 2}, {8, 2, 2, 2}, {0, 11, 1, 3}
    };

    // P8 gana a P9 por PID. Aunque P1 tiene menor PID, llegó después.
    // Tras el segundo hueco, Prioridad elige P2 y Round Robin elige P0.
    for (bool apropiativo : {false, true}) {
        Priority prioridad(lote, apropiativo);
        verificar(prioridad, lote, {
            {idle, 0, 2}, {8, 2, 4}, {9, 4, 9}, {1, 9, 10},
            {idle, 10, 11}, {2, 11, 12}, {0, 12, 13}
        });
    }
    RoundRobin rr(lote, 2);
    verificar(rr, lote, {
        {idle, 0, 2}, {8, 2, 4}, {9, 4, 6}, {1, 6, 7}, {9, 7, 10},
        {idle, 10, 11}, {0, 11, 12}, {2, 12, 13}
    });
}

void testLlegadasSimultaneasDuranteUnTurno() {
    const std::vector<Process> lote = {
        {7, 0, 8, 3}, {5, 5, 1, 1}, {3, 5, 2, 2}, {4, 5, 1, 1}
    };
    // Al llegar el grupo se decide entre todos los candidatos disponibles.
    Priority prioridad(lote, true);
    verificar(prioridad, lote, {
        {7, 0, 5}, {4, 5, 6}, {5, 6, 7}, {3, 7, 9}, {7, 9, 12}
    });
    // Aunque el Gantt fusiona tres turnos, el tercero vence en t = 6.
    RoundRobin rr(lote, 2);
    verificar(rr, lote, {
        {7, 0, 6}, {3, 6, 8}, {4, 8, 9}, {5, 9, 10}, {7, 10, 12}
    });
}

template <typename Accion>
bool lanzaArgumentoInvalido(Accion accion) {
    try {
        accion();
    } catch (const std::invalid_argument&) {
        return true;
    }
    return false;
}

void testCambioYValidacionDelQuantum() {
    const std::vector<Process> lote = {{2, 0, 2, 1}, {1, 0, 3, 3}};
    RoundRobin rr(lote, 1);
    CHECK(rr.quantum() == 1);
    verificar(rr, lote, {{1, 0, 1}, {2, 1, 2}, {1, 2, 3}, {2, 3, 4}, {1, 4, 5}});

    rr.setQuantum(10);
    CHECK(rr.quantum() == 10);
    for (int q : {0, -1}) {
        CHECK(lanzaArgumentoInvalido([&] { RoundRobin invalido(lote, q); }));
        CHECK(lanzaArgumentoInvalido([&] { rr.setQuantum(q); }));
        CHECK(rr.quantum() == 10);
    }
    verificar(rr, lote, {{1, 0, 3}, {2, 3, 5}});
}

void testLecturaDelQuantum() {
    CHECK(RoundRobin::parseQuantum("1") == 1);
    CHECK(RoundRobin::parseQuantum("20") == 20);
    for (const char* dato : {"", "0", "-1", "2.5", "3ms", "uno", "99999999999999999"}) {
        CHECK(lanzaArgumentoInvalido([&] { RoundRobin::parseQuantum(dato); }));
    }
}

void testProcesoUnico() {
    // Un PID que conserva la CPU durante varios turnos produce un solo bloque.
    const std::vector<Process> lote = {{7, 0, 7, 0, "Editor"}};
    RoundRobin rr(lote, 2);
    verificar(rr, lote, {{7, 0, 7}});
    CHECK(rr.contextSwitches() == 0);
}

}  // namespace

int main() {
    testConjunto1Basicos();
    testConjunto2Variados();
    testConjunto3Personal();
    testHuecosYEmpates();
    testLlegadasSimultaneasDuranteUnTurno();
    testCambioYValidacionDelQuantum();
    testLecturaDelQuantum();
    testProcesoUnico();
    std::cout << "[OK] Pruebas de Prioridad y Round Robin superadas.\n";
    return EXIT_SUCCESS;
}
