#ifndef VALIDATION_H
#define VALIDATION_H

#include <QString>

namespace Validation {

// Проверяет, что строка является корректным адресом электронной почты.
bool isValidEmail(const QString &email);

} // namespace Validation

#endif // VALIDATION_H
