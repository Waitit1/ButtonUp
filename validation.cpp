#include "validation.h"

#include <QRegularExpression>

namespace Validation {

// Проверка ограничивает длину и не пропускает пробелы, управляющие символы,
// несколько символов '@', а также неверно оформленные домены.
bool isValidEmail(const QString &email)
{
    if (email.size() < 6 || email.size() > 254)
        return false;

    const int at = email.indexOf('@');
    if (at <= 0 || at > 64 || email.indexOf('@', at + 1) != -1)
        return false;

    static const QRegularExpression localPart(
        R"(\A[A-Za-z0-9!#$%&'*+/=?^_`{|}~-]+(?:\.[A-Za-z0-9!#$%&'*+/=?^_`{|}~-]+)*\z)");
    static const QRegularExpression domainPart(
        R"(\A(?:[A-Za-z0-9](?:[A-Za-z0-9-]{0,61}[A-Za-z0-9])?\.)+[A-Za-z]{2,63}\z)");

    return localPart.match(email.left(at)).hasMatch()
        && domainPart.match(email.mid(at + 1)).hasMatch();
}

} // namespace Validation
