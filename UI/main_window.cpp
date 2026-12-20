/**
 * @file UI/main_window.cpp
 * @brief Implementación de la ventana principal del simulador de CPU.
 */

#include "UI/main_window.h"

#include <QAbstractItemView>
#include <QColor>
#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QIntValidator>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QStringList>
#include <QStyledItemDelegate>
#include <QTableWidgetItem>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <stdexcept>
#include <string>
#include <unordered_set>

#include "Core/algorithms/fcfs.h"
#include "Core/algorithms/priority.h"
#include "Core/algorithms/round_robin.h"
#include "Core/algorithms/sjf.h"
#include "Core/metrics.h"
#include "UI/utils_dialogs.h"
#include "Utils/file_handler.h"
#include "Utils/process_generator.h"

namespace {

constexpr int kMaxProcesses = 30;
constexpr int kMaxPid       = 999;
constexpr int kMaxTime      = 1000;
constexpr int kMaxPriority  = 99;

class IntCellDelegate : public QStyledItemDelegate {
public:
    IntCellDelegate(int minVal, int maxVal, QObject* parent = nullptr)
        : QStyledItemDelegate(parent), minVal_(minVal), maxVal_(maxVal) {}

    QWidget* createEditor(QWidget* parent, const QStyleOptionViewItem&,
                          const QModelIndex&) const override {
        auto* editor = new QLineEdit(parent);
        editor->setValidator(new QIntValidator(minVal_, maxVal_, editor));
        editor->setMaxLength(static_cast<int>(QString::number(maxVal_).size()));
        return editor;
    }

