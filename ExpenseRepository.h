#ifndef FINANCIAL_ASSISTANT_EXPENSEREPOSITORY_H
#define FINANCIAL_ASSISTANT_EXPENSEREPOSITORY_H

#include <vector>

#include <QSqlDatabase>
#include <QString>

#include "Expense.h"

/**
 * @brief Data layer: the single gateway to persistent expense storage.
 *
 * Responsibilities:
 *   - own the SQLite connection and create the schema,
 *   - CRUD operations (create / read / update / delete),
 *   - seed sample data for the demo.
 *
 * The rest of the application only ever sees std::vector<Expense>; no SQL
 * leaks out of this class. That is what lets the UI stay database-agnostic.
 */
class ExpenseRepository {
public:
    /**
     * @param dbPath Path to the SQLite database file (created if missing).
     */
    explicit ExpenseRepository(QString dbPath);
    ~ExpenseRepository();

    // Non-copyable: it owns a database connection.
    ExpenseRepository(const ExpenseRepository&) = delete;
    ExpenseRepository& operator=(const ExpenseRepository&) = delete;

    /// Open the connection and ensure the schema exists. Returns false on error.
    bool open();
    bool isOpen() const;

    /// Human-readable text of the most recent failure (empty if none).
    QString lastError() const { return m_lastError; }

    // ---- Users / authentication ----------------------------------------
    /// Creates an account (password stored as a salted PBKDF2 hash). The very
    /// first account also adopts any pre-login expenses. Returns the new user id, or -1.
    int registerUser(const QString& username, const QString& password);
    /// Verifies credentials and, on success, makes that user current. Returns user id or -1.
    int login(const QString& username, const QString& password);
    void logout() { m_userId = 0; }
    int  currentUserId() const { return m_userId; }

    // ---- CRUD (all scoped to the logged-in user) -----------------------
    // ---- CRUD ----------------------------------------------------------
    std::vector<Expense> getAll();                 ///< All rows, ordered by date.
    bool getAll(std::vector<Expense>& expenses);    ///< Reports read failures explicitly.
    bool add(Expense& expense);                    ///< Inserts; fills expense.id on success.
    bool update(const Expense& expense);           ///< Updates the row with expense.id.
    bool remove(int id);                           ///< Deletes the row with the given id.

    bool beginTransaction();
    bool commitTransaction();
    bool rollbackTransaction();

    // ---- Bulk / helpers ------------------------------------------------
    bool isEmpty();                                ///< True if the table has no rows.
    int  seedSampleData();                         ///< Inserts demo rows; returns count added.

private:
    QString      m_dbPath;
    QString      m_connectionName;  ///< Unique name so multiple repos don't clash.
    QSqlDatabase m_db;
    QString      m_lastError;
    int          m_userId = 0;      ///< 0 = nobody logged in.

    bool createSchema();
    bool migrateSchema();
    void setError(const QString& context, const QString& detail);
};

#endif // FINANCIAL_ASSISTANT_EXPENSEREPOSITORY_H
