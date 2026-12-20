#pragma once
/**
 * @file UI/gantt_widget.h
 * @brief Widgets de dibujo en Qt para diagrama de Gantt y gráfico comparativo.
 */

#include <QString>
#include <QWidget>

#include <vector>

#include "Core/metrics.h"
#include "Core/scheduler.h"

class GanttWidget : public QWidget {
    Q_OBJECT
public:
    explicit GanttWidget(QWidget* parent = nullptr);

    void setGantt(const std::vector<GanttEntry>& entries, const QString& title);
    void clear();
    QSize sizeHint() const override;

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::vector<GanttEntry> entries_;
    QString title_;
};

class ComparisonChartWidget : public QWidget {
    Q_OBJECT
public:
    explicit ComparisonChartWidget(QWidget* parent = nullptr);

    void setResults(const std::vector<SystemMetrics>& results);
    void clear();

protected:
    void paintEvent(QPaintEvent* event) override;

private:
    std::vector<SystemMetrics> results_;
};