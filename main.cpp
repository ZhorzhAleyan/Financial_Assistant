#include <QApplication>
#include <QDir>
#include <QMessageBox>
#include <QStandardPaths>
#include <QStringList>

#include <vector>

#include "ChartView.h"
#include "LoginDialog.h"
#include "AppConfig.h"
#include "ExpenseRepository.h"

/**
 * @brief Small demo that wires the three layers together:
 *
 *   ExpenseRepository (data)  ->  ChartView (UI, uses ChartDataBuilder logic)
 *
 * The repository opens (or creates) a SQLite database, seeds it with sample
 * data on first launch, and the chart view visualises it. CSV import is routed
 * back through the repository so the UI never touches SQL directly.
 */
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    // The singleton config decides where the database lives.
    const QString dbPath = AppConfig::instance().databasePath();

    ExpenseRepository repository(dbPath);
    if (!repository.open()) {
        QMessageBox::critical(nullptr, QObject::tr("Database error"),
                              QObject::tr("Could not open the database:\n%1")
                                  .arg(repository.lastError()));
        return 1;
    }

    ChartView view;
    view.resize(900, 600);

    // Undo history for this session: each entry is one user action (a manual
    // add, or a whole CSV import) and the ids of the rows it inserted.
    struct UndoEntry {
        QString          description;
        std::vector<int> ids;
    };
    std::vector<UndoEntry> undoStack;
    auto refreshUndo = [&]() {
        view.setUndoState(!undoStack.empty(),
                          undoStack.empty() ? QString() : undoStack.back().description);
    };

    // Shows the login dialog and loads that user's data into the view.
    // Returns false if the user cancelled.
    auto startSession = [&]() -> bool {
        LoginDialog login(repository, view.isVisible() ? &view : nullptr);
        if (login.exec() != QDialog::Accepted)
            return false;

        // First run for this user: populate a few sample expenses so the charts are not empty.
        if (repository.isEmpty())
            repository.seedSampleData();

        view.setWindowTitle(QObject::tr("Expense Tracker - %1").arg(login.username()));
        view.setExpenses(repository.getAll());
        return true;
    };

    // Every user has their own data, so nothing is shown until they log in.
    if (!startSession())
        return 0;

    // Log out: forget the current user, hide their data and return to login.
    QObject::connect(&view, &ChartView::logoutRequested, [&]() {
        repository.logout();
        undoStack.clear();  // never let one user undo another user's changes
        refreshUndo();
        view.setExpenses({});
        view.hide();
        // The login dialog is briefly the only window; don't let closing it quit the app.
        QApplication::setQuitOnLastWindowClosed(false);
        const bool loggedIn = startSession();
        QApplication::setQuitOnLastWindowClosed(true);
        if (loggedIn)
            view.show();
        else
            QApplication::quit();
    });

    // When the user imports a CSV, the repository does the work and the view
    // is refreshed with the new dataset.
    QObject::connect(&view, &ChartView::importCsvRequested,
                     [&](const QString& path) {
                         QStringList skipped;
                         std::vector<int> ids;
                         const int imported = repository.importCsv(path, &skipped, &ids);
                         if (imported < 0) {
                             QMessageBox::warning(
                                 &view, QObject::tr("Import failed"),
                                 QObject::tr("Could not read the file:\n%1")
                                     .arg(repository.lastError()));
                             return;
                         }
                         view.setExpenses(repository.getAll());  // refresh the chart
                         if (!ids.empty()) {
                             undoStack.push_back({QObject::tr("CSV import (%1 rows)").arg(ids.size()),
                                                  std::move(ids)});
                             refreshUndo();
                         }

                         QString msg = QObject::tr("Imported %1 row(s).").arg(imported);
                         if (!skipped.isEmpty())
                             msg += QObject::tr("\nSkipped %1 invalid row(s):\n%2")
                                        .arg(skipped.size())
                                        .arg(skipped.join(QLatin1Char('\n')));
                         QMessageBox::information(&view, QObject::tr("CSV import"), msg);
                     });

    // Manual "Add expense" form: the repository stores it, then the chart refreshes.
    QObject::connect(&view, &ChartView::addExpenseRequested,
                     [&](const Expense& expense) {
                         Expense toStore = expense;  // add() fills in the generated id
                         if (!repository.add(toStore)) {
                             QMessageBox::warning(
                                 &view, QObject::tr("Could not add expense"),
                                 repository.lastError());
                             return;
                         }
                         view.setExpenses(repository.getAll());  // refresh the chart
                         undoStack.push_back({QObject::tr("%1 %2 on %3")
                                                  .arg(toStore.category)
                                                  .arg(toStore.amount, 0, 'f', 2)
                                                  .arg(toStore.date.toString(Qt::ISODate)),
                                              {toStore.id}});
                         refreshUndo();
                     });

    // Undo: delete the rows inserted by the most recent action.
    QObject::connect(&view, &ChartView::undoRequested, [&]() {
        if (undoStack.empty())
            return;
        const UndoEntry entry = undoStack.back();
        for (int id : entry.ids) {
            if (!repository.remove(id)) {
                QMessageBox::warning(&view, QObject::tr("Undo failed"),
                                     repository.lastError());
                view.setExpenses(repository.getAll());
                return;  // keep the entry so the user can retry
            }
        }
        undoStack.pop_back();
        view.setExpenses(repository.getAll());
        refreshUndo();
    });

    view.show();
    return app.exec();
}
