#include <QApplication>
#include <QMessageBox>
#include "database.h"
#include "sign_in.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    if (!Database::instance().connect()) {
        QMessageBox::critical(nullptr, "Ошибка", "Не удалось открыть базу данных db.db");
        return 1;
    }

    Sign_in *window = new Sign_in();
    window->setAttribute(Qt::WA_DeleteOnClose);
    window->show();

    const int result = app.exec();
    Database::instance().disconnect();
    return result;
}
