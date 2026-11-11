#ifndef FINANCIAL_ASSISTANT_EXPENSEBUILDER_H
#define FINANCIAL_ASSISTANT_EXPENSEBUILDER_H

#include <QDate>
#include <QString>

#include "Expense.h"

/**
 * @brief Builder: fluent construction of an Expense.
 *
 * Example:
 *   Expense e = ExpenseBuilder().date(d).category("Food").amount(12.5).build();
 */
class ExpenseBuilder {
public:
    ExpenseBuilder& id(int value)                { m_expense.id = value; return *this; }
    ExpenseBuilder& date(const QDate& value)     { m_expense.date = value; return *this; }
    ExpenseBuilder& category(const QString& v)   { m_expense.category = v; return *this; }
    ExpenseBuilder& amount(double value)         { m_expense.amount = value; return *this; }
    ExpenseBuilder& note(const QString& value)   { m_expense.note = value; return *this; }

    Expense build() const { return m_expense; }

private:
    Expense m_expense;
};

#endif // FINANCIAL_ASSISTANT_EXPENSEBUILDER_H
