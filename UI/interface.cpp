/**
 * @file UI/interface.cpp
 * @brief Interfaz de consola: menú, configuración, gestión de procesos y exportación.
 */

#include "UI/interface.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdint>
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
#include "Utils/file_handler.h"
#include "Utils/process_generator.h"

namespace UI {
namespace {

constexpr int kMaxProcesses = 30;
constexpr int kMaxTime      = 1000;
constexpr int kMaxPriority  = 99;
constexpr int kMaxQuantum   = 100;

struct LastSimReport {
    bool valid = false;
    SystemMetrics metrics;
    std::vector<GanttEntry> gantt;
};

struct LastCompareReport {
    bool valid = false;
    std::vector<SystemMetrics> results;
    SystemMetrics best;
};

struct AppConfig {
    std::vector<Process> processes;
    int quantum = 4;
    bool priorityPreemptive = true;
    LastSimReport lastSim;
    LastCompareReport lastCompare;
};

struct InputClosed {};

void invalidateReports(AppConfig& cfg) {
    cfg.lastSim.valid = false;
    cfg.lastSim.gantt.clear();
    cfg.lastCompare.valid = false;
    cfg.lastCompare.results.clear();
}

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

std::optional<int> parseInt(const std::string& text) {
    if (text.empty()) return std::nullopt;
    int value = 0;
    const char* end = text.data() + text.size();
    const auto [ptr, ec] = std::from_chars(text.data(), end, value);
    if (ec != std::errc{} || ptr != end) return std::nullopt;
    return value;
}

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
        invalidateReports(cfg);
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
        invalidateReports(cfg);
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
        invalidateReports(cfg);
        std::cout << "  Proceso eliminado.\n";
    }
}

void loadPreset(AppConfig& cfg) {
    std::cout << "  1) Conjunto 1: Procesos basicos (4 procesos)\n"
              << "  2) Conjunto 2: Procesos variados (5 procesos)\n"
              << "  3) Conjunto 3: Caso personal (4 procesos)\n";
    const int n = askInt("  Conjunto a cargar", 1, 3);
    if (!cfg.processes.empty() &&
        !askYesNo("  Esto reemplaza los procesos actuales. Continuar?", false)) return;

    if (n == 1) cfg.processes = Utils::ProcessGenerator::presetBasic();
    else if (n == 2) cfg.processes = Utils::ProcessGenerator::presetVaried();
    else cfg.processes = Utils::ProcessGenerator::presetPersonal();

    invalidateReports(cfg);
    std::cout << "  Conjunto " << n << " cargado.\n";
    printProcessTable(cfg.processes);
}

void loadFromFile(AppConfig& cfg) {
    const std::string path = readLine("  Ruta del archivo (.csv o .txt): ");
    if (path.empty()) {
        std::cout << "  Operacion cancelada.\n";
        return;
    }
    const auto loaded = Utils::FileHandler::loadProcessesFromFile(path);
    if (!loaded.success || loaded.processes.empty()) {
        std::cout << "  Error: "
                  << (loaded.errorMessage.empty() ? "archivo sin procesos validos" : loaded.errorMessage)
                  << "\n";
        return;
    }
    if (static_cast<int>(loaded.processes.size()) > kMaxProcesses) {
        std::cout << "  Aviso: se truncara a " << kMaxProcesses << " procesos.\n";
    }
    if (!cfg.processes.empty() &&
        !askYesNo("  Esto reemplaza los procesos actuales. Continuar?", false)) return;

    cfg.processes.assign(
        loaded.processes.begin(),
        loaded.processes.begin() + std::min(static_cast<int>(loaded.processes.size()), kMaxProcesses));
    invalidateReports(cfg);
    std::cout << "  Cargados " << cfg.processes.size() << " procesos.\n";
    for (const auto& w : loaded.warnings) {
        std::cout << "  [Aviso] " << w << "\n";
    }
    printProcessTable(cfg.processes);
}

void generateRandom(AppConfig& cfg) {
    Utils::ProcessGenerator::GenerationParams params;
    params.count = askInt("  Cantidad de procesos", 1, kMaxProcesses);
    params.minArrival = askInt("  Llegada minima", 0, kMaxTime);
    params.maxArrival = askInt("  Llegada maxima", params.minArrival, kMaxTime);
    params.minBurst = askInt("  Rafaga minima", 1, kMaxTime);
    params.maxBurst = askInt("  Rafaga maxima", params.minBurst, kMaxTime);
    params.minPriority = askInt("  Prioridad minima", 0, kMaxPriority);
    params.maxPriority = askInt("  Prioridad maxima", params.minPriority, kMaxPriority);
    const int seedInput = askInt("  Semilla (0 = aleatoria)", 0, 1000000, 0);
    params.seed = static_cast<std::uint32_t>(seedInput);
    params.ensureArrivalAtZero = askYesNo("  Forzar llegada 0 en P1?", true);

    if (!cfg.processes.empty() &&
        !askYesNo("  Esto reemplaza los procesos actuales. Continuar?", false)) return;

    cfg.processes = Utils::ProcessGenerator::generateRandomBatch(params);
    invalidateReports(cfg);
    printProcessTable(cfg.processes);
}

