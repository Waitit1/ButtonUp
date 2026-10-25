#ifndef EMAIL_SENDER_H
#define EMAIL_SENDER_H

#include <QByteArray>
#include <QObject>
#include <QString>

class QSslSocket;
class QTimer;

// Отправляет письма через SMTP. Поддерживает ssl, starttls и обычное
// соединение (none), а также авторизацию LOGIN, PLAIN или без неё.
class EmailSender : public QObject
{
    Q_OBJECT

public:
    struct Config
    {
        QString host;
        quint16 port = 0;
        QString user;
        QString password;
        QString from;
        QString security; // "ssl", "starttls" или "none"
        QString auth;     // "login", "plain" или "none"

        bool isValid(QString *error = nullptr) const;
    };

    explicit EmailSender(QObject *parent = nullptr);
    ~EmailSender() override;

    static QString configFilePath();
    static Config loadConfig();

    void sendCode(const Config &config, const QString &to, const QString &code);

signals:
    void codeSent();
    void sendFailed(const QString &error);

private:
    enum class Step
    {
        Banner,
        Ehlo,
        StartTls,
        Auth,
        AuthUser,
        AuthPassword,
        AuthPlain,
        MailFrom,
        RcptTo,
        Data,
        Body
    };

    void onEncrypted();
    void onReadyRead();
    void onSocketError();
    void onTimeout();
    void processResponse(const QByteArray &response);
    void sendCommand(const QByteArray &command);
    void sendAuth();
    void sendMailFrom();
    void sendRcptTo();
    void sendData();
    void sendBody();
    void finishSuccess();
    void fail(const QString &message);
    QByteArray buildMessage(const QString &to, const QString &code) const;

    QSslSocket *m_socket = nullptr;
    QTimer *m_timeout = nullptr;
    Config m_config;
    QString m_to;
    QString m_code;
    Step m_step = Step::Banner;
    QByteArray m_buffer;
    QByteArray m_multiline;
    bool m_tlsStarted = false;
    bool m_finished = false;
};

#endif // EMAIL_SENDER_H
