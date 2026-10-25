#include "email_sender.h"

#include "validation.h"

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QSettings>
#include <QSslError>
#include <QSslSocket>
#include <QTimer>
#include <QUuid>
#include <QDebug>

namespace {

QByteArray base64(const QByteArray &data)
{
    return data.toBase64();
}

QString defaultSecurity()
{
    return QStringLiteral("ssl");
}

quint16 defaultPort(const QString &security)
{
    if (security == QStringLiteral("ssl"))
        return 465;
    if (security == QStringLiteral("starttls"))
        return 587;
    return 25;
}

} // namespace

EmailSender::EmailSender(QObject *parent)
    : QObject(parent)
    , m_timeout(new QTimer(this))
{
    m_timeout->setSingleShot(true);
    m_timeout->setInterval(30000);
    connect(m_timeout, &QTimer::timeout, this, &EmailSender::onTimeout);
}

EmailSender::~EmailSender()
{
    if (m_socket) {
        m_socket->abort();
        m_socket->deleteLater();
    }
}

QString EmailSender::configFilePath()
{
    const QString appPath =
        QDir(QCoreApplication::applicationDirPath()).filePath(QStringLiteral("smtp.ini"));
    if (QFileInfo::exists(appPath))
        return appPath;

    const QString currentPath =
        QDir::current().filePath(QStringLiteral("smtp.ini"));
    if (QFileInfo::exists(currentPath))
        return currentPath;

    return appPath;
}

EmailSender::Config EmailSender::loadConfig()
{
    const QSettings settings(configFilePath(), QSettings::IniFormat);

    auto value = [&settings](const char *envName, const char *key,
                             const QString &defaultValue = QString()) {
        const QString envValue = qEnvironmentVariable(envName);
        if (!envValue.isEmpty())
            return envValue;
        return settings.value(QString::fromLatin1(key), defaultValue).toString();
    };

    Config config;
    config.host = value("BUTTONUP_SMTP_HOST", "SMTP/host").trimmed();
    config.security =
        value("BUTTONUP_SMTP_SECURITY", "SMTP/security", defaultSecurity())
            .trimmed()
            .toLower();

    bool portOk = false;
    const int configuredPort =
        value("BUTTONUP_SMTP_PORT", "SMTP/port").toInt(&portOk);
    config.port = (portOk && configuredPort > 0 && configuredPort <= 65535)
                      ? static_cast<quint16>(configuredPort)
                      : defaultPort(config.security);

    config.user = value("BUTTONUP_SMTP_USER", "SMTP/user").trimmed();
    config.password = value("BUTTONUP_SMTP_PASSWORD", "SMTP/password");
    config.from = value("BUTTONUP_SMTP_FROM", "SMTP/from").trimmed();
    config.auth = value("BUTTONUP_SMTP_AUTH", "SMTP/auth").trimmed().toLower();

    if (config.auth.isEmpty())
        config.auth = config.user.isEmpty() ? QStringLiteral("none")
                                            : QStringLiteral("login");
    if (config.from.isEmpty())
        config.from = config.user;

    return config;
}

bool EmailSender::Config::isValid(QString *error) const
{
    auto setError = [error](const QString &text) {
        if (error)
            *error = text;
        return false;
    };

    if (host.isEmpty())
        return setError(QStringLiteral("не задан SMTP-сервер (host)"));
    if (port == 0)
        return setError(QStringLiteral("не задан порт SMTP-сервера (port)"));
    if (security != QStringLiteral("ssl")
        && security != QStringLiteral("starttls")
        && security != QStringLiteral("none")) {
        return setError(
            QStringLiteral("security должен быть ssl, starttls или none"));
    }
    if (from.isEmpty())
        return setError(QStringLiteral("не задан адрес отправителя (from)"));
    if (!Validation::isValidEmail(from))
        return setError(QStringLiteral("адрес отправителя (from) некорректен"));
    if (auth != QStringLiteral("none") && auth != QStringLiteral("login")
        && auth != QStringLiteral("plain")) {
        return setError(QStringLiteral("auth должен быть login, plain или none"));
    }
    if (auth != QStringLiteral("none")
        && (user.isEmpty() || password.isEmpty())) {
        return setError(QStringLiteral("не заданы user и password для SMTP"));
    }
    if (security != QStringLiteral("none") && !QSslSocket::supportsSsl())
        return setError(QStringLiteral("в Qt не найден TLS-бэкенд"));

    return true;
}

