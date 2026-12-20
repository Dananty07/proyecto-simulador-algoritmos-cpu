// UI/results_display.cpp — Tablas, diagrama de Gantt y comparacion en consola.

#include "UI/results_display.h"

#include <unistd.h>

#include <algorithm>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>

namespace UI {
namespace {

constexpr int kMaxLineWidth = 78;   // ancho maximo de una fila del Gantt
constexpr int kMaxBlockWidth = 24;  // ancho maximo de un bloque del Gantt
constexpr int kBarWidth = 30;       // ancho maximo de las barras comparativas

// ---------------------------------------------------------------- colores
// Los colores se desactivan si la salida no es una terminal (ej. al redirigir a un
// archivo) o si existe la variable de entorno NO_COLOR.
bool colorEnabled() {
    static const bool enabled = isatty(STDOUT_FILENO) != 0 && std::getenv("NO_COLOR") == nullptr;
    return enabled;
}

std::string paint(const std::string& text, const std::string& code) {
    if (!colorEnabled()) return text;
    return "\033[" + code + "m" + text + "\033[0m";
}

std::string bold(const std::string& t)  { return paint(t, "1"); }
std::string green(const std::string& t) { return paint(t, "1;32"); }
std::string cyan(const std::string& t)  { return paint(t, "1;36"); }

// Fondo distinto por proceso (paleta de 256 colores) con texto negro.
std::string blockColor(int pid, bool idle) {
    static const int palette[] = {74, 114, 179, 139, 167, 73, 142, 104, 175, 108, 180, 146};
    if (idle) return "48;5;240;97";
    const int n = static_cast<int>(sizeof(palette) / sizeof(palette[0]));
    return "48;5;" + std::to_string(palette[(pid - 1 + n * 1000) % n]) + ";30";
}

// ---------------------------------------------------------------- texto
// Longitud en caracteres (no en bytes) para alinear texto con acentos.
int textLen(const std::string& s) {
    int n = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) ++n;
    }
    return n;
}

std::string padRight(const std::string& s, int width) {
    return s + std::string(std::max(0, width - textLen(s)), ' ');
}

std::string padLeft(const std::string& s, int width) {
    return std::string(std::max(0, width - textLen(s)), ' ') + s;
}

std::string center(const std::string& s, int width) {
    const int space = std::max(0, width - textLen(s));
    return std::string(space / 2, ' ') + s + std::string(space - space / 2, ' ');
}

std::string repeat(const std::string& s, int n) {
    std::string out;
    for (int i = 0; i < n; ++i) out += s;
    return out;
}

std::string fixed(double value, int decimals) {
    std::ostringstream os;
    os << std::fixed << std::setprecision(decimals) << value;
    return os.str();
}

int digits(int n) { return static_cast<int>(std::to_string(n).size()); }

// ---------------------------------------------------------------- Gantt
struct Cell {
    int pid;
    int start;
    int end;
    bool idle;
    std::string label;
    int width = 0;
};

// Une bloques consecutivos del mismo proceso para dibujar el Gantt mas limpio.
std::vector<Cell> buildCells(const std::vector<GanttEntry>& gantt) {
    std::vector<Cell> cells;
    for (const auto& e : gantt) {
        if (e.duration() <= 0) continue;
        if (!cells.empty() && cells.back().pid == e.pid && cells.back().end == e.start) {
            cells.back().end = e.end;
            continue;
        }
        Cell c;
        c.pid = e.pid;
        c.start = e.start;
        c.end = e.end;
        c.idle = e.isIdle();
        c.label = c.idle ? "--" : "P" + std::to_string(e.pid);
        cells.push_back(c);
    }
    return cells;
}

}  // namespace

