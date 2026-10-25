#ifndef DATABASE_H
#define DATABASE_H

#include <QSqlDatabase>
#include <QString>

// Подключение к базе данных SQLite (db.db).
// Класс является Singleton: во всём приложении используется одно соединение.
class Database
{
public:
    static Database &instance();

    // Открывает базу данных. Если path пустой, берётся db.db рядом с .exe.
    bool connect(const QString &path = QString());
    void disconnect();

    QSqlDatabase db() const;

    // Сохраняет пользователя после успешной регистрации.
    bool saveUser(const QString &login, const QString &password);

    // Проверяет логин и пароль по таблице accounts.
    bool authenticate(const QString &login, const QString &password) const;

    // Проверяет, занят ли логин.
    bool userExists(const QString &login) const;

    // Меняет пароль пользователя с указанным логином.
    bool updatePassword(const QString &login, const QString &newPassword);

private:
    Database() = default;
    ~Database();

    Database(const Database &) = delete;
    Database &operator=(const Database &) = delete;

    // Создаёт таблицу accounts, если её ещё нет.
    bool createTables();

    QSqlDatabase m_db;
};

#endif // DATABASE_H