    void setModelData(QWidget* editor, QAbstractItemModel* model,
                      const QModelIndex& index) const override {
        auto* lineEdit = qobject_cast<QLineEdit*>(editor);
        if (!lineEdit) return;
        bool ok = false;
        const int v = lineEdit->text().trimmed().toInt(&ok);
        if (ok && v >= minVal_ && v <= maxVal_) {
            model->setData(index, QString::number(v), Qt::EditRole);
        }
    }

private:
    int minVal_;
    int maxVal_;
};

}  // namespace

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Simulador de Algoritmos de Planificación de CPU");
    resize(1120, 790);
    applyTheme();

    auto* central = new QWidget(this);
    auto* mainLayout = new QVBoxLayout(central);
    mainLayout->setSpacing(10);
    mainLayout->setContentsMargins(12, 12, 12, 12);

    auto* controlGroup = new QGroupBox("Panel de Control", this);
    auto* controlLayout = new QHBoxLayout(controlGroup);

    algoCombo_ = new QComboBox(this);
    algoCombo_->addItems({"FCFS", "SJF (No Apropiativo)", "Round Robin", "Prioridades"});

    auto* quantumLabel = new QLabel("Quantum:", this);
    quantumSpin_ = new QSpinBox(this);
    quantumSpin_->setRange(1, 100);
    quantumSpin_->setValue(4);

    preemptiveCheck_ = new QCheckBox("Con desalojo", this);
    preemptiveCheck_->setChecked(true);

    auto updateControlStates = [this, quantumLabel](int idx) {
        const bool useQuantum = (idx == 2);
        const bool usePriority = (idx == 3);
        quantumLabel->setEnabled(useQuantum);
        quantumSpin_->setEnabled(useQuantum);
        preemptiveCheck_->setEnabled(usePriority);
    };
    connect(algoCombo_, QOverload<int>::of(&QComboBox::currentIndexChanged), this, updateControlStates);
    updateControlStates(algoCombo_->currentIndex());

    auto* runBtn = new QPushButton("Ejecutar Simulación", this);
    runBtn->setObjectName("aeroPrimary");
    auto* compareBtn = new QPushButton("Comparar los 4", this);
    compareBtn->setObjectName("aeroPrimary");

    connect(runBtn, &QPushButton::clicked, this, &MainWindow::onRunSingle);
    connect(compareBtn, &QPushButton::clicked, this, &MainWindow::onCompareAll);

    controlLayout->addWidget(new QLabel("Algoritmo:", this));
    controlLayout->addWidget(algoCombo_);
    controlLayout->addWidget(quantumLabel);
    controlLayout->addWidget(quantumSpin_);
    controlLayout->addWidget(preemptiveCheck_);
    controlLayout->addStretch();
    controlLayout->addWidget(runBtn);
    controlLayout->addWidget(compareBtn);

    auto* procGroup = new QGroupBox("Procesos", this);
    auto* procLayout = new QVBoxLayout(procGroup);

    auto* btnRow = new QHBoxLayout();
    btnRow->setSpacing(6);

    auto* addBtn = new QPushButton("+ Agregar", this);
    auto* delBtn = new QPushButton("- Eliminar", this);
    auto* loadFileBtn = new QPushButton("Cargar archivo", this);
    auto* randomBtn = new QPushButton("Aleatorios", this);
    auto* saveBtn = new QPushButton("Guardar", this);
    auto* preset1Btn = new QPushButton("Conjunto 1", this);
    auto* preset2Btn = new QPushButton("Conjunto 2", this);
    auto* preset3Btn = new QPushButton("Conjunto 3", this);
    auto* clearBtn = new QPushButton("Vaciar", this);

    loadFileBtn->setToolTip("Cargar procesos desde archivo CSV o TXT");
    randomBtn->setToolTip("Generar lote aleatorio de procesos");
    saveBtn->setToolTip("Guardar procesos actuales en archivo");

    connect(addBtn, &QPushButton::clicked, this, &MainWindow::onAddProcess);
    connect(delBtn, &QPushButton::clicked, this, &MainWindow::onDeleteProcess);
    connect(loadFileBtn, &QPushButton::clicked, this, &MainWindow::onLoadFromFile);
    connect(randomBtn, &QPushButton::clicked, this, &MainWindow::onGenerateRandom);
    connect(saveBtn, &QPushButton::clicked, this, &MainWindow::onSaveProcesses);
    connect(preset1Btn, &QPushButton::clicked, this, [this] { loadPreset(1); });
    connect(preset2Btn, &QPushButton::clicked, this, [this] { loadPreset(2); });
    connect(preset3Btn, &QPushButton::clicked, this, [this] { loadPreset(3); });
    connect(clearBtn, &QPushButton::clicked, this, [this] {
        QSignalBlocker blocker(processTable_);
        processTable_->setRowCount(0);
        clearResults("Lista vacía — agrega procesos y ejecuta una simulación.");
    });

    btnRow->addWidget(addBtn);
    btnRow->addWidget(delBtn);
    btnRow->addSpacing(6);
    btnRow->addWidget(loadFileBtn);
    btnRow->addWidget(randomBtn);
    btnRow->addWidget(saveBtn);
    btnRow->addSpacing(6);
    btnRow->addWidget(preset1Btn);
    btnRow->addWidget(preset2Btn);
    btnRow->addWidget(preset3Btn);
    btnRow->addStretch();
    btnRow->addWidget(clearBtn);

    processTable_ = new QTableWidget(0, 4, this);
    processTable_->setHorizontalHeaderLabels(
        {"PID (1-999)", "Llegada (0-1000)", "Ráfaga (1-1000)", "Prioridad (0-99)"});
    processTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    processTable_->setAlternatingRowColors(true);
    processTable_->setMaximumHeight(190);

    processTable_->setItemDelegateForColumn(0, new IntCellDelegate(1, kMaxPid, processTable_));
    processTable_->setItemDelegateForColumn(1, new IntCellDelegate(0, kMaxTime, processTable_));
    processTable_->setItemDelegateForColumn(2, new IntCellDelegate(1, kMaxTime, processTable_));
    processTable_->setItemDelegateForColumn(3, new IntCellDelegate(0, kMaxPriority, processTable_));

    procLayout->addLayout(btnRow);
    procLayout->addWidget(processTable_);

    tabs_ = new QTabWidget(this);

    auto* singleTab = new QWidget(this);
    auto* singleLayout = new QVBoxLayout(singleTab);

    ganttWidget_ = new GanttWidget(this);
    auto* ganttScroll = new QScrollArea(this);
    ganttScroll->setWidget(ganttWidget_);
    ganttScroll->setWidgetResizable(true);
    ganttScroll->setMaximumHeight(140);

    metricsTable_ = new QTableWidget(0, 9, this);
    metricsTable_->setHorizontalHeaderLabels(
        {"PID", "Llegada", "Ráfaga", "Prior.", "Inicio", "Fin", "Retorno", "Espera", "Respuesta"});
    metricsTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    metricsTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    metricsTable_->setAlternatingRowColors(true);

    auto* singleFooter = new QHBoxLayout();
    summaryLabel_ = new QLabel("Sin resultados aún.", this);
    summaryLabel_->setObjectName("aeroCard");
    auto* exportSimBtn = new QPushButton("Exportar simulación", this);
    exportSimBtn->setToolTip("Exportar reporte de la última simulación");
    connect(exportSimBtn, &QPushButton::clicked, this, &MainWindow::onExportSimulation);
    singleFooter->addWidget(summaryLabel_, 1);
    singleFooter->addWidget(exportSimBtn);

    singleLayout->addWidget(ganttScroll);
    singleLayout->addWidget(metricsTable_);
    singleLayout->addLayout(singleFooter);

    auto* compareTab = new QWidget(this);
    auto* compareLayout = new QVBoxLayout(compareTab);

    compareTable_ = new QTableWidget(0, 7, this);
    compareTable_->setHorizontalHeaderLabels(
        {"Algoritmo", "Espera Prom.", "Retorno Prom.", "Respuesta Prom.", "CPU (%)", "Throughput", "Ctx"});
    compareTable_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    compareTable_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    compareTable_->setAlternatingRowColors(true);
    compareTable_->setMaximumHeight(170);

    chartWidget_ = new ComparisonChartWidget(this);

    auto* compareFooter = new QHBoxLayout();
    conclusionLabel_ = new QLabel("Pulsa 'Comparar los 4' para ver el ganador.", this);
    conclusionLabel_->setObjectName("aeroWinner");
    conclusionLabel_->setWordWrap(true);
    auto* exportCmpBtn = new QPushButton("Exportar comparación", this);
    exportCmpBtn->setToolTip("Exportar reporte comparativo de los 4 algoritmos");
    connect(exportCmpBtn, &QPushButton::clicked, this, &MainWindow::onExportComparison);
    compareFooter->addWidget(conclusionLabel_, 1);
    compareFooter->addWidget(exportCmpBtn);

    compareLayout->addWidget(compareTable_);
    compareLayout->addWidget(chartWidget_, 1);
    compareLayout->addLayout(compareFooter);

    tabs_->addTab(singleTab, "Resultados y Gantt");
    tabs_->addTab(compareTab, "Comparación de Algoritmos");

    mainLayout->addWidget(controlGroup);
    mainLayout->addWidget(procGroup);
    mainLayout->addWidget(tabs_, 1);

    setCentralWidget(central);
    loadPreset(1);

    connect(processTable_, &QTableWidget::cellChanged, this, [this](int, int) {
        clearResults();
    });
}

