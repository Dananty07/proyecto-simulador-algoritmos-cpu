#pragma once
/**
 * @file UI/main_window.h
 * @brief Ventana principal de la interfaz gráfica del simulador de CPU.
 */

#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QMainWindow>
#include <QSpinBox>
#include <QString>
#include <QTabWidget>
#include <QTableWidget>

#include <memory>
#include <vector>

#include "Core/metrics.h"
#include "Core/process.h"
#include "Core/scheduler.h"
#include "UI/gantt_widget.h"

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private slots:
    void onAddProcess();
    void onDeleteProcess();
    void onLoadFromFile();
    void onGenerateRandom();
    void onSaveProcesses();
    void onRunSingle();
    void onCompareAll();
    void onExportSimulation();
    void onExportComparison();

private:
    void applyTheme();
    QString resolveDataDir() const;
    std::vector<Process> readProcesses(bool& ok) const;
    std::unique_ptr<Scheduler> makeScheduler(int algoIdx, const std::vector<Process>& procs) const;
    void addRow(int pid, int arrival, int burst, int prio);
    void setProcessesInTable(const std::vector<Process>& procs);
    void loadPreset(int setNum);
    void clearResults(const QString& message =
        "Procesos modificados — ejecuta una simulación para actualizar.");

    QComboBox* algoCombo_ = nullptr;
    QSpinBox* quantumSpin_ = nullptr;
    QCheckBox* preemptiveCheck_ = nullptr;
    QTableWidget* processTable_ = nullptr;
    QTabWidget* tabs_ = nullptr;
    GanttWidget* ganttWidget_ = nullptr;
    QTableWidget* metricsTable_ = nullptr;
    QLabel* summaryLabel_ = nullptr;
    QTableWidget* compareTable_ = nullptr;
    ComparisonChartWidget* chartWidget_ = nullptr;
    QLabel* conclusionLabel_ = nullptr;

    bool hasSingleResult_ = false;
    SystemMetrics lastSingleMetrics_;
    std::vector<GanttEntry> lastSingleGantt_;

    bool hasCompareResult_ = false;
    std::vector<SystemMetrics> lastCompareResults_;
    SystemMetrics lastBestResult_;
};