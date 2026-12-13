#include "game.h"
#include <QRandomGenerator>
#include <QUrl>
#include <QCoreApplication>
#include <QVBoxLayout>
#include <QIcon>
#include <QSize>

Game::Game(QWidget *parent)
    : QMainWindow{parent}
{
    setWindowTitle("Приложение с кнопкой");
    resize(640, 480);
    setStyleSheet("background-color: #202020;");

    // Central widget
    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    // Message label
    messageText = new QLabel("Нажми на кнопку");
    messageText->setAlignment(Qt::AlignCenter);
    messageText->setStyleSheet("color: white; font-size: 24px;");

    // Main button
    button = new QPushButton("Нажать", this);
    button->setFixedSize(180, 60);
    button->setStyleSheet(
        "QPushButton {"
        "   background-color: #4CAF50;"
        "   color: white;"
        "   font-size: 22px;"
        "   border: none;"
        "   border-radius: 10px;"
        "}"
        "QPushButton:pressed {"
        "   background-color: #3e8e41;"
        "}"
        );

    // Click sound
    clickSound = new QSoundEffect(this);
    clickSound->setSource(QUrl::fromLocalFile(
        QCoreApplication::applicationDirPath() + "/clicksound.wav"
        ));
    clickSound->setVolume(0.3f);

    // Wakeup sound
    wakeup = new QMediaPlayer(this);
    audioOutput = new QAudioOutput(this);
    wakeup->setAudioOutput(audioOutput);
    audioOutput->setVolume(1);
    wakeup->setSource(QUrl::fromLocalFile(
        QCoreApplication::applicationDirPath() + "/wakeup.mp3"
        ));

    // Timer button
    timerButton = new QPushButton("", this);
    timerButton->setFixedSize(60, 60);
    timerButton->setIcon(QIcon("timer.png"));
    timerButton->setIconSize(QSize(32, 32));
    timerButton->setStyleSheet(
        "QPushButton {"
        "   background-color: #4CAF50;"
        "   color: white;"
        "   font-size: 22px;"
        "   border: none;"
        "   border-radius: 10px;"
        "}"
        "QPushButton:pressed {"
        "   background-color: #3e8e41;"
        "}"
        );

    // Timers
    gameTimer = new QTimer(this);
    gameTimer->setSingleShot(true);

    tickTimer = new QTimer(this);

    // Timer label
    timertext = new QLabel("Нажмите на таймер, чтобы начать");
    timertext->setAlignment(Qt::AlignCenter);
    timertext->setStyleSheet("color: white; font-size: 24px;");

    // Layout
    QVBoxLayout *layout = new QVBoxLayout(centralWidget);
    layout->addStretch();
    layout->addWidget(messageText, 0, Qt::AlignHCenter);
    layout->addSpacing(30);
    layout->addWidget(timertext, 0, Qt::AlignHCenter);
    layout->addStretch();

    // Position buttons manually (they won't be in layout)
    button->setParent(centralWidget);
    button->move(230, 300);
    timerButton->setParent(centralWidget);

    // Connections
    connect(button, &QPushButton::clicked, this, &Game::onButtonClicked);
    connect(timerButton, &QPushButton::clicked, this, &Game::onTimerButtonClicked);
    connect(tickTimer, &QTimer::timeout, this, &Game::onTickTimer);
    connect(gameTimer, &QTimer::timeout, this, &Game::onGameTimer);
}

Game::~Game()
{
}

void Game::onButtonClicked()
{
    qDebug() << "Кнопка была нажата";
    clickSound->play();
    ++f;

    a1 = QRandomGenerator::global()->bounded(256);
    b2 = QRandomGenerator::global()->bounded(256);
    c3 = QRandomGenerator::global()->bounded(256);
    int y1 = QRandomGenerator::global()->bounded(420);
    int x1 = QRandomGenerator::global()->bounded(460);

    button->setStyleSheet(
        "QPushButton {"
        "   background-color: rgb(" + QString::number(a1) + ", " + QString::number(b2) + ", " + QString::number(c3) + ");"
                                                                                          "   color: white;"
                                                                                          "   font-size: 22px;"
                                                                                          "   border: none;"
                                                                                          "   border-radius: " + QString::number(x1) + "px;"
                                "}"
                                "QPushButton:pressed {"
                                "   background-color: #3e8e41;"
                                "}"
        );
    button->move(x1, y1);

    messageText->setText("Кнопка нажата! " + QString::number(f));
}

void Game::onTimerButtonClicked()
{
    f = 0;
    time = roundDurationSeconds;
    button->setEnabled(true);
    timerButton->setEnabled(false);
    messageText->setText("Счёт: 0");
    timertext->setText("Время: " + QString::number(time));

    button->move(310, 280);

    tickTimer->start(1000);
    gameTimer->start(roundDurationSeconds * 1000);
}

void Game::onTickTimer()
{
    --time;

    if (time > 0) {
        timertext->setText("Время: " + QString::number(time));
    } else {
        tickTimer->stop();
        timertext->setText("Время вышло");
    }
}

void Game::onGameTimer()
{
    button->setEnabled(false);
    timerButton->setEnabled(true);
    tickTimer->stop();
    timertext->setText("Время вышло");
    wakeup->play();
}