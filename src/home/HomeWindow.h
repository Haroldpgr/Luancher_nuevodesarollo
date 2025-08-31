#pragma once

#include <QWidget>
#include <QPushButton>

class HomeWindow : public QWidget {
    Q_OBJECT
public:
    explicit HomeWindow(QWidget *parent = nullptr);
    ~HomeWindow() override;

signals:
    void backRequested();

private slots:
    void onBackButtonClicked();
    void onExtraButton1Clicked();
    void onExtraButton2Clicked();
    void onPlayClicked();

private:
    void setupUI();
    void updateCenterForInstance(bool hasInstance);

    QPushButton *m_backButton = nullptr;
    QPushButton *m_extraButton1 = nullptr;
    QPushButton *m_extraButton2 = nullptr;
    QWidget     *m_centerWidget = nullptr;
};