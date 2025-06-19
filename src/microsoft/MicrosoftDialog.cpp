#include "MicrosoftDialog.h"
#include <QVBoxLayout>
#include <QLabel>
#include <QPushButton>

MicrosoftDialog::MicrosoftDialog(QWidget *parent) : QDialog(parent) {
    setWindowTitle("Añadir cuenta de Microsoft");
    setFixedSize(350, 400);

    QVBoxLayout *layout = new QVBoxLayout(this);

    QPushButton *loginBtn = new QPushButton("Iniciar sesión con Microsoft", this);
    layout->addWidget(loginBtn);

    layout->addSpacing(10);
    layout->addWidget(new QLabel("<hr>", this));

    QLabel *qrLabel = new QLabel(this);
    qrLabel->setText("[Aquí iría el QR]");
    qrLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(qrLabel);

    QLabel *codeLabel = new QLabel("<h2 style='letter-spacing:8px;'>T4EGS9U4</h2>", this);
    codeLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(codeLabel);

    QLabel *infoLabel = new QLabel("Abra <a href='https://www.microsoft.com/link'>https://www.microsoft.com/link</a> o escanee el QR e introduzca el código anterior si es necesario.", this);
    infoLabel->setOpenExternalLinks(true);
    infoLabel->setWordWrap(true);
    infoLabel->setAlignment(Qt::AlignCenter);
    layout->addWidget(infoLabel);

    QPushButton *cancelBtn = new QPushButton("Cancelar", this);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
    layout->addWidget(cancelBtn);

    connect(loginBtn, &QPushButton::clicked, this, &QDialog::accept);
}