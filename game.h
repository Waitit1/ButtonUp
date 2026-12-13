#ifndef GAME_H
#define GAME_H

#include <QMainWindow>
#include <QPushButton>
#include <QLabel>
#include <QTimer>
#include <QSoundEffect>
#include <QMediaPlayer>
#include <QAudioOutput>

class Game : public QMainWindow
{

public:
    explicit Game(QWidget *parent = nullptr);
    ~Game();

private slots:
    void onButtonClicked();
    void onTimerButtonClicked();
    void onTickTimer();
    void onGameTimer();

private:
    static constexpr int roundDurationSeconds = 30;
    int f = 0;
    int time = roundDurationSeconds;
    int a1, b2, c3;

    QPushButton *button;
    QPushButton *timerButton;
    QLabel *messageText;
    QLabel *timertext;
    QTimer *gameTimer;
    QTimer *tickTimer;
    QSoundEffect *clickSound;
    QMediaPlayer *wakeup;
    QAudioOutput *audioOutput;
};

#endif // GAME_H