#pragma once
#include <QDialog>
#include <QLineEdit>

class NoPremiumDialog : public QDialog {
    Q_OBJECT
public:
    NoPremiumDialog(QWidget *parent = nullptr);
    QString getUsername() const;

private:
    QLineEdit *usernameEdit;
};