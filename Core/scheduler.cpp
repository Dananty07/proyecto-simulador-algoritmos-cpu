/**
 * @file Core/scheduler.cpp
 * @brief Clase base Scheduler: reloj discreto, Gantt, llegadas y cambios de contexto.
 */

 #include "Core/scheduler.h"

#include <algorithm>
#include <set>
#include <stdexcept>
#include <utility>

Scheduler::Scheduler(std::vector<Process> processes) : processes_(std::move(processes)) {
    if (processes_.empty())
        throw std::invalid_argument("No hay procesos para simular");

    std::set<int> pids;
    for (const auto& p : processes_)
        if (!pids.insert(p.pid).second)
            throw std::invalid_argument("PID repetido: " + std::to_string(p.pid));

    std::stable_sort(processes_.begin(), processes_.end(),
                     [](const Process& a, const Process& b) {
                         if (a.arrivalTime != b.arrivalTime) return a.arrivalTime < b.arrivalTime;
                         return a.pid < b.pid;
                     });
}

void Scheduler::run() {
    for (auto& p : processes_) p.reset();
    gantt_.clear();
    clock_ = 0;
    updateArrivals();

    schedule();

    if (!allFinished())
        throw std::logic_error(name() + ": la simulación terminó con procesos pendientes");
}

void Scheduler::execute(Process& p, int duration) {
    if (duration <= 0)          throw std::invalid_argument("execute: duración no válida");
    if (p.isFinished())         throw std::logic_error("execute: " + p.name + " ya terminó");
    if (p.arrivalTime > clock_) throw std::logic_error("execute: " + p.name + " aún no ha llegado");

    duration = std::min(duration, p.remainingTime);

    if (!p.hasStarted()) p.startTime = clock_;
    p.state = ProcessState::Running;

    addGantt(p.pid, clock_, clock_ + duration);
    clock_ += duration;
    p.remainingTime -= duration;

    if (p.remainingTime == 0) {
        p.state = ProcessState::Terminated;
        p.completionTime = clock_;
    } else {
        p.state = ProcessState::Ready;
    }
    updateArrivals();
}

void Scheduler::advanceIdleTo(int time) {
    if (time <= clock_) return;
    addGantt(GanttEntry::kIdlePid, clock_, time);
    clock_ = time;
    updateArrivals();
}

std::vector<Process*> Scheduler::readyProcesses() {
    std::vector<Process*> out;
    for (auto& p : processes_)
        if (p.state == ProcessState::Ready) out.push_back(&p);
    return out;
}

std::vector<Process*> Scheduler::arrivalsIn(int from, int to) {
    std::vector<Process*> out;
    for (auto& p : processes_)
        if (p.arrivalTime > from && p.arrivalTime <= to) out.push_back(&p);
    return out;
}

int Scheduler::nextArrivalTime() const {
    int next = -1;
    for (const auto& p : processes_)
        if (p.state == ProcessState::New && (next < 0 || p.arrivalTime < next))
            next = p.arrivalTime;
    return next;
}

bool Scheduler::allFinished() const {
    return std::all_of(processes_.begin(), processes_.end(),
                       [](const Process& p) { return p.isFinished(); });
}

int Scheduler::contextSwitches() const {
    int switches = 0;
    int last = GanttEntry::kIdlePid;
    for (const auto& e : gantt_) {
        if (e.isIdle()) continue;
        if (last != GanttEntry::kIdlePid && e.pid != last) ++switches;
        last = e.pid;
    }
    return switches;
}

const Process* Scheduler::findProcess(int pid) const {
    for (const auto& p : processes_)
        if (p.pid == pid) return &p;
    return nullptr;
}

void Scheduler::updateArrivals() {
    for (auto& p : processes_)
        if (p.state == ProcessState::New && p.arrivalTime <= clock_)
            p.state = ProcessState::Ready;
}

// Si el mismo proceso sigue ejecutándose sin interrupción, se alarga el bloque anterior.
void Scheduler::addGantt(int pid, int start, int end) {
    if (!gantt_.empty() && gantt_.back().pid == pid && gantt_.back().end == start)
        gantt_.back().end = end;
    else
        gantt_.push_back({pid, start, end});
}