void MainWindow::applyTheme() {
    setStyleSheet(R"(
        QMainWindow {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #dcebf7, stop:0.45 #eaf4fc, stop:1 #f4f9fd);
        }
        QWidget {
            color: #16426e;
            font-family: "Segoe UI", "Tahoma", "Noto Sans", sans-serif;
            font-size: 12.5px;
        }
        QGroupBox {
            background-color: rgba(255, 255, 255, 200);
            border: 1px solid rgba(114, 162, 206, 175);
            border-radius: 5px;
            margin-top: 10px;
            padding: 10px;
            font-weight: 600;
        }
        QGroupBox::title {
            subcontrol-origin: margin;
            left: 10px;
            padding: 0 5px;
            color: #1b4f72;
        }
        QPushButton {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 rgba(255, 255, 255, 245),
                stop:0.49 rgba(230, 242, 252, 235),
                stop:0.50 rgba(208, 229, 247, 230),
                stop:1 rgba(190, 219, 244, 240));
            border: 1px solid rgba(93, 146, 194, 200);
            border-radius: 3px;
            padding: 5px 11px;
            color: #16426e;
            font-weight: 500;
        }
        QPushButton:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #f0f8ff, stop:0.50 #c6e2fa, stop:1 #a9d2f5);
            border: 1px solid #3c7fb1;
        }
        QPushButton:pressed {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #a9d2f5, stop:1 #d9edfc);
        }
        QPushButton#aeroPrimary {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 rgba(125, 194, 247, 240),
                stop:0.49 rgba(67, 150, 219, 235),
                stop:0.50 rgba(36, 121, 196, 240),
                stop:1 rgba(28, 99, 166, 245));
            border: 1px solid #1b4f72;
            color: #ffffff;
            font-weight: 600;
        }
        QPushButton#aeroPrimary:hover {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 #9bd1fa, stop:0.50 #3a8fd6, stop:1 #2471b8);
        }
        QComboBox, QSpinBox, QLineEdit {
            background-color: rgba(255, 255, 255, 235);
            border: 1px solid rgba(114, 162, 206, 200);
            border-radius: 3px;
            padding: 3px 6px;
            color: #16426e;
        }
        QLabel:disabled {
            color: rgba(88, 114, 138, 145);
        }
        QSpinBox:disabled {
            background-color: rgba(235, 241, 246, 175);
            border: 1px solid rgba(155, 178, 198, 135);
            color: rgba(95, 120, 142, 130);
        }
        QCheckBox:disabled {
            color: rgba(88, 114, 138, 140);
        }
        QCheckBox::indicator:disabled {
            background-color: rgba(235, 241, 246, 160);
            border: 1px solid rgba(155, 178, 198, 130);
        }
        QTableWidget {
            background-color: rgba(255, 255, 255, 235);
            alternate-background-color: rgba(232, 244, 253, 180);
            gridline-color: rgba(169, 204, 227, 160);
            border: 1px solid rgba(114, 162, 206, 185);
            border-radius: 3px;
            selection-background-color: rgba(52, 152, 219, 120);
            selection-color: #0e2f4f;
        }
        QHeaderView::section {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 rgba(214, 234, 248, 240),
                stop:1 rgba(169, 204, 227, 230));
            color: #16426e;
            padding: 5px;
            border: none;
            border-right: 1px solid rgba(114, 162, 206, 140);
            border-bottom: 1px solid rgba(114, 162, 206, 190);
            font-weight: 600;
        }
        QTabWidget::pane {
            background-color: rgba(255, 255, 255, 215);
            border: 1px solid rgba(114, 162, 206, 185);
            border-radius: 4px;
            top: -1px;
        }
        QTabBar::tab {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 rgba(235, 245, 253, 210),
                stop:1 rgba(202, 226, 246, 210));
            color: #1b4f72;
            border: 1px solid rgba(114, 162, 206, 175);
            padding: 6px 14px;
            margin-right: 3px;
            border-top-left-radius: 4px;
            border-top-right-radius: 4px;
        }
        QTabBar::tab:selected {
            background: rgba(255, 255, 255, 245);
            border-bottom-color: rgba(255, 255, 255, 245);
            font-weight: 600;
        }
        QLabel#aeroCard {
            background-color: rgba(224, 241, 254, 210);
            border: 1px solid rgba(114, 162, 206, 175);
            border-radius: 4px;
            padding: 7px 10px;
        }
        QLabel#aeroWinner {
            background-color: rgba(214, 240, 228, 220);
            border: 1px solid rgba(82, 163, 127, 175);
            color: #14532d;
            border-radius: 4px;
            padding: 8px 12px;
            font-weight: 600;
        }
    )");
}

