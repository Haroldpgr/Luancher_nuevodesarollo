#include "ServerListItemWidget.h"
#include <QPixmap> // For placeholder icon
#include <QDebug>  // For qInfo, if used

ServerListItemWidget::ServerListItemWidget(const QString &name,
                                           const QString &description,
                                           const QString &ip,
                                           int port,
                                           // const QString &iconPath,
                                           QWidget *parent)
    : QWidget(parent),
      m_name(name),
      m_description(description),
      m_ip(ip),
      m_port(port)
      // m_iconPath(iconPath)
      {
    setupUi();
    connect(joinServerBtn, &QPushButton::clicked, this, &ServerListItemWidget::onInternalJoinServerClicked);
}

ServerListItemWidget::~ServerListItemWidget() {}

void ServerListItemWidget::setupUi() {
    mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(15);

    serverIconLabel = new QLabel(this);
    QPixmap placeholderIcon(64, 64);
    placeholderIcon.fill(Qt::darkCyan); // Different color for server placeholder
    QLabel *placeholderText = new QLabel("Icon", serverIconLabel);
    placeholderText->setAlignment(Qt::AlignCenter);
    QVBoxLayout* iconLayout = new QVBoxLayout(serverIconLabel);
    iconLayout->addWidget(placeholderText);
    serverIconLabel->setLayout(iconLayout);
    // Corrected line: SetPixmap should be on serverIconLabel directly
    serverIconLabel->setPixmap(placeholderIcon.scaled(48, 48, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    serverIconLabel->setFixedSize(48, 48);
    serverIconLabel->setStyleSheet("border: 1px solid #555; border-radius: 5px;");
    mainLayout->addWidget(serverIconLabel);

    textLayout = new QVBoxLayout();
    textLayout->setSpacing(5);

    serverNameLabel = new QLabel(m_name, this);
    serverNameLabel->setStyleSheet("font-size: 17px; font-weight: bold; color: #2ecc71;"); // Greenish for server name

    serverDescriptionLabel = new QLabel(m_description, this);
    serverDescriptionLabel->setWordWrap(true);
    serverDescriptionLabel->setStyleSheet("font-size: 13px;");

    textLayout->addWidget(serverNameLabel);
    textLayout->addWidget(serverDescriptionLabel);
    textLayout->addStretch();
    mainLayout->addLayout(textLayout, 1); // Text layout takes more space

    joinServerBtn = new QPushButton("Unirse al Servidor", this);
    joinServerBtn->setObjectName("joinButton"); // For specific styling if needed
    joinServerBtn->setStyleSheet("padding: 8px 12px; font-size: 14px; background-color: #27ae60; color: white; border-radius: 5px;");
    joinServerBtn->setMinimumWidth(120);


    // Add button to a QVBoxLayout to control its alignment if desired, or directly to mainLayout
    QVBoxLayout* buttonContainerLayout = new QVBoxLayout();
    buttonContainerLayout->addWidget(joinServerBtn);
    buttonContainerLayout->addStretch(); // Pushes button up if vertical space allows
    buttonContainerLayout->setAlignment(Qt::AlignTop); // Align button to the top of its vertical space


    mainLayout->addLayout(buttonContainerLayout); // Add the container for the button

    this->setLayout(mainLayout);
    setMinimumHeight(80); // Ensure enough height
}

void ServerListItemWidget::onInternalJoinServerClicked() {
    emit joinServerClicked(m_name, m_ip, m_port);
}
