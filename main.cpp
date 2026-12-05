#include <QApplication>
#include <QMessageBox>
#include <QStringList>

#include "AppConfig.h"
#include "ChartView.h"
#include "ExpenseController.h"
#include "ExpenseRepository.h"
#include "LoginDialog.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    ExpenseRepository repository(AppConfig::instance().databasePath());
    if (!repository.open()) {
        QMessageBox::critical(nullptr, QObject::tr("Database error"),
                              QObject::tr("Could not open the database:\n%1")
                                  .arg(repository.lastError()));
        return 1;
    }

    ChartView view;
    view.resize(900, 600);
    ExpenseController controller(repository);

    QObject::connect(&controller, &ExpenseController::expensesChanged,
                     &view, &ChartView::setExpenses);
    QObject::connect(&controller, &ExpenseController::undoStateChanged,
                     &view, &ChartView::setUndoState);
    QObject::connect(&controller, &ExpenseController::operationFailed, &view,
                     [&](const QString& title, const QString& message) {
                         QMessageBox::warning(&view, title, message);
                     });
    QObject::connect(&controller, &ExpenseController::importCompleted, &view,
                     [&](int imported, const QStringList& skipped) {
                         QString msg = QObject::tr("Imported %1 row(s).").arg(imported);
                         if (!skipped.isEmpty())
                             msg += QObject::tr("\nSkipped %1 invalid row(s):\n%2")
                                        .arg(skipped.size())
                                        .arg(skipped.join(QLatin1Char('\n')));
                         QMessageBox::information(&view, QObject::tr("CSV import"), msg);
                     });
    QObject::connect(&view, &ChartView::importCsvRequested,
                     &controller, &ExpenseController::importCsv);
    QObject::connect(&view, &ChartView::addExpenseRequested,
                     &controller, &ExpenseController::addExpense);
    QObject::connect(&view, &ChartView::undoRequested,
                     &controller, &ExpenseController::undo);

    auto startSession = [&]() -> bool {
        LoginDialog login(repository, view.isVisible() ? &view : nullptr);
        if (login.exec() != QDialog::Accepted)
            return false;
        if (repository.isEmpty())
            repository.seedSampleData();
        view.setWindowTitle(QObject::tr("Expense Tracker - %1").arg(login.username()));
        return controller.refresh();
    };

    if (!startSession())
        return 0;

    QObject::connect(&view, &ChartView::logoutRequested, &controller, [&]() {
        repository.logout();
        controller.resetSession();
        view.hide();
        // The login dialog is briefly the only window; closing it must not quit early.
        QApplication::setQuitOnLastWindowClosed(false);
        const bool loggedIn = startSession();
        QApplication::setQuitOnLastWindowClosed(true);
        if (loggedIn)
            view.show();
        else
            QApplication::quit();
    });

    view.show();
    return app.exec();
}
