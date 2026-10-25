#ifndef SIGN_IN_H
#define SIGN_IN_H

#include <QWidget>

class QLineEdit;

class Sign_in : public QWidget
{

public:
    explicit Sign_in(QWidget *parent = nullptr);

private:
    QLineEdit *login;
    QLineEdit *password;
    void whenTapped();
    void openReg();
    void openForgotPassword();

};

#endif // SIGN_IN_H