QString MainWindow::resolveDataDir() const {
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList candidates = {
        QDir::current().filePath("data"),
        QDir(appDir).filePath("../data"),
        QDir(appDir).filePath("data"),
    };
    for (const QString& candidate : candidates) {
        const QDir dir(candidate);
        if (dir.exists()) return dir.canonicalPath();
    }
    return QDir::currentPath();
}

std::vector<Process> MainWindow::readProcesses(bool& ok) const {
    ok = false;
    std::vector<Process> out;
    const int rows = processTable_->rowCount();
    if (rows == 0) {
        QMessageBox::warning(const_cast<MainWindow*>(this), "Sin procesos",
                             "Agrega al menos un proceso antes de simular.");
        return out;
    }
    std::unordered_set<int> seenPids;
    try {
        for (int r = 0; r < rows; ++r) {
            auto* c0 = processTable_->item(r, 0);
            auto* c1 = processTable_->item(r, 1);
            auto* c2 = processTable_->item(r, 2);
            auto* c3 = processTable_->item(r, 3);
            if (!c0 || !c1 || !c2 || !c3) {
                QMessageBox::warning(const_cast<MainWindow*>(this), "Datos incompletos",
                                     QString("Completa todas las celdas de la fila %1.").arg(r + 1));
                return {};
            }
            const int pid = c0->text().toInt();
            if (!seenPids.insert(pid).second) {
                QMessageBox::warning(const_cast<MainWindow*>(this), "PID duplicado",
                                     QString("El PID %1 está repetido en la fila %2.").arg(pid).arg(r + 1));
                return {};
            }
            const int arrival = c1->text().toInt();
            const int burst = c2->text().toInt();
            const int prio = c3->text().toInt();
            out.emplace_back(pid, arrival, burst, prio, "P" + std::to_string(pid));
        }
        ok = true;
    } catch (const std::exception& e) {
        QMessageBox::warning(const_cast<MainWindow*>(this), "Datos inválidos", e.what());
    }
    return out;
}

