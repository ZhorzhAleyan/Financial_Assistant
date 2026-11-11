#ifndef FINANCIAL_ASSISTANT_APPCONFIG_H
#define FINANCIAL_ASSISTANT_APPCONFIG_H

#include <QString>

/**
 * @brief Singleton: application-wide configuration.
 *
 * Holds settings that must be consistent across the whole program (currently
 * the database location). Uses a Meyers singleton, so creation is lazy and
 * thread-safe in C++11 and later.
 */
class AppConfig {
public:
    static AppConfig& instance() {
        static AppConfig config;
        return config;
    }

    AppConfig(const AppConfig&) = delete;
    AppConfig& operator=(const AppConfig&) = delete;

    /// Full path of the SQLite database (directory is created on first use).
    QString databasePath() const { return m_databasePath; }
    void    setDatabasePath(const QString& path) { m_databasePath = path; }

    /// Loads the default location under the user's app-data directory.
    void initDefaults();

private:
    AppConfig() { initDefaults(); }

    QString m_databasePath;
};

#endif // FINANCIAL_ASSISTANT_APPCONFIG_H
