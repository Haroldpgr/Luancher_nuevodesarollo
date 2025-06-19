#include "NoPremiumDialog.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>

NoPremiumDialog::NoPremiumDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Iniciar sesión No Premium");
    setFixedSize(300, 150);

    QVBoxLayout *layout = new QVBoxLayout(this);

    layout->addWidget(new QLabel("Nombre de usuario:", this));
    usernameEdit = new QLineEdit(this);
    layout->addWidget(usernameEdit);

    QPushButton *okBtn = new QPushButton("Aceptar", this);
    QPushButton *cancelBtn = new QPushButton("Cancelar", this);

    QHBoxLayout *btnLayout = new QHBoxLayout();
    btnLayout->addWidget(okBtn);
    btnLayout->addWidget(cancelBtn);
    layout->addLayout(btnLayout);

    connect(okBtn, &QPushButton::clicked, this, &QDialog::accept);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

QString NoPremiumDialog::getUsername() const {
    return usernameEdit->text();
}