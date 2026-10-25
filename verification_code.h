#ifndef VERIFICATION_CODE_H
#define VERIFICATION_CODE_H

#include <QDateTime>
#include <QString>

// Одноразовый код подтверждения для смены пароля.
// Код хранится только в памяти и живёт ограниченное время.
class VerificationCode
{
public:
    static constexpr int LifetimeSeconds = 10 * 60;
    static constexpr int MaxAttempts = 5;

    // Создаёт новый код для указанной почты и возвращает его.
    QString generate(const QString &email);

    // Проверяет код. При неверном коде уменьшает число попыток.
    bool verify(const QString &email, const QString &code);

    bool isActive() const;
    int attemptsLeft() const;
    QString email() const;
    void clear();

private:
    QString m_email;
    QString m_code;
    QDateTime m_expiresAt;
    int m_attemptsLeft = 0;
};

#endif // VERIFICATION_CODE_H
