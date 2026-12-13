#include "Core/scheduler.h"

#include <iostream>
#include <stdexcept>

static int failures = 0;
#define CHECK(cond)                                                              \
    do {                                                                         \
        if (!(cond)) {                                                           \
            std::cerr << "FALLO: " #cond " (línea " << __LINE__ << ")\n";        \
            ++failures;                                                          \
        }                                                                        \
    } while (0)

class TestFifo : public Scheduler {
public:
    using Scheduler::Scheduler;
    std::string name() const override { return "FIFO de prueba"; }

protected:
    void schedule() override {
        while (!allFinished()) {
            auto ready = readyProcesses();
            if (ready.empty()) {
                advanceIdleTo(nextArrivalTime());
                continue;
            }
            execute(*ready.front(), ready.front()->remainingTime);
        }
    }
};

int main() {
    // P1 llega en 0 (ráfaga 5), P2 en 1 (3), P3 en 10 (2) -> hay un hueco 8..10
    TestFifo s({Process(1, 0, 5), Process(2, 1, 3), Process(3, 10, 2)});
    s.run();

    const auto& g = s.gantt();
    CHECK(g.size() == 4);
    CHECK(g[0].pid == 1 && g[0].start == 0  && g[0].end == 5);
    CHECK(g[1].pid == 2 && g[1].start == 5  && g[1].end == 8);
    CHECK(g[2].isIdle() && g[2].start == 8  && g[2].end == 10);
    CHECK(g[3].pid == 3 && g[3].start == 10 && g[3].end == 12);
    CHECK(s.totalTime() == 12);
    CHECK(s.contextSwitches() == 2);

    const Process* p2 = s.findProcess(2);
    CHECK(p2 && p2->startTime == 5 && p2->completionTime == 8);

    // Se puede repetir la simulación
    s.run();
    CHECK(s.gantt().size() == 4);

    // Validaciones del PCB
    bool threw = false;
    try { Process(1, 0, 0); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);

    threw = false;
    try { Process(1, -3, 4); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);

    // PIDs repetidos
    threw = false;
    try { TestFifo d({Process(1, 0, 1), Process(1, 2, 1)}); } catch (const std::invalid_argument&) { threw = true; }
    CHECK(threw);

    if (failures == 0) std::cout << "test_core: todas las pruebas pasaron\n";
    return failures == 0 ? 0 : 1;
}