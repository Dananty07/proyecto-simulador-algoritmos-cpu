// UI/interface.cpp — Interfaz de consola: menú, configuración y gestión de procesos.
// Toda entrada del usuario se lee como texto y se valida antes de usarse,
// para que ningún dato inválido pueda detener el programa.

#include "UI/interface.h"

#include <algorithm>
#include <charconv>
#include <exception>
#include <iomanip>
#include <iostream>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "Core/algorithms/fcfs.h"
#include "Core/algorithms/priority.h"
#include "Core/algorithms/round_robin.h"
#include "Core/algorithms/sjf.h"
#include "Core/metrics.h"
#include "Core/process.h"
#include "UI/results_display.h"

namespace UI {
namespace {

// ---------------------------------------------------------------- límites
constexpr int kMaxProcesses = 30;
constexpr int kMaxTime      = 1000;  // llegada y ráfaga máximas
constexpr int kMaxPriority  = 99;
constexpr int kMaxQuantum   = 100;

// ---------------------------------------------------------------- estado
struct AppConfig {
    std::vector<Process> processes;
    int  quantum = 4;
    bool priorityPreemptive = true;
};

// Se lanza cuando la entrada se cierra (Ctrl+D / fin de archivo).
struct InputClosed {};

// ---------------------------------------------------------------- entrada
std::string trim(const std::string& s) {
    const auto first = s.find_first_not_of(" \t\r\n");
    if (first == std::string::npos) return "";
    const auto last = s.find_last_not_of(" \t\r\n");
    return s.substr(first, last - first + 1);
}

std::string readLine(const std::string& prompt) {
    std::cout << prompt << std::flush;
    std::string line;
    if (!std::getline(std::cin, line)) throw InputClosed{};
    return trim(line);
}

// Entero estricto: sin letras, sin decimales, sin texto extra.
std::optional<int> parseInt(const std::string& text) {
    if (text.empty()) return std::nullopt;
    int value = 0;
    const char* end = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(text.data(), end, value);
    if (ec != std::errc{} || ptr != end) return std::nullopt;
    return value;
}

// Pide un entero en [min, max]. Si hay 'current', Enter lo conserva.
int askInt(const std::string& label, int min, int max,
           std::optional<int> current = std::nullopt) {
    std::string prompt = label + " (" + std::to_string(min) + "-" + std::to_string(max) + ")";
    if (current) prompt += " [actual: " + std::to_string(*current) + "]";
    prompt += ": ";

    while (true) {
        const std::string text = readLine(prompt);
        if (text.empty() && current) return *current;
        const auto value = parseInt(text);
        if (!value) {
            std::cout << "  Error: escriba un numero entero (sin letras ni decimales).\n";
        } else if (*value < min || *value > max) {
            std::cout << "  Error: el valor debe estar entre " << min << " y " << max << ".\n";
        } else {
            return *value;
        }
    }
}

bool askYesNo(const std::string& label, bool defaultValue) {
    const std::string prompt = label + (defaultValue ? " [S/n]: " : " [s/N]: ");
    while (true) {
        std::string text = readLine(prompt);
        std::transform(text.begin(), text.end(), text.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (text.empty()) return defaultValue;
        if (text == "s" || text == "si") return true;
        if (text == "n" || text == "no") return false;
        std::cout << "  Error: responda con 's' o 'n'.\n";
    }
}

// ---------------------------------------------------------------- procesos
int nextPid(const std::vector<Process>& v) {
    int maxPid = 0;
    for (const auto& p : v) maxPid = std::max(maxPid, p.pid);
    return maxPid + 1;
}

int indexOfPid(const std::vector<Process>& v, int pid) {
    for (std::size_t i = 0; i < v.size(); ++i)
        if (v[i].pid == pid) return static_cast<int>(i);
    return -1;
}

void printProcessTable(const std::vector<Process>& v) {
    if (v.empty()) {
        std::cout << "  (no hay procesos cargados)\n";
        return;
    }
    std::cout << "\n  " << std::left << std::setw(6) << "PID" << std::setw(10) << "Nombre"
              << std::setw(10) << "Llegada" << std::setw(10) << "Rafaga" << "Prioridad\n";
    std::cout << "  " << std::string(46, '-') << "\n";
    for (const auto& p : v) {
        std::cout << "  " << std::left << std::setw(6) << p.pid << std::setw(10) << p.name
                  << std::setw(10) << p.arrivalTime << std::setw(10) << p.burstTime
                  << p.priority << "\n";
    }
    std::cout << "\n";
}

// Crea el proceso capturando los errores de validación del Core.
std::optional<Process> tryMakeProcess(int pid, int arrival, int burst, int prio) {
    try {
        return Process(pid, arrival, burst, prio, "P" + std::to_string(pid));
    } catch (const std::exception& e) {
        std::cout << "  Error: proceso invalido (" << e.what() << ").\n";
        return std::nullopt;
    }
}

void addProcess(AppConfig& cfg) {
    if (static_cast<int>(cfg.processes.size()) >= kMaxProcesses) {
        std::cout << "  Error: maximo de " << kMaxProcesses << " procesos alcanzado.\n";
        return;
    }
    const int pid = nextPid(cfg.processes);
    std::cout << "\n  Nuevo proceso P" << pid << "\n";
    const int arrival = askInt("  Tiempo de llegada", 0, kMaxTime);
    const int burst   = askInt("  Rafaga de CPU", 1, kMaxTime);
    const int prio    = askInt("  Prioridad (menor numero = mayor prioridad)", 0, kMaxPriority);
    if (auto p = tryMakeProcess(pid, arrival, burst, prio)) {
        cfg.processes.push_back(*p);
        std::cout << "  Proceso P" << pid << " agregado.\n";
    }
}

void editProcess(AppConfig& cfg) {
    if (cfg.processes.empty()) { std::cout << "  No hay procesos para editar.\n"; return; }
    printProcessTable(cfg.processes);
    const int pid = askInt("  PID a editar", 1, 1000000);
    const int idx = indexOfPid(cfg.processes, pid);
    if (idx < 0) { std::cout << "  Error: no existe el proceso con PID " << pid << ".\n"; return; }

    const Process old = cfg.processes[idx];
    std::cout << "  (Enter conserva el valor actual)\n";
    const int arrival = askInt("  Tiempo de llegada", 0, kMaxTime, old.arrivalTime);
    const int burst   = askInt("  Rafaga de CPU", 1, kMaxTime, old.burstTime);
    const int prio    = askInt("  Prioridad", 0, kMaxPriority, old.priority);
    if (auto p = tryMakeProcess(pid, arrival, burst, prio)) {
        cfg.processes[idx] = *p;
        std::cout << "  Proceso P" << pid << " actualizado.\n";
    }
}

void deleteProcess(AppConfig& cfg) {
    if (cfg.processes.empty()) { std::cout << "  No hay procesos para eliminar.\n"; return; }
    printProcessTable(cfg.processes);
    const int pid = askInt("  PID a eliminar", 1, 1000000);
    const int idx = indexOfPid(cfg.processes, pid);
    if (idx < 0) { std::cout << "  Error: no existe el proceso con PID " << pid << ".\n"; return; }
    if (askYesNo("  Confirma eliminar P" + std::to_string(pid) + "?", false)) {
        cfg.processes.erase(cfg.processes.begin() + idx);
        std::cout << "  Proceso eliminado.\n";
    }
}

// Conjuntos obligatorios del enunciado (seccion 5.1).
std::vector<Process> presetSet(int n) {
    struct Row { int arrival, burst, prio; };
    std::vector<Row> rows;
    if (n == 1) rows = {{0, 8, 3}, {1, 4, 1}, {2, 9, 4}, {3, 5, 2}};
    if (n == 2) rows = {{0, 10, 2}, {2, 3, 1}, {4, 6, 3}, {6, 1, 1}, {8, 4, 2}};
    std::vector<Process> out;
    for (std::size_t i = 0; i < rows.size(); ++i) {
        const int pid = static_cast<int>(i) + 1;
        out.emplace_back(pid, rows[i].arrival, rows[i].burst, rows[i].prio, "P" + std::to_string(pid));
    }
    return out;
}

void loadPreset(AppConfig& cfg) {
    std::cout << "  1) Conjunto 1: Procesos basicos (4 procesos)\n"
              << "  2) Conjunto 2: Procesos variados (5 procesos)\n";
    const int n = askInt("  Conjunto a cargar", 1, 2);
    if (!cfg.processes.empty() &&
        !askYesNo("  Esto reemplaza los procesos actuales. Continuar?", false)) return;
    cfg.processes = presetSet(n);
    std::cout << "  Conjunto " << n << " cargado.\n";
    printProcessTable(cfg.processes);
}

void manageProcesses(AppConfig& cfg) {
    while (true) {
        std::cout << "\n=== GESTION DE PROCESOS ===\n"
                  << " 1) Ver procesos\n"
                  << " 2) Agregar proceso\n"
                  << " 3) Editar proceso\n"
                  << " 4) Eliminar proceso\n"
                  << " 5) Cargar conjunto de prueba\n"
                  << " 6) Vaciar lista\n"
                  << " 0) Volver\n";
        switch (askInt("Opcion", 0, 6)) {
            case 1: printProcessTable(cfg.processes); break;
            case 2: addProcess(cfg); break;
            case 3: editProcess(cfg); break;
            case 4: deleteProcess(cfg); break;
            case 5: loadPreset(cfg); break;
            case 6:
                if (askYesNo("  Vaciar todos los procesos?", false)) cfg.processes.clear();
                break;
            case 0: return;
        }
    }
}

// ---------------------------------------------------------------- parametros
void configureParameters(AppConfig& cfg) {
    std::cout << "\n=== PARAMETROS ===\n";
    cfg.quantum = askInt("Quantum para Round Robin", 1, kMaxQuantum, cfg.quantum);
    cfg.priorityPreemptive = askYesNo("Prioridades con desalojo (apropiativo)?", cfg.priorityPreemptive);
    std::cout << "  Quantum = " << cfg.quantum << ", prioridades "
              << (cfg.priorityPreemptive ? "con" : "sin") << " desalojo.\n";
}

void showStatus(const AppConfig& cfg) {
    std::cout << "\n  Procesos cargados: " << cfg.processes.size()
              << " | Quantum: " << cfg.quantum
              << " | Prioridades: " << (cfg.priorityPreemptive ? "con desalojo" : "sin desalojo")
              << "\n";
}

// ---------------------------------------------------------------- simulacion
std::unique_ptr<Scheduler> makeScheduler(int algo, const AppConfig& cfg) {
    switch (algo) {
        case 1: return std::make_unique<FCFS>(cfg.processes);
        case 2: return std::make_unique<SJF>(cfg.processes);
        case 3: return std::make_unique<RoundRobin>(cfg.processes, cfg.quantum);
        case 4: return std::make_unique<Priority>(cfg.processes, cfg.priorityPreemptive);
        default: return nullptr;
    }
}

void runSingleAlgorithm(const AppConfig& cfg) {
    std::cout << "\n=== SELECCIONAR ALGORITMO ===\n"
              << " 1) FCFS\n"
              << " 2) SJF (No apropiativo)\n"
              << " 3) Round Robin (quantum = " << cfg.quantum << ")\n"
              << " 4) Prioridades (" << (cfg.priorityPreemptive ? "con" : "sin") << " desalojo)\n"
              << " 0) Volver\n";
    const int choice = askInt("Algoritmo", 0, 4);
    if (choice == 0) return;

    try {
        auto scheduler = makeScheduler(choice, cfg);
        scheduler->run();
        const SystemMetrics metrics = calculateMetrics(*scheduler);
        printReport(*scheduler, metrics);
    } catch (const std::exception& e) {
        std::cout << "  Error al ejecutar la simulacion: " << e.what() << "\n";
    }
}

void compareAllAlgorithms(const AppConfig& cfg) {
    std::vector<SystemMetrics> results;
    for (int algo = 1; algo <= 4; ++algo) {
        try {
            auto scheduler = makeScheduler(algo, cfg);
            scheduler->run();
            results.push_back(calculateMetrics(*scheduler));
        } catch (const std::exception& e) {
            std::cout << "  Error en algoritmo #" << algo << ": " << e.what() << "\n";
        }
    }
    printComparison(results);
}

}  // namespace

// ---------------------------------------------------------------- menu principal
int runApplication() {
    AppConfig cfg;
    std::cout << "==============================================\n"
              << "   SIMULADOR DE PLANIFICACION DE CPU\n"
              << "==============================================\n";
    try {
        while (true) {
            showStatus(cfg);
            std::cout << "\n=== MENU PRINCIPAL ===\n"
                      << " 1) Gestionar procesos\n"
                      << " 2) Configurar parametros (quantum, prioridades)\n"
                      << " 3) Ejecutar un algoritmo\n"
                      << " 4) Comparar todos los algoritmos\n"
                      << " 0) Salir\n";
            switch (askInt("Opcion", 0, 4)) {
                case 1: manageProcesses(cfg); break;
                case 2: configureParameters(cfg); break;
                case 3:
                    if (cfg.processes.empty()) {
                        std::cout << "  Error: cargue al menos un proceso antes de simular.\n";
                    } else {
                        runSingleAlgorithm(cfg);
                    }
                    break;
                case 4:
                    if (cfg.processes.empty()) {
                        std::cout << "  Error: cargue al menos un proceso antes de simular.\n";
                    } else {
                        compareAllAlgorithms(cfg);
                    }
                    break;
                case 0:
                    std::cout << "\nHasta luego.\n";
                    return 0;
            }
        }
    } catch (const InputClosed&) {
        std::cout << "\nEntrada cerrada. Saliendo.\n";
    }
    return 0;
}

}  // namespace UI