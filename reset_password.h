#ifndef RESET_PASSWORD_H
#define RESET_PASSWORD_H

#include <QDialog>

#include "verification_code.h"

class QLabel;
class QLineEdit;
class QPushButton;
class QTimer;
class EmailSender;

class Reset_password : public QDialog
{
public:
    explicit Reset_password(QWidget *parent = nullptr);

private:
    void sendCode();
    void resetPassword();
    void onCodeSent();
    void onSendFailed(const QString &error);
    void onCooldownTick();
    void setCodeStageEnabled(bool enabled);
    void resetToEmailStage(const QString &message);

    EmailSender *mailer;
    VerificationCode verification;

    QLineEdit *email;
    QLineEdit *code;
    QLineEdit *password;
    QLineEdit *repeat;
    QLabel *status;
    QPushButton *send_button;
    QPushButton *save_button;
    QTimer *cooldown_timer;

    int cooldown_left = 0;
    bool sending = false;
};

#endif // RESET_PASSWORD_H