void EmailSender::sendCode(const Config &config, const QString &to,
                           const QString &code)
{
    if (m_socket) {
        m_socket->abort();
        m_socket->deleteLater();
        m_socket = nullptr;
    }

    m_config = config;
    m_to = to;
    m_code = code;
    m_buffer.clear();
    m_multiline.clear();
    m_step = Step::Banner;
    m_tlsStarted = config.security == QStringLiteral("ssl");
    m_finished = false;

    m_socket = new QSslSocket(this);
    connect(m_socket, &QSslSocket::encrypted, this, &EmailSender::onEncrypted);
    connect(m_socket, &QSslSocket::readyRead, this, &EmailSender::onReadyRead);
    connect(m_socket, &QSslSocket::errorOccurred, this, &EmailSender::onSocketError);
    connect(m_socket, &QSslSocket::sslErrors, this,
            [this](const QList<QSslError> &errors) {
                if (m_finished)
                    return;
                QStringList messages;
                for (const QSslError &error : errors)
                    messages.append(error.errorString());
                fail(QStringLiteral("Ошибка TLS: %1").arg(messages.join(QStringLiteral("; "))));
            });

    m_timeout->start();

    if (config.security == QStringLiteral("ssl"))
        m_socket->connectToHostEncrypted(config.host, config.port);
    else
        m_socket->connectToHost(config.host, config.port);
}

void EmailSender::onEncrypted()
{
    // Для STARTTLS после шифрования нужно заново поздороваться с сервером.
    if (m_config.security == QStringLiteral("starttls") && !m_tlsStarted) {
        m_tlsStarted = true;
        sendCommand(QByteArrayLiteral("EHLO buttonup"));
        m_step = Step::Ehlo;
    }
}

void EmailSender::onReadyRead()
{
    if (!m_socket)
        return;

    m_buffer.append(m_socket->readAll());

    while (true) {
        const int lineEnd = m_buffer.indexOf("\r\n");
        if (lineEnd < 0)
            break;

        const QByteArray line = m_buffer.left(lineEnd);
        m_buffer.remove(0, lineEnd + 2);

        if (!m_multiline.isEmpty()) {
            m_multiline.append(line).append('\n');
            if ((line.size() >= 4 && line.at(3) == ' ')
                || line.size() == 3) {
                const QByteArray response = m_multiline;
                m_multiline.clear();
                processResponse(response);
                if (m_finished)
                    return;
            }
            continue;
        }

        if (line.size() >= 4 && line.at(3) == '-') {
            m_multiline = line + '\n';
            continue;
        }

        processResponse(line + '\n');
        if (m_finished)
            return;
    }
}

void EmailSender::onSocketError()
{
    if (m_finished || !m_socket)
        return;
    fail(QStringLiteral("Ошибка соединения с SMTP-сервером: %1")
             .arg(m_socket->errorString()));
}

void EmailSender::onTimeout()
{
    fail(QStringLiteral("SMTP-сервер не ответил вовремя"));
}

void EmailSender::processResponse(const QByteArray &response)
{
    if (m_finished)
        return;

    bool codeOk = false;
    const int code = response.left(3).toInt(&codeOk);
    const QString serverText = QString::fromUtf8(response).trimmed();

    if (!codeOk) {
        fail(QStringLiteral("Некорректный ответ SMTP-сервера: %1").arg(serverText));
        return;
    }

    auto unexpected = [&]() {
        fail(QStringLiteral("SMTP-сервер вернул ошибку: %1").arg(serverText));
    };

    switch (m_step) {
    case Step::Banner:
        if (code != 220)
            return unexpected();
        sendCommand(QByteArrayLiteral("EHLO buttonup"));
        m_step = Step::Ehlo;
        break;

    case Step::Ehlo:
        if (code != 250)
            return unexpected();
        if (m_config.security == QStringLiteral("starttls") && !m_tlsStarted) {
            sendCommand(QByteArrayLiteral("STARTTLS"));
            m_step = Step::StartTls;
        } else if (m_config.auth != QStringLiteral("none")) {
            sendAuth();
        } else {
            sendMailFrom();
        }
        break;

    case Step::StartTls:
        if (code != 220)
            return unexpected();
        m_timeout->start();
        m_socket->startClientEncryption();
        break;

    case Step::Auth:
        if (m_config.auth == QStringLiteral("login")) {
            if (code != 334)
                return unexpected();
            sendCommand(base64(m_config.user.toUtf8()));
            m_step = Step::AuthUser;
        } else {
            if (code == 235) {
                sendMailFrom();
            } else if (code == 334) {
                QByteArray token;
                token.append('\0');
                token.append(m_config.user.toUtf8());
                token.append('\0');
                token.append(m_config.password.toUtf8());
                sendCommand(base64(token));
                m_step = Step::AuthPlain;
            } else {
                return unexpected();
            }
        }
        break;

    case Step::AuthUser:
        if (code != 334)
            return unexpected();
        sendCommand(base64(m_config.password.toUtf8()));
        m_step = Step::AuthPassword;
        break;

    case Step::AuthPassword:
    case Step::AuthPlain:
        if (code != 235)
            return unexpected();
        sendMailFrom();
        break;

    case Step::MailFrom:
        if (code != 250)
            return unexpected();
        sendRcptTo();
        break;

    case Step::RcptTo:
        if (code != 250 && code != 251)
            return unexpected();
        sendData();
        break;

    case Step::Data:
        if (code != 354)
            return unexpected();
        sendBody();
        break;

    case Step::Body:
        if (code != 250)
            return unexpected();
        finishSuccess();
        break;
    }
}