std::unique_ptr<Scheduler> MainWindow::makeScheduler(int algoIdx, const std::vector<Process>& procs) const {
    switch (algoIdx) {
        case 0: return std::make_unique<FCFS>(procs);
        case 1: return std::make_unique<SJF>(procs);
        case 2: return std::make_unique<RoundRobin>(procs, quantumSpin_->value());
        case 3: return std::make_unique<Priority>(procs, preemptiveCheck_->isChecked());
        default: return nullptr;
    }
}

void MainWindow::addRow(int pid, int arrival, int burst, int prio) {
    const int r = processTable_->rowCount();
    processTable_->insertRow(r);
    processTable_->setItem(r, 0, new QTableWidgetItem(QString::number(pid)));
    processTable_->setItem(r, 1, new QTableWidgetItem(QString::number(arrival)));
    processTable_->setItem(r, 2, new QTableWidgetItem(QString::number(burst)));
    processTable_->setItem(r, 3, new QTableWidgetItem(QString::number(prio)));
}

void MainWindow::setProcessesInTable(const std::vector<Process>& procs) {
    QSignalBlocker blocker(processTable_);
    processTable_->setRowCount(0);
    const int limit = std::min(static_cast<int>(procs.size()), kMaxProcesses);
    for (int i = 0; i < limit; ++i) {
        const auto& p = procs[i];
        addRow(p.pid, p.arrivalTime, p.burstTime, p.priority);
    }
}

void MainWindow::loadPreset(int setNum) {
    if (setNum == 1) {
        setProcessesInTable(Utils::ProcessGenerator::presetBasic());
    } else if (setNum == 2) {
        setProcessesInTable(Utils::ProcessGenerator::presetVaried());
    } else {
        setProcessesInTable(Utils::ProcessGenerator::presetPersonal());
    }
    clearResults();
}

void MainWindow::clearResults(const QString& message) {
    hasSingleResult_ = false;
    lastSingleGantt_.clear();
    hasCompareResult_ = false;
    lastCompareResults_.clear();

    if (ganttWidget_) ganttWidget_->clear();
    if (metricsTable_) metricsTable_->setRowCount(0);
    if (summaryLabel_) summaryLabel_->setText(message);

    if (compareTable_) compareTable_->setRowCount(0);
    if (chartWidget_) chartWidget_->clear();
    if (conclusionLabel_) conclusionLabel_->setText(message);
}

