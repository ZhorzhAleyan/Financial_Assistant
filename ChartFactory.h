#ifndef FINANCIAL_ASSISTANT_CHARTFACTORY_H
#define FINANCIAL_ASSISTANT_CHARTFACTORY_H

#include <vector>

#include "Expense.h"

class QChart;
class QObject;

/// Chart kinds the factory can produce. Values match the chart-type combo data.
enum class ChartType { Line = 0, Bar = 1, Pie = 2 };

/**
 * @brief Factory: creates a fully configured QChart for a given ChartType.
 *
 * Callers do not need to know how each chart is assembled (series, axes,
 * labels); they just ask for a type. Adding a new chart means adding one
 * case here.
 */
class ChartFactory {
public:
    /**
     * @param context Used as the receiver of signal connections (e.g. hover
     *                tooltips) so they are cleaned up with the owner.
     * @return A new chart; the caller (or the QChartView it is set on) owns it.
     */
    static QChart* create(ChartType type, const std::vector<Expense>& data, QObject* context);
};

#endif // FINANCIAL_ASSISTANT_CHARTFACTORY_H
