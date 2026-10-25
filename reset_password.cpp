#include "reset_password.h"

#include "database.h"
#include "email_sender.h"
#include "validation.h"

#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QRegularExpressionValidator>
#include <QTimer>
#include <QVBoxLayout>

Reset_password::Reset_password(QWidget *parent)
    : QDialog(parent)
    , mailer(new EmailSender(this))
    , cooldown_timer(new QTimer(this))
{
    setWindowTitle("Восстановление пароля");
    setModal(true);
    resize(560, 430);

    setStyleSheet(
        "QDialog { background-color: #202020; color: white; font-size: 16px; }"
        "QLabel { color: white; }"
        "QLineEdit { background-color: #303030; color: white; padding: 8px; border-radius: 6px; }"
        "QLineEdit:disabled { color: #777777; background-color: #262626; }"
        "QPushButton { background-color: #4CAF50; color: white; padding: 10px; border: none; border-radius: 8px; }"
        "QPushButton:pressed { background-color: #3e8e41; }"
        "QPushButton:disabled { background-color: #404040; color: #888888; }"
        );

    QLabel *title = new QLabel("Восстановление пароля", this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 22px; font-weight: bold;");

    QLabel *hint = new QLabel(
        "Укажите почту, указанную при регистрации. Мы отправим на неё "
        "6-значный код. Пароль можно будет изменить только после проверки кода.",
        this);
    hint->setWordWrap(true);
    hint->setAlignment(Qt::AlignCenter);
    hint->setStyleSheet("color: #b0b0b0; font-size: 13px;");

    email = new QLineEdit(this);
    email->setPlaceholderText("Введите почту");
    email->setMaxLength(254);

    send_button = new QPushButton("Отправить код", this);
    send_button->setMinimumWidth(170);

    QHBoxLayout *emailRow = new QHBoxLayout();
    emailRow->addWidget(email, 1);
    emailRow->addWidget(send_button);

    code = new QLineEdit(this);
    code->setPlaceholderText("6-значный код из письма");
    code->setMaxLength(6);
    code->setAlignment(Qt::AlignCenter);
    code->setValidator(new QRegularExpressionValidator(
        QRegularExpression(QStringLiteral("[0-9]{0,6}")), this));

    password = new QLineEdit(this);
    password->setPlaceholderText("Введите новый пароль");
    password->setEchoMode(QLineEdit::Password);

    repeat = new QLineEdit(this);
    repeat->setPlaceholderText("Повторите новый пароль");
    repeat->setEchoMode(QLineEdit::Password);

    QFormLayout *formLayout = new QFormLayout();
    formLayout->addRow("Почта:", emailRow);
    formLayout->addRow("Код из письма:", code);
    formLayout->addRow("Новый пароль:", password);
    formLayout->addRow("Повторите пароль:", repeat);

    status = new QLabel(this);
    status->setWordWrap(true);
    status->setMinimumHeight(36);
    status->setStyleSheet("color: #b0b0b0; font-size: 13px;");

    save_button = new QPushButton("Сохранить новый пароль", this);
    QPushButton *cancel_button = new QPushButton("Отмена", this);
    cancel_button->setStyleSheet(
        "QPushButton { background-color: #404040; color: white; padding: 10px; border: none; border-radius: 8px; }"
        "QPushButton:pressed { background-color: #303030; }"
        );

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(title);
    layout->addWidget(hint);
    layout->addLayout(formLayout);
    layout->addWidget(status);
    layout->addWidget(save_button);
    layout->addWidget(cancel_button);

    setCodeStageEnabled(false);

    connect(send_button, &QPushButton::clicked, this, &Reset_password::sendCode);
    connect(save_button, &QPushButton::clicked, this, &Reset_password::resetPassword);
    connect(repeat, &QLineEdit::returnPressed, this, &Reset_password::resetPassword);
    connect(cancel_button, &QPushButton::clicked, this, &QDialog::reject);
    connect(mailer, &EmailSender::codeSent, this, &Reset_password::onCodeSent);
    connect(mailer, &EmailSender::sendFailed, this, &Reset_password::onSendFailed);
    connect(cooldown_timer, &QTimer::timeout, this, &Reset_password::onCooldownTick);

    cooldown_timer->setInterval(1000);
    email->setFocus();
}

void Reset_password::setCodeStageEnabled(bool enabled)
{
    code->setEnabled(enabled);
    password->setEnabled(enabled);
    repeat->setEnabled(enabled);
    save_button->setEnabled(enabled);
}

void Reset_password::sendCode()
{
    if (sending)
        return;

    const QString emailText = email->text().trimmed();

    if (!Validation::isValidEmail(emailText)) {
        QMessageBox::warning(this, "Ошибка",
                             "Введите корректный адрес почты, например user@example.com");
        email->setFocus();
        return;
    }

    if (!Database::instance().userExists(emailText)) {
        QMessageBox::warning(this, "Ошибка",
                             "Пользователь с такой почтой не найден");
        email->setFocus();
        return;
    }

    const EmailSender::Config config = EmailSender::loadConfig();
    QString configError;
    if (!config.isValid(&configError)) {
        QMessageBox::critical(
            this, "Почта не настроена",
            "Не удалось отправить код.\n\n" + configError
                + "\n\nЗаполните файл:\n" + EmailSender::configFilePath());
        return;
    }

    const QString codeValue = verification.generate(emailText);

    sending = true;
    cooldown_timer->stop();
    cooldown_left = 0;
    email->setEnabled(false);
    setCodeStageEnabled(false);
    code->clear();
    send_button->setEnabled(false);
    send_button->setText("Отправка...");
    status->setStyleSheet("color: #b0b0b0; font-size: 13px;");
    status->setText("Отправляем код на " + emailText + "...");

    mailer->sendCode(config, emailText, codeValue);
}

void Reset_password::onCodeSent()
{
    sending = false;

    status->setStyleSheet("color: #8BC34A; font-size: 13px;");
    status->setText("Код отправлен на " + verification.email()
                    + ". Проверьте почту.");
    setCodeStageEnabled(true);
    code->clear();
    code->setFocus();

    cooldown_left = 60;
    send_button->setEnabled(false);
    send_button->setText(QStringLiteral("Повторно через %1 с").arg(cooldown_left));
    cooldown_timer->start();
}

void Reset_password::onSendFailed(const QString &error)
{
    sending = false;
    verification.clear();
    resetToEmailStage("Не удалось отправить код. Попробуйте ещё раз.");
    QMessageBox::critical(this, "Ошибка отправки", error);
}

void Reset_password::onCooldownTick()
{
    if (cooldown_left > 0)
        --cooldown_left;

    if (cooldown_left > 0) {
        send_button->setText(QStringLiteral("Повторно через %1 с").arg(cooldown_left));
    } else {
        cooldown_timer->stop();
        send_button->setEnabled(true);
        send_button->setText("Отправить код повторно");
    }
}

void Reset_password::resetToEmailStage(const QString &message)
{
    cooldown_timer->stop();
    cooldown_left = 0;
    send_button->setEnabled(true);
    send_button->setText("Отправить код");
    email->setEnabled(true);
    setCodeStageEnabled(false);
    code->clear();
    password->clear();
    repeat->clear();
    status->setStyleSheet("color: #e57373; font-size: 13px;");
    status->setText(message);
}

void Reset_password::resetPassword()
{
    const QString emailText = email->text().trimmed();
    const QString codeText = code->text().trimmed();
    const QString passwordText = password->text();

    static const QRegularExpression codePattern(
        QStringLiteral("\\A[0-9]{6}\\z"));
    if (!codePattern.match(codeText).hasMatch()) {
        status->setStyleSheet("color: #e57373; font-size: 13px;");
        status->setText("Введите 6-значный код из письма.");
        code->setFocus();
        code->selectAll();
        return;
    }

    if (passwordText.isEmpty()) {
        status->setStyleSheet("color: #e57373; font-size: 13px;");
        status->setText("Введите новый пароль.");
        password->setFocus();
        return;
    }

    if (repeat->text() != passwordText) {
        status->setStyleSheet("color: #e57373; font-size: 13px;");
        status->setText("Пароли не совпадают.");
        repeat->setFocus();
        return;
    }

    if (emailText != verification.email()) {
        verification.clear();
        resetToEmailStage("Почта изменилась. Запросите новый код.");
        return;
    }

    if (!verification.isActive()) {
        verification.clear();
        resetToEmailStage("Срок действия кода истёк. Запросите новый код.");
        return;
    }

    if (!verification.verify(emailText, codeText)) {
        if (verification.isActive()) {
            status->setStyleSheet("color: #e57373; font-size: 13px;");
            status->setText(QStringLiteral("Неверный код. Осталось попыток: %1.")
                                .arg(verification.attemptsLeft()));
            code->selectAll();
            code->setFocus();
        } else {
            resetToEmailStage("Код больше не действует. Запросите новый код.");
        }
        return;
    }

    if (!Database::instance().updatePassword(emailText, passwordText)) {
        QMessageBox::critical(this, "Ошибка", "Не удалось изменить пароль");
        return;
    }

    QMessageBox::information(this, "Готово",
                             "Пароль изменён. Войдите с новым паролем.");
    accept();
}