void MainWindow::onAddProcess() {
    if (processTable_->rowCount() >= kMaxProcesses) {
        QMessageBox::warning(this, "Límite alcanzado",
                             QString("Máximo %1 procesos permitidos.").arg(kMaxProcesses));
        return;
    }
    int nextPid = 1;
    for (int r = 0; r < processTable_->rowCount(); ++r) {
        auto* item = processTable_->item(r, 0);
        if (item) nextPid = std::max(nextPid, item->text().toInt() + 1);
    }
    {
        QSignalBlocker blocker(processTable_);
        addRow(nextPid, 0, 4, 1);
    }
    clearResults();
}

void MainWindow::onDeleteProcess() {
    const int row = processTable_->currentRow();
    if (row >= 0) {
        QSignalBlocker blocker(processTable_);
        processTable_->removeRow(row);
        clearResults();
    }
}

void MainWindow::onLoadFromFile() {
    const QString initialDir = resolveDataDir();
    const QString path = QFileDialog::getOpenFileName(
        this, "Cargar procesos desde archivo", initialDir,
        "Archivos de procesos (*.csv *.txt);;Todos (*)");
    if (path.isEmpty()) return;

    const Utils::FileHandler::LoadResult loaded =
        Utils::FileHandler::loadProcessesFromFile(path.toStdString());

    if (!loaded.success || loaded.processes.empty()) {
        const QString msg = loaded.errorMessage.empty()
            ? "El archivo no contiene procesos válidos."
            : QString::fromStdString(loaded.errorMessage);
        QMessageBox::warning(this, "Error al cargar archivo", msg);
        return;
    }

    setProcessesInTable(loaded.processes);
    clearResults();

    if (!loaded.warnings.empty()) {
        QStringList warnLines;
        const int showCount = std::min(static_cast<int>(loaded.warnings.size()), 8);
        for (int i = 0; i < showCount; ++i) {
            warnLines << QString::fromStdString(loaded.warnings[i]);
        }
        if (static_cast<int>(loaded.warnings.size()) > showCount) {
            warnLines << QString("... y %1 advertencias más.")
                             .arg(static_cast<int>(loaded.warnings.size()) - showCount);
        }
        QMessageBox::information(this, "Advertencias al cargar", warnLines.join("\n"));
    }
}

void MainWindow::onGenerateRandom() {
    std::vector<Process> generated;
    if (UI::Dialogs::runRandomGeneratorDialog(this, kMaxProcesses, generated)) {
        setProcessesInTable(generated);
        clearResults();
    }
}

void MainWindow::onSaveProcesses() {
    bool ok = false;
    const auto procs = readProcesses(ok);
    if (!ok) return;
    UI::Dialogs::saveProcessesDialog(this, procs);
}

void MainWindow::onRunSingle() {
    bool ok = false;
    const auto procs = readProcesses(ok);
    if (!ok) return;

    try {
        auto scheduler = makeScheduler(algoCombo_->currentIndex(), procs);
        scheduler->run();
        const SystemMetrics m = calculateMetrics(*scheduler);

        hasSingleResult_ = true;
        lastSingleMetrics_ = m;
        lastSingleGantt_ = scheduler->gantt();

        ganttWidget_->setGantt(lastSingleGantt_, QString::fromStdString(m.algorithmName));

        metricsTable_->setRowCount(static_cast<int>(m.perProcess.size()));
        for (int i = 0; i < static_cast<int>(m.perProcess.size()); ++i) {
            const auto& pm = m.perProcess[i];
            metricsTable_->setItem(i, 0, new QTableWidgetItem(QString::fromStdString(pm.name)));
            metricsTable_->setItem(i, 1, new QTableWidgetItem(QString::number(pm.arrivalTime)));
            metricsTable_->setItem(i, 2, new QTableWidgetItem(QString::number(pm.burstTime)));
            metricsTable_->setItem(i, 3, new QTableWidgetItem(QString::number(pm.priority)));
            metricsTable_->setItem(i, 4, new QTableWidgetItem(QString::number(pm.startTime)));
            metricsTable_->setItem(i, 5, new QTableWidgetItem(QString::number(pm.completionTime)));
            metricsTable_->setItem(i, 6, new QTableWidgetItem(QString::number(pm.turnaroundTime)));
            metricsTable_->setItem(i, 7, new QTableWidgetItem(QString::number(pm.waitingTime)));
            metricsTable_->setItem(i, 8, new QTableWidgetItem(QString::number(pm.responseTime)));
        }

        summaryLabel_->setText(
            QString("<b>%1</b> | Retorno prom: <b>%2</b> | Espera prom: <b>%3</b> | Respuesta prom: <b>%4</b> | "
                    "CPU: <b>%5%</b> | Throughput: <b>%6</b> | Cambios de contexto: <b>%7</b>")
                .arg(QString::fromStdString(m.algorithmName))
                .arg(m.avgTurnaroundTime, 0, 'f', 2)
                .arg(m.avgWaitingTime, 0, 'f', 2)
                .arg(m.avgResponseTime, 0, 'f', 2)
                .arg(m.cpuUtilization, 0, 'f', 2)
                .arg(m.throughput, 0, 'f', 4)
                .arg(m.contextSwitches));

        tabs_->setCurrentIndex(0);
    } catch (const std::exception& e) {
        QMessageBox::critical(this, "Error en simulación", e.what());
    }
}