void printGantt(const std::vector<GanttEntry>& gantt, const std::string& title) {
    std::cout << "\n" << bold("  Diagrama de Gantt - " + title) << "\n";
    std::vector<Cell> cells = buildCells(gantt);
    if (cells.empty()) {
        std::cout << "  (sin ejecucion)\n";
        return;
    }

    const int timeDigits = digits(cells.back().end);
    for (auto& c : cells) {
        const int minWidth = std::max(static_cast<int>(c.label.size()) + 3, timeDigits + 2);
        c.width = std::max(minWidth, std::min(c.end - c.start, kMaxBlockWidth / 2) * 2);
    }

    std::size_t i = 0;
    while (i < cells.size()) {
        // Agrupa celdas en una fila sin pasarse del ancho maximo.
        std::size_t j = i;
        int rowWidth = 1;  // barra final
        while (j < cells.size() && (j == i || rowWidth + cells[j].width <= kMaxLineWidth)) {
            rowWidth += cells[j].width;
            ++j;
        }

        std::string blocks = "  ";
        std::string ticks = "  ";
        for (std::size_t k = i; k < j; ++k) {
            const Cell& c = cells[k];
            blocks += "|" + paint(center(c.label, c.width - 1), blockColor(c.pid, c.idle));
            ticks += padRight(std::to_string(c.start), c.width);
        }
        blocks += "|";
        ticks += std::to_string(cells[j - 1].end);

        std::cout << blocks << "\n" << ticks << "\n";
        i = j;
    }
}

// ---------------------------------------------------------------- tabla de metricas
void printMetricsTable(const SystemMetrics& m) {
    std::cout << "\n" << bold("  Metricas por proceso - " + m.algorithmName) << "\n";

    const int w[] = {5, 9, 8, 7, 6, 7, 5, 8, 7, 10};
    const char* heads[] = {"PID", "Proceso", "Llegada", "Rafaga", "Prior.", "Inicio",
                           "Fin",  "Retorno", "Espera",  "Respuesta"};
    std::string header = "  ";
    int total = 0;
    for (int k = 0; k < 10; ++k) {
        header += padLeft(heads[k], w[k]) + " ";
        total += w[k] + 1;
    }
    std::cout << cyan(header) << "\n  " << std::string(total, '-') << "\n";

    for (const auto& p : m.perProcess) {
        std::cout << "  " << padLeft(std::to_string(p.pid), w[0]) << " " << padLeft(p.name, w[1]) << " "
                  << padLeft(std::to_string(p.arrivalTime), w[2]) << " "
                  << padLeft(std::to_string(p.burstTime), w[3]) << " "
                  << padLeft(std::to_string(p.priority), w[4]) << " "
                  << padLeft(std::to_string(p.startTime), w[5]) << " "
                  << padLeft(std::to_string(p.completionTime), w[6]) << " "
                  << padLeft(std::to_string(p.turnaroundTime), w[7]) << " "
                  << padLeft(std::to_string(p.waitingTime), w[8]) << " "
                  << padLeft(std::to_string(p.responseTime), w[9]) << "\n";
    }

    std::cout << "  " << std::string(total, '-') << "\n";
    const int labelWidth = w[0] + w[1] + w[2] + w[3] + w[4] + w[5] + w[6] + 6;
    std::cout << "  " << bold(padLeft("Promedio", labelWidth)) << " "
              << bold(padLeft(fixed(m.avgTurnaroundTime, 2), w[7])) << " "
              << bold(padLeft(fixed(m.avgWaitingTime, 2), w[8])) << " "
              << bold(padLeft(fixed(m.avgResponseTime, 2), w[9])) << "\n";
}

void printSummary(const SystemMetrics& m) {
    std::cout << "\n" << bold("  Resumen del sistema") << "\n"
              << "    Tiempo total de simulacion : " << m.totalTime << "\n"
              << "    CPU ocupada / ociosa       : " << m.busyTime << " / " << m.idleTime << "\n"
              << "    Utilizacion de CPU         : " << fixed(m.cpuUtilization, 2) << " %\n"
              << "    Throughput                 : " << fixed(m.throughput, 4) << " procesos/unidad\n"
              << "    Cambios de contexto        : " << m.contextSwitches << "\n";
}

