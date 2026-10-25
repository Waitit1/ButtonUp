#include "verification_code.h"

#include <QRandomGenerator>

QString VerificationCode::generate(const QString &email)
{
    m_email = email;
    m_code = QStringLiteral("%1").arg(
        QRandomGenerator::system()->bounded(1000000), 6, 10, QLatin1Char('0'));
    m_expiresAt = QDateTime::currentDateTimeUtc().addSecs(LifetimeSeconds);
    m_attemptsLeft = MaxAttempts;
    return m_code;
}

bool VerificationCode::verify(const QString &email, const QString &code)
{
    if (email != m_email || m_code.isEmpty() || !isActive())
        return false;

    if (code.trimmed() != m_code) {
        --m_attemptsLeft;
        if (m_attemptsLeft <= 0)
            clear();
        return false;
    }

    clear();
    return true;
}

bool VerificationCode::isActive() const
{
    return !m_code.isEmpty() && m_attemptsLeft > 0
           && QDateTime::currentDateTimeUtc() < m_expiresAt;
}

int VerificationCode::attemptsLeft() const
{
    return m_attemptsLeft;
}

QString VerificationCode::email() const
{
    return m_email;
}

void VerificationCode::clear()
{
    m_email.clear();
    m_code.clear();
    m_expiresAt = QDateTime();
    m_attemptsLeft = 0;
}