void MainWindow::onCompareAll() {
    bool ok = false;
    const auto procs = readProcesses(ok);
    if (!ok) return;

    std::vector<SystemMetrics> results;
    for (int idx = 0; idx < 4; ++idx) {
        try {
            auto scheduler = makeScheduler(idx, procs);
            scheduler->run();
            results.push_back(calculateMetrics(*scheduler));
        } catch (const std::exception& e) {
            QMessageBox::warning(this, "Error en algoritmo", e.what());
        }
    }
    if (results.empty()) return;

    const SystemMetrics& best = selectBestAlgorithm(results);
    hasCompareResult_ = true;
    lastCompareResults_ = results;
    lastBestResult_ = best;

    compareTable_->setRowCount(static_cast<int>(results.size()));

    for (int i = 0; i < static_cast<int>(results.size()); ++i) {
        const auto& r = results[i];
        const bool isBest = (&r == &best);
        auto* nameItem = new QTableWidgetItem(
            (isBest ? "★ " : "") + QString::fromStdString(r.algorithmName));

        compareTable_->setItem(i, 0, nameItem);
        compareTable_->setItem(i, 1, new QTableWidgetItem(QString::number(r.avgWaitingTime, 'f', 2)));
        compareTable_->setItem(i, 2, new QTableWidgetItem(QString::number(r.avgTurnaroundTime, 'f', 2)));
        compareTable_->setItem(i, 3, new QTableWidgetItem(QString::number(r.avgResponseTime, 'f', 2)));
        compareTable_->setItem(i, 4, new QTableWidgetItem(QString::number(r.cpuUtilization, 'f', 2) + "%"));
        compareTable_->setItem(i, 5, new QTableWidgetItem(QString::number(r.throughput, 'f', 4)));
        compareTable_->setItem(i, 6, new QTableWidgetItem(QString::number(r.contextSwitches)));

        if (isBest) {
            for (int c = 0; c < 7; ++c) {
                compareTable_->item(i, c)->setBackground(QColor(214, 240, 228, 220));
            }
        }
    }

    chartWidget_->setResults(results);

    conclusionLabel_->setText(
        QString("Mejor algoritmo para este conjunto: %1 (espera promedio: %2, retorno promedio: %3). "
                "Criterio: menor tiempo de espera promedio; desempate por menor retorno promedio.")
            .arg(QString::fromStdString(best.algorithmName))
            .arg(best.avgWaitingTime, 0, 'f', 2)
            .arg(best.avgTurnaroundTime, 0, 'f', 2));

    tabs_->setCurrentIndex(1);
}

void MainWindow::onExportSimulation() {
    UI::Dialogs::exportSimulationDialog(
        this, hasSingleResult_, lastSingleMetrics_, lastSingleGantt_);
}

void MainWindow::onExportComparison() {
    UI::Dialogs::exportComparisonDialog(
        this, hasCompareResult_, lastCompareResults_, lastBestResult_);
}