void printReport(const Scheduler& scheduler, const SystemMetrics& metrics) {
    printGantt(scheduler.gantt(), scheduler.name());
    printMetricsTable(metrics);
    printSummary(metrics);
}

// ---------------------------------------------------------------- comparacion
namespace {

void printBars(const std::string& title, const std::vector<SystemMetrics>& results,
               double (*value)(const SystemMetrics&), int nameWidth) {
    double maxValue = 0.0;
    for (const auto& r : results) maxValue = std::max(maxValue, value(r));

    std::cout << "\n  " << bold(title) << "\n";
    for (const auto& r : results) {
        const double v = value(r);
        int len = maxValue > 0.0 ? static_cast<int>(v / maxValue * kBarWidth + 0.5) : 0;
        if (v > 0.0 && len == 0) len = 1;
        std::cout << "  " << padRight(r.algorithmName, nameWidth) << " "
                  << cyan(repeat("\xE2\x96\x88", len)) << " " << fixed(v, 2) << "\n";
    }
}

}  // namespace

void printComparison(const std::vector<SystemMetrics>& results) {
    if (results.empty()) {
        std::cout << "  No hay resultados para comparar.\n";
        return;
    }

    int nameWidth = 9;
    for (const auto& r : results) nameWidth = std::max(nameWidth, textLen(r.algorithmName));
    const SystemMetrics& best = selectBestAlgorithm(results);

    std::cout << "\n" << bold("  Comparacion de algoritmos") << "\n";
    std::string header = "    " + padRight("Algoritmo", nameWidth) + padLeft("Espera", 9) + padLeft("Retorno", 9) +
                         padLeft("Respuesta", 11) + padLeft("CPU %", 9) + padLeft("Throughput", 12) +
                         padLeft("Ctx", 6);
    std::cout << cyan(header) << "\n  " << std::string(textLen(header) - 2, '-') << "\n";

    for (const auto& r : results) {
        const bool isBest = (&r == &best);
        std::string row = std::string(isBest ? "  * " : "    ") + padRight(r.algorithmName, nameWidth) +
                          padLeft(fixed(r.avgWaitingTime, 2), 9) + padLeft(fixed(r.avgTurnaroundTime, 2), 9) +
                          padLeft(fixed(r.avgResponseTime, 2), 11) + padLeft(fixed(r.cpuUtilization, 2), 9) +
                          padLeft(fixed(r.throughput, 4), 12) + padLeft(std::to_string(r.contextSwitches), 6);
        std::cout << (isBest ? green(row) : row) << "\n";
    }
    std::cout << "  (* = mejor segun el criterio)\n";

    printBars("Tiempo de espera promedio (menor es mejor)", results,
              [](const SystemMetrics& m) { return m.avgWaitingTime; }, nameWidth);
    printBars("Tiempo de retorno promedio (menor es mejor)", results,
              [](const SystemMetrics& m) { return m.avgTurnaroundTime; }, nameWidth);
    printBars("Tiempo de respuesta promedio (menor es mejor)", results,
              [](const SystemMetrics& m) { return m.avgResponseTime; }, nameWidth);

    double worstWaiting = 0.0;
    for (const auto& r : results) worstWaiting = std::max(worstWaiting, r.avgWaitingTime);

    std::cout << "\n" << bold("  Conclusion") << "\n"
              << "    Para este conjunto de procesos, el mejor algoritmo es " << green(best.algorithmName) << ",\n"
              << "    con espera promedio " << fixed(best.avgWaitingTime, 2) << " y retorno promedio "
              << fixed(best.avgTurnaroundTime, 2) << ".\n";
    if (worstWaiting > best.avgWaitingTime) {
        const double saving = (worstWaiting - best.avgWaitingTime) / worstWaiting * 100.0;
        std::cout << "    Reduce la espera promedio en " << fixed(saving, 1)
                  << " % respecto al peor algoritmo comparado.\n";
    }
    std::cout << "    Criterio: menor tiempo de espera promedio; desempate por menor retorno promedio.\n";
}

}  // namespace UI
