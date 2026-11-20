#include "sign_up.h"

#include "sign_in.h"
#include "database.h"
#include "validation.h"

#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QMessageBox>
#include <QToolButton>

Sign_up::Sign_up(QWidget *parent)
    : QWidget(parent)
{
    setWindowTitle("Регистрация");
    resize(360, 220);

    setStyleSheet(
        "QWidget { background-color: #202020; color: white; font-size: 16px; }"
        "QLineEdit { background-color: #303030; color: white; padding: 8px; border-radius: 6px; }"
        "QPushButton { background-color: #4CAF50; color: white; padding: 10px; border: none; border-radius: 8px; }"
        "QPushButton:pressed { background-color: #3e8e41; }"
        );

    QLabel *title = new QLabel("Регистрация в систему", this);
    title->setAlignment(Qt::AlignCenter);
    title->setStyleSheet("font-size: 22px; font-weight: bold;");

    login = new QLineEdit(this);
    login->setPlaceholderText("Введите почту");
    login->setMaxLength(254);

    password = new QLineEdit(this);
    password->setPlaceholderText("Введите пароль");
    password->setEchoMode(QLineEdit::Password);

    repeat = new QLineEdit(this);
    repeat->setPlaceholderText("Повторите пароль");
    repeat->setEchoMode(QLineEdit::Password);

    QPushButton *button = new QPushButton("Регистрация", this);
    QPushButton *return_button = new QPushButton("Вернуться на главную", this);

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

    QToolButton *showPassword2 = new QToolButton(this);
    showPassword2->setText(QStringLiteral("👁"));
    showPassword2->setCheckable(true);
    showPassword2->setToolTip("Показать пароль");
    showPassword2->setAccessibleName("Показать пароль");
    showPassword2->setCursor(Qt::PointingHandCursor);
    showPassword2->setStyleSheet(
        "QToolButton { background-color: #303030; color: white; padding: 8px; border: none; border-radius: 6px; }"
        "QToolButton:checked { background-color: #4CAF50; }"
        );
    connect(showPassword2, &QToolButton::toggled, this, [this, showPassword2](bool visible) {
        repeat->setEchoMode(visible ? QLineEdit::Normal : QLineEdit::Password);
        const QString label = visible ? QStringLiteral("Скрыть пароль") : QStringLiteral("Показать пароль");
        showPassword2->setToolTip(label);
        showPassword2->setAccessibleName(label);
    });

    QHBoxLayout *upPasswordRow1 = new QHBoxLayout();
    upPasswordRow1->addWidget(password, 1);
    upPasswordRow1->addWidget(showPassword);

    QHBoxLayout *upPasswordRow2 = new QHBoxLayout();
    upPasswordRow2->addWidget(repeat, 1);
    upPasswordRow2->addWidget(showPassword2);

    QFormLayout *formLayout = new QFormLayout();
    formLayout->addRow("Почта:", login);
    formLayout->addRow("Пароль:", upPasswordRow1);
    formLayout->addRow("Повторите пароль:", upPasswordRow2);

    QVBoxLayout *layout = new QVBoxLayout(this);
    layout->addWidget(title);
    layout->addLayout(formLayout);
    layout->addWidget(button);
    layout->addWidget(return_button);

    connect(button, &QPushButton::clicked, this, &Sign_up::whenTapped);
    connect(password, &QLineEdit::returnPressed, this, &Sign_up::whenTapped);
    connect(return_button, &QPushButton::clicked, this, &Sign_up::ret_button);
}

void Sign_up::ret_button()
{
    Sign_in *window = new Sign_in();
    window->setAttribute(Qt::WA_DeleteOnClose);
    window->show();
    close();
}
void Sign_up::whenTapped()
{
    const QString loginText = login->text().trimmed();
    const QString passwordText = password->text();

    if (loginText.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите логин");
        login->setFocus();
        return;
    }
    if (!Validation::isValidEmail(loginText)) {
        QMessageBox::warning(this, "Ошибка",
                             "Введите корректный адрес почты, например user@example.com");
        login->setFocus();
        return;
    }

    if (passwordText.isEmpty()) {
        QMessageBox::warning(this, "Ошибка", "Введите пароль");
        password->setFocus();
        return;
    }

    if (repeat->text() != passwordText) {
        QMessageBox::critical(this, "Ошибка", "Пароли не совпадают");
        repeat->setFocus();
        return;
    }

    Database &db = Database::instance();

    if (db.userExists(loginText)) {
        QMessageBox::warning(this, "Ошибка", "Пользователь с таким логином уже существует");
        login->setFocus();
        return;
    }

    if (!db.saveUser(loginText, passwordText)) {
        QMessageBox::critical(this, "Ошибка", "Не удалось сохранить данные регистрации");
        return;
    }

    QMessageBox::information(this, "Успех", "Регистрация окончена");
}
