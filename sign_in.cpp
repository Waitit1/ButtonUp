#include "sign_in.h"
#include "database.h"
#include "game.h"
#include "reset_password.h"
#include "sign_up.h"

#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>
#include <QLabel>
#include <QFont>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QMessageBox>

Sign_in::Sign_in(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle("Вход");
    resize(600, 440);

    setStyleSheet(
        "QWidget { background-color: #202020; color: white; font-size: 16px; }"
        "QLineEdit { background-color: #303030; color: white; padding: 8px; border-radius: 6px; }"
        "QPushButton { background-color: #4CAF50; color: white; padding: 10px; border: none; border-radius: 8px; }"
        "QPushButton:pressed { background-color: #3e8e41; }"
        );

    QLabel *title = new QLabel("Вход в приложение", this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 22px; font-weight: bold;");

    login = new QLineEdit(this);
    login->setPlaceholderText("Введите почту");

    password = new QLineEdit(this);
    password->setPlaceholderText("Введите пароль");
    password->setEchoMode(QLineEdit::Password);

    QToolButton *showPassword = new QToolButton(this);
    showPassword->setText(QStringLiteral("👁"));
    showPassword->setCheckable(true);
    showPassword->setToolTip("Показать пароль");
    showPassword->setAccessibleName("Показать пароль");
    showPassword->setCursor(Qt::PointingHandCursor);
    showPassword->setStyleSheet(
        "QToolButton { background-color: #303030; color: white; padding: 8px; border: none; border-radius: 6px; }"
        "QToolButton:checked { background-color: #4CAF50; }"
    );
    connect(showPassword, &QToolButton::toggled, this, [this, showPassword](bool visible) {
        password->setEchoMode(visible ? QLineEdit::Normal : QLineEdit::Password);
        const QString label = visible ? QStringLiteral("Скрыть пароль") : QStringLiteral("Показать пароль");
        showPassword->setToolTip(label);
        showPassword->setAccessibleName(label);
    });

    QHBoxLayout *passwordRow = new QHBoxLayout();
    passwordRow->addWidget(password, 1);
    passwordRow->addWidget(showPassword);

    QPushButton *button = new QPushButton("Войти", this);
    QPushButton *reg_button = new QPushButton("Зарегистрироваться", this);

    QPushButton *forgot_button = new QPushButton("Забыли пароль?", this);
    forgot_button->setFlat(true);
    forgot_button->setCursor(Qt::PointingHandCursor);
    forgot_button->setToolTip("Восстановить пароль по почте");
    forgot_button->setStyleSheet(
        "QPushButton { background-color: transparent; color: #8BC34A; border: none; padding: 4px; font-size: 14px; }"
        "QPushButton:hover { color: #AED581; }"
        "QPushButton:pressed { color: #689F38; }"
        );
    QFont forgot_font = forgot_button->font();
    forgot_font.setUnderline(true);
    forgot_button->setFont(forgot_font);

    QFormLayout *formLayout = new QFormLayout();
    formLayout->addRow("Почта:", login);
    formLayout->addRow("Пароль:", passwordRow);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(title);
    layout->addLayout(formLayout);
    layout->addWidget(forgot_button, 0, Qt::AlignRight);
    layout->addWidget(button);
    layout->addWidget(reg_button);


    connect(button, &QPushButton::clicked, this, &Sign_in::whenTapped);
    connect(reg_button, &QPushButton::clicked, this, &Sign_in::openReg);
    connect(forgot_button, &QPushButton::clicked, this, &Sign_in::openForgotPassword);
    connect(password, &QLineEdit::returnPressed, this, &Sign_in::whenTapped);
}

void Sign_in::openForgotPassword()
{
    Reset_password dialog(this);
    dialog.exec();
}
void Sign_in::openReg()
{
        Sign_up *window = new Sign_up();
        window->setAttribute(Qt::WA_DeleteOnClose);
        window->show();
        close();
}

void Sign_in::whenTapped()
{
    const QString loginText = login->text().trimmed();

    if (loginText.isEmpty() || password->text().isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите почту и пароль");
        return;
    }

    if (!Database::instance().authenticate(loginText, password->text())) {
        QMessageBox::critical(this, "Ошибка", "Неверная почта или пароль");
        return;
    }

    Game *window = new Game();
    window->setAttribute(Qt::WA_DeleteOnClose);
    window->show();
    close();
}
