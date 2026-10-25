#ifndef SIGN_UP_H
#define SIGN_UP_H


#include <QWidget>

class QLineEdit;

class Sign_up : public QWidget
{

public:
    explicit Sign_up(QWidget *parent = nullptr);

private:
    QLineEdit *login;
    QLineEdit *password;
    QLineEdit *repeat;

    void whenTapped();
    void ret_button();

};

#endif // SIGN_UP_H
