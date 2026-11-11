#include "ChartFactory.h"

#include <algorithm>

#include <QColor>
#include <QCursor>
#include <QDateTime>
#include <QObject>
#include <QToolTip>

#include <QtCharts/QBarCategoryAxis>
#include <QtCharts/QBarSeries>
#include <QtCharts/QBarSet>
#include <QtCharts/QChart>
#include <QtCharts/QDateTimeAxis>
#include <QtCharts/QLineSeries>
#include <QtCharts/QPieSeries>
#include <QtCharts/QPieSlice>
#include <QtCharts/QValueAxis>

#include "ChartDataBuilder.h"

namespace {
constexpr int    kMaxLabelLength  = 15;    // truncate category labels beyond this
const QString    kEllipsis        = QStringLiteral("...");
const QString    kUiDateFormat    = QStringLiteral("yyyy-MM-dd");
const QString    kMonthAxisFormat = QStringLiteral("MMM yyyy");
constexpr double kAxisHeadroom    = 1.10;  // 10% empty space above the tallest value
constexpr double kExplodeDistance = 0.10;  // how far the largest pie slice pops out
constexpr double kPieSizeFactor   = 0.70;  // shrink the pie so outside labels have room
constexpr double kMinLabelPercent = 3.0;   // hide the on-slice label below this share (%)
const QColor     kBarLabelColor   = QColor(60, 60, 60);  // readable on the light background

QString truncateLabel(const QString& text) {
    if (text.length() <= kMaxLabelLength)
        return text;
    return text.left(kMaxLabelLength - kEllipsis.length()) + kEllipsis;
}

QChart* createLineChart(const std::vector<Expense>& data, QObject* context) {
    // The line chart shows the monthly spending trend over time.
    const auto totals = ChartDataBuilder::totalsByPeriod(data, Period::Monthly);

    auto* series = new QLineSeries;
    series->setName(QObject::tr("Monthly total"));
    series->setPointsVisible(true);

    double maxValue = 0.0;
    for (const auto& point : totals) {
        const qint64 x = point.first.startOfDay().toMSecsSinceEpoch();
        series->append(static_cast<double>(x), point.second);
        maxValue = std::max(maxValue, point.second);
    }

    auto* chart = new QChart;
    chart->addSeries(series);
    chart->setTitle(QObject::tr("Spending over time"));
    chart->legend()->hide();

    auto* axisX = new QDateTimeAxis;
    axisX->setFormat(kMonthAxisFormat);
    axisX->setTitleText(QObject::tr("Month"));
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    auto* axisY = new QValueAxis;
    axisY->setRange(0, maxValue * kAxisHeadroom);
    axisY->setTitleText(QObject::tr("Amount"));
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    // Hover over a point -> show its exact date and value as a tooltip.
    QObject::connect(series, &QLineSeries::hovered, context,
                     [](const QPointF& pt, bool state) {
                         if (state) {
                             const QDate d =
                                 QDateTime::fromMSecsSinceEpoch(static_cast<qint64>(pt.x())).date();
                             QToolTip::showText(
                                 QCursor::pos(),
                                 QStringLiteral("%1: %2")
                                     .arg(d.toString(kUiDateFormat))
                                     .arg(pt.y(), 0, 'f', 2));
                         } else {
                             QToolTip::hideText();
                         }
                     });
    return chart;
}

QChart* createBarChart(const std::vector<Expense>& data) {
    // Each bar is one category's total.
    const auto totals = ChartDataBuilder::totalsByCategory(data);

    auto* set = new QBarSet(QObject::tr("Spending"));
    // The default bar-label colour is white, which is invisible on the light
    // plot background, so give the on-bar amount labels a readable dark colour.
    set->setLabelColor(kBarLabelColor);
    QStringList categories;
    double maxValue = 0.0;
    for (const auto& item : totals) {
        *set << item.second;
        categories << truncateLabel(item.first);
        maxValue = std::max(maxValue, item.second);
    }

    auto* series = new QBarSeries;
    series->append(set);
    series->setLabelsVisible(true);  // print the amount on each bar
    series->setLabelsPosition(QAbstractBarSeries::LabelsOutsideEnd);

    auto* chart = new QChart;
    chart->addSeries(series);
    chart->setTitle(QObject::tr("Spending by category"));
    chart->legend()->hide();

    auto* axisX = new QBarCategoryAxis;
    axisX->append(categories);
    chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    auto* axisY = new QValueAxis;
    axisY->setRange(0, maxValue * kAxisHeadroom);
    axisY->setTitleText(QObject::tr("Amount"));
    chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);
    return chart;
}

QChart* createPieChart(const std::vector<Expense>& data) {
    const auto totals = ChartDataBuilder::totalsByCategory(data);

    double grandTotal = 0.0;
    for (const auto& item : totals)
        grandTotal += item.second;

    auto* series = new QPieSeries;
    // Shrink the pie so there is room around it for the outside labels.
    series->setPieSize(kPieSizeFactor);

    for (const auto& item : totals) {
        const double percent = (grandTotal > 0.0) ? (item.second / grandTotal * 100.0) : 0.0;
        QPieSlice* slice = series->append(truncateLabel(item.first), item.second);

        // Label shows the category and its share of total spending.
        slice->setLabel(QStringLiteral("%1 (%2%)")
                            .arg(truncateLabel(item.first))
                            .arg(percent, 0, 'f', 1));

        // Outside labels are spread around the rim, each on its own arm.
        slice->setLabelPosition(QPieSlice::LabelOutside);

        // A very thin slice can't fit a readable arm; hide its label (the
        // category remains in the legend).
        slice->setLabelVisible(percent >= kMinLabelPercent);
    }

    // totalsByCategory returns slices sorted largest-first; pop the first out.
    if (!series->slices().isEmpty()) {
        QPieSlice* largest = series->slices().first();
        largest->setExploded(true);
        largest->setExplodeDistanceFactor(kExplodeDistance);
    }

    auto* chart = new QChart;
    chart->addSeries(series);
    chart->setTitle(QObject::tr("Category share of total spending"));
    chart->legend()->setAlignment(Qt::AlignRight);
    return chart;
}
}  // namespace

QChart* ChartFactory::create(ChartType type, const std::vector<Expense>& data, QObject* context) {
    switch (type) {
        case ChartType::Bar: return createBarChart(data);
        case ChartType::Pie: return createPieChart(data);
        case ChartType::Line:
        default:             return createLineChart(data, context);
    }
}
