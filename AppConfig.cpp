#include "AppConfig.h"

#include <QDir>
#include <QStandardPaths>

void AppConfig::initDefaults() {
    const QString dataDir =
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    QDir().mkpath(dataDir);
    m_databasePath = QDir(dataDir).filePath(QStringLiteral("expenses.db"));
}
