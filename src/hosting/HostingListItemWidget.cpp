#include "HostingListItemWidget.h"
#include <QPixmap>
#include <QDesktopServices> // Will be used by parent or if actions are here
#include <QUrl>            // Will be used by parent or if actions are here
#include <QDebug>

HostingListItemWidget::HostingListItemWidget(const QString &name,
                                           const QString &description,
                                           const QString &logoPath,
                                           const QString &infoUrl,
                                           const QString &servicesUrl,
                                           QWidget *parent)
    : QWidget(parent),
      m_name(name),
      m_description(description),
      m_logoPath(logoPath),
      m_infoUrl(infoUrl),
      m_servicesUrl(servicesUrl) {
    setupUi();

    connect(viewMoreInfoBtn, &QPushButton::clicked, this, &HostingListItemWidget::onInternalViewMoreInfoClicked);
    connect(viewServicesBtn, &QPushButton::clicked, this, &HostingListItemWidget::onInternalViewServicesClicked);
}

HostingListItemWidget::~HostingListItemWidget() {}

void HostingListItemWidget::setupUi() {
    mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(10, 10, 10, 10);
    mainLayout->setSpacing(15);

    logoLabel = new QLabel(this);
    QPixmap logoPixmap(m_logoPath); // Attempt to load logo from path
    if (logoPixmap.isNull()) {
        logoPixmap = QPixmap(80, 80); // Placeholder if logo not found
        logoPixmap.fill(Qt::darkGray);
        QLabel *placeholderText = new QLabel("Logo", logoLabel); // Add "Logo" text to placeholder
        placeholderText->setAlignment(Qt::AlignCenter);
        QVBoxLayout *logoPlaceholderLayout = new QVBoxLayout(logoLabel);
        logoPlaceholderLayout->addWidget(placeholderText);
        logoLabel->setLayout(logoPlaceholderLayout);
    }
    logoLabel->setPixmap(logoPixmap.scaled(80, 80, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    logoLabel->setFixedSize(80, 80);
    logoLabel->setStyleSheet("border: 1px solid #444; border-radius: 5px;"); // Simple border
    mainLayout->addWidget(logoLabel);

    textLayout = new QVBoxLayout();
    textLayout->setSpacing(5);

    nameLabel = new QLabel(m_name, this);
    nameLabel->setStyleSheet("font-size: 18px; font-weight: bold; color: #338aff;"); // Accent color for name

    descriptionLabel = new QLabel(m_description, this);
    descriptionLabel->setWordWrap(true);
    descriptionLabel->setStyleSheet("font-size: 13px;"); // Inherit base text color

    textLayout->addWidget(nameLabel);
    textLayout->addWidget(descriptionLabel);
    textLayout->addStretch();
    mainLayout->addLayout(textLayout, 1);

    buttonsLayout = new QVBoxLayout();
    buttonsLayout->setSpacing(8);
    buttonsLayout->setAlignment(Qt::AlignTop);

    viewMoreInfoBtn = new QPushButton("Más Información", this);
    viewServicesBtn = new QPushButton("Ver Servicios", this);
    // Styling for buttons can be inherited from parent stylesheet or set here
    // e.g., viewMoreInfoBtn->setObjectName("secondaryAction");
    // viewServicesBtn->setObjectName("primaryAction");


    buttonsLayout->addWidget(viewMoreInfoBtn);
    buttonsLayout->addWidget(viewServicesBtn);
    buttonsLayout->addStretch();
    mainLayout->addLayout(buttonsLayout);

    this->setLayout(mainLayout);
    setMinimumHeight(100); // Ensure enough height for content
}

void HostingListItemWidget::onInternalViewMoreInfoClicked() {
    emit viewMoreInfoClicked(m_name, m_infoUrl);
}

void HostingListItemWidget::onInternalViewServicesClicked() {
    emit viewServicesClicked(m_name, m_servicesUrl);
}
