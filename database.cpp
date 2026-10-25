#include "database.h"

#include <QCoreApplication>
#include <QDir>
#include <QSqlError>
#include <QSqlQuery>
#include <QDebug>

namespace {
const char *kConnectionName = "buttonup_connection";
}

Database &Database::instance()
{
    static Database database;
    return database;
}

Database::~Database()
{
    // После уничтожения QCoreApplication обращаться к QSqlDatabase нельзя.
    if (QCoreApplication::instance())
        disconnect();
}

bool Database::connect(const QString &path)
{
    if (m_db.isOpen())
        return true;

    const QString dbPath = path.isEmpty()
                               ? QDir(QCoreApplication::applicationDirPath()).filePath("db.db")
                               : path;

    if (QSqlDatabase::contains(kConnectionName)) {
        m_db = QSqlDatabase::database(kConnectionName);
        m_db.setDatabaseName(dbPath);
    } else {
        m_db = QSqlDatabase::addDatabase("QSQLITE", kConnectionName);
        m_db.setDatabaseName(dbPath);
    }

    if (!m_db.open()) {
        qWarning() << "Не удалось открыть базу данных:" << dbPath
                   << m_db.lastError().text();
        return false;
    }

    if (!createTables()) {
        m_db.close();
        return false;
    }

    return true;
}

void Database::disconnect()
{
    if (m_db.isOpen())
        m_db.close();
    m_db = QSqlDatabase();
    if (QSqlDatabase::contains(kConnectionName))
        QSqlDatabase::removeDatabase(kConnectionName);
}

QSqlDatabase Database::db() const
{
    return m_db;
}

bool Database::createTables()
{
    QSqlQuery query(m_db);
    const QString sql =
        "CREATE TABLE IF NOT EXISTS accounts ("
        "id INTEGER PRIMARY KEY AUTOINCREMENT, "
        "login TEXT UNIQUE NOT NULL, "
        "password TEXT NOT NULL DEFAULT (11211))";

    if (!query.exec(sql)) {
        qWarning() << "Не удалось создать таблицу accounts:" << query.lastError().text();
        return false;
    }
    return true;
}

bool Database::saveUser(const QString &login, const QString &password)
{
    if (!m_db.isOpen()) {
        qWarning() << "saveUser: база данных не открыта";
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("INSERT INTO accounts (login, password) VALUES (?, ?)");
    query.addBindValue(login);
    query.addBindValue(password);

    if (!query.exec()) {
        qWarning() << "Не удалось сохранить пользователя:" << query.lastError().text();
        return false;
    }

    return true;
}

bool Database::authenticate(const QString &login, const QString &password) const
{
    if (!m_db.isOpen()) {
        qWarning() << "authenticate: база данных не открыта";
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("SELECT 1 FROM accounts WHERE login = ? AND password = ? LIMIT 1");
    query.addBindValue(login);
    query.addBindValue(password);

    if (!query.exec()) {
        qWarning() << "Не удалось проверить пользователя:" << query.lastError().text();
        return false;
    }

    return query.next();
}

bool Database::userExists(const QString &login) const
{
    if (!m_db.isOpen()) {
        qWarning() << "userExists: база данных не открыта";
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("SELECT 1 FROM accounts WHERE login = ? LIMIT 1");
    query.addBindValue(login);

    if (!query.exec()) {
        qWarning() << "Не удалось проверить логин:" << query.lastError().text();
        return false;
    }

    return query.next();
}

bool Database::updatePassword(const QString &login, const QString &newPassword)
{
    if (!m_db.isOpen()) {
        qWarning() << "updatePassword: база данных не открыта";
        return false;
    }

    QSqlQuery query(m_db);
    query.prepare("UPDATE accounts SET password = ? WHERE login = ?");
    query.addBindValue(newPassword);
    query.addBindValue(login);

    if (!query.exec()) {
        qWarning() << "Не удалось изменить пароль:" << query.lastError().text();
        return false;
    }

    if (query.numRowsAffected() == 0) {
        qWarning() << "updatePassword: пользователь не найден" << login;
        return false;
    }

    return true;
}