void EmailSender::sendCommand(const QByteArray &command)
{
    if (!m_socket || m_finished)
        return;
    m_socket->write(command);
    m_socket->write("\r\n");
    m_socket->flush();
    m_timeout->start();
}

void EmailSender::sendAuth()
{
    if (m_config.auth == QStringLiteral("login")) {
        sendCommand(QByteArrayLiteral("AUTH LOGIN"));
        m_step = Step::Auth;
        return;
    }

    QByteArray token;
    token.append('\0');
    token.append(m_config.user.toUtf8());
    token.append('\0');
    token.append(m_config.password.toUtf8());
    sendCommand(QByteArrayLiteral("AUTH PLAIN ") + base64(token));
    m_step = Step::Auth;
}

void EmailSender::sendMailFrom()
{
    sendCommand("MAIL FROM:<" + m_config.from.toUtf8() + ">");
    m_step = Step::MailFrom;
}

void EmailSender::sendRcptTo()
{
    sendCommand("RCPT TO:<" + m_to.toUtf8() + ">");
    m_step = Step::RcptTo;
}

void EmailSender::sendData()
{
    sendCommand(QByteArrayLiteral("DATA"));
    m_step = Step::Data;
}

void EmailSender::sendBody()
{
    if (!m_socket)
        return;

    QByteArray message = buildMessage(m_to, m_code);
    if (!message.endsWith("\r\n"))
        message.append("\r\n");
    message.append(".\r\n");

    m_socket->write(message);
    m_socket->flush();
    m_timeout->start();
    m_step = Step::Body;
}

void EmailSender::finishSuccess()
{
    if (m_finished)
        return;
    m_finished = true;
    m_timeout->stop();

    if (m_socket) {
        m_socket->write("QUIT\r\n");
        m_socket->flush();
        m_socket->disconnectFromHost();
        m_socket->deleteLater();
        m_socket = nullptr;
    }

    emit codeSent();
}

void EmailSender::fail(const QString &message)
{
    if (m_finished)
        return;
    m_finished = true;
    m_timeout->stop();

    if (m_socket) {
        m_socket->disconnect(this);
        m_socket->abort();
        m_socket->deleteLater();
        m_socket = nullptr;
    }

    emit sendFailed(message);
}

QByteArray EmailSender::buildMessage(const QString &to, const QString &code) const
{
    const QByteArray subject =
        QStringLiteral("Код восстановления пароля").toUtf8().toBase64();
    const QString date = QLocale::c().toString(
                             QDateTime::currentDateTimeUtc(),
                             QStringLiteral("ddd, dd MMM yyyy HH:mm:ss"))
                         + QStringLiteral(" +0000");
    const QString messageId = QStringLiteral("<%1@buttonup>")
                                  .arg(QUuid::createUuid().toString(
                                      QUuid::WithoutBraces));

    const QString text = QStringLiteral(
        "Здравствуйте!\r\n\r\n"
        "Вы запросили восстановление пароля в приложении ButtonUp.\r\n"
        "Код подтверждения: %1\r\n\r\n"
        "Код действует 10 минут. Если вы не запрашивали смену пароля, "
        "просто проигнорируйте это письмо.\r\n").arg(code);

    const QByteArray encodedBody = text.toUtf8().toBase64();
    QByteArray wrappedBody;
    for (int i = 0; i < encodedBody.size(); i += 76)
        wrappedBody.append(encodedBody.mid(i, 76)).append("\r\n");

    QByteArray message;
    message.append("From: <").append(m_config.from.toUtf8()).append(">\r\n");
    message.append("To: <").append(to.toUtf8()).append(">\r\n");
    message.append("Subject: =?UTF-8?B?").append(subject).append("?=\r\n");
    message.append("Date: ").append(date.toUtf8()).append("\r\n");
    message.append("Message-ID: ").append(messageId.toUtf8()).append("\r\n");
    message.append("MIME-Version: 1.0\r\n");
    message.append("Content-Type: text/plain; charset=UTF-8\r\n");
    message.append("Content-Transfer-Encoding: base64\r\n");
    message.append("\r\n");
    message.append(wrappedBody);

    return message;
}