void saveProcesses(const AppConfig& cfg) {
    if (cfg.processes.empty()) {
        std::cout << "  No hay procesos para guardar.\n";
        return;
    }
    const std::string path = readLine("  Ruta destino (.csv o .txt): ");
    if (path.empty()) return;
    std::string err;
    if (Utils::FileHandler::saveProcessesToFile(path, cfg.processes, err)) {
        std::cout << "  Procesos guardados en " << path << "\n";
    } else {
        std::cout << "  Error: " << err << "\n";
    }
}

void exportMenu(const AppConfig& cfg) {
    std::cout << "\n=== EXPORTAR REPORTES ===\n"
              << " 1) Exportar ultima simulacion (CSV/TXT)\n"
              << " 2) Exportar ultima comparacion (CSV/TXT)\n"
              << " 0) Volver\n";
    const int op = askInt("Opcion", 0, 2);
    if (op == 0) return;

    if (op == 1) {
        if (!cfg.lastSim.valid) {
            std::cout << "  Ejecuta primero una simulacion individual.\n";
            return;
        }
        const std::string path = readLine("  Ruta destino (.csv o .txt): ");
        if (path.empty()) return;
        std::string err;
        if (Utils::FileHandler::exportSimulationReport(path, cfg.lastSim.metrics, cfg.lastSim.gantt, err)) {
            std::cout << "  Reporte guardado en " << path << "\n";
        } else {
            std::cout << "  Error: " << err << "\n";
        }
    } else {
        if (!cfg.lastCompare.valid) {
            std::cout << "  Ejecuta primero la comparacion de los 4 algoritmos.\n";
            return;
        }
        const std::string path = readLine("  Ruta destino (.csv o .txt): ");
        if (path.empty()) return;
        std::string err;
        if (Utils::FileHandler::exportComparisonReport(path, cfg.lastCompare.results, cfg.lastCompare.best, err)) {
            std::cout << "  Reporte comparativo guardado en " << path << "\n";
        } else {
            std::cout << "  Error: " << err << "\n";
        }
    }
}

void manageProcesses(AppConfig& cfg) {
    while (true) {
        std::cout << "\n=== GESTION DE PROCESOS ===\n"
                  << " 1) Ver procesos\n"
                  << " 2) Agregar proceso\n"
                  << " 3) Editar proceso\n"
                  << " 4) Eliminar proceso\n"
                  << " 5) Cargar conjunto de prueba (1, 2 o 3)\n"
                  << " 6) Cargar desde archivo (.csv / .txt)\n"
                  << " 7) Generar lote aleatorio\n"
                  << " 8) Guardar procesos a archivo\n"
                  << " 9) Vaciar lista\n"
                  << " 0) Volver\n";
        switch (askInt("Opcion", 0, 9)) {
            case 1: printProcessTable(cfg.processes); break;
            case 2: addProcess(cfg); break;
            case 3: editProcess(cfg); break;
            case 4: deleteProcess(cfg); break;
            case 5: loadPreset(cfg); break;
            case 6: loadFromFile(cfg); break;
            case 7: generateRandom(cfg); break;
            case 8: saveProcesses(cfg); break;
            case 9:
                if (askYesNo("  Vaciar todos los procesos?", false)) {
                    cfg.processes.clear();
                    invalidateReports(cfg);
                }
                break;
            case 0: return;
        }
    }
}

void configureParameters(AppConfig& cfg) {
    std::cout << "\n=== PARAMETROS ===\n";
    cfg.quantum = askInt("Quantum para Round Robin", 1, kMaxQuantum, cfg.quantum);
    cfg.priorityPreemptive = askYesNo("Prioridades con desalojo (apropiativo)?", cfg.priorityPreemptive);
    invalidateReports(cfg);
    std::cout << "  Quantum = " << cfg.quantum << ", prioridades "
              << (cfg.priorityPreemptive ? "con" : "sin") << " desalojo.\n";
}

void showStatus(const AppConfig& cfg) {
    std::cout << "\n  Procesos cargados: " << cfg.processes.size()
              << " | Quantum: " << cfg.quantum
              << " | Prioridades: " << (cfg.priorityPreemptive ? "con desalojo" : "sin desalojo")
              << "\n";
}

std::unique_ptr<Scheduler> makeScheduler(int algo, const AppConfig& cfg) {
    switch (algo) {
        case 1: return std::make_unique<FCFS>(cfg.processes);
        case 2: return std::make_unique<SJF>(cfg.processes);
        case 3: return std::make_unique<RoundRobin>(cfg.processes, cfg.quantum);
        case 4: return std::make_unique<Priority>(cfg.processes, cfg.priorityPreemptive);
        default: return nullptr;
    }
}

void runSingleAlgorithm(AppConfig& cfg) {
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
        cfg.lastSim.valid = true;
        cfg.lastSim.metrics = metrics;
        cfg.lastSim.gantt = scheduler->gantt();
        printReport(*scheduler, metrics);
    } catch (const std::exception& e) {
        std::cout << "  Error al ejecutar la simulacion: " << e.what() << "\n";
    }
}

void compareAllAlgorithms(AppConfig& cfg) {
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
    if (!results.empty()) {
        cfg.lastCompare.valid = true;
        cfg.lastCompare.results = results;
        cfg.lastCompare.best = selectBestAlgorithm(results);
    }
    printComparison(results);
}

}  // namespace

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
                      << " 5) Exportar ultimo reporte (CSV/TXT)\n"
                      << " 0) Salir\n";
            switch (askInt("Opcion", 0, 5)) {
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
                case 5: exportMenu(cfg); break;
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