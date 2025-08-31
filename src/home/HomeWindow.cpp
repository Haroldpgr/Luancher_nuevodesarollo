// Qt core modules
#include "HomeWindow.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QStackedWidget>
#include <QIcon>
#include <QSpacerItem>
#include <QProgressBar>
#include <QListWidget>
#include <QPushButton>
#include <QScrollArea>
#include <QLayout>

template<typename T>
static T* findWidgetSafe(QWidget *parent, const char *name) {
    if (!parent) return nullptr;
    return parent->findChild<T*>(name);
}

static bool hasActiveInstance()
{
    // TODO: reemplaza por la comprobación real de tu proyecto, por ejemplo:
    // return InstanceManager::instance()->currentInstance() != nullptr;
    return false;
}

HomeWindow::HomeWindow(QWidget *parent)
    : QWidget(parent),
      m_backButton(nullptr),
      m_extraButton1(nullptr),
      m_extraButton2(nullptr),
      m_centerWidget(nullptr)
{
    setupUI();

    // Obtener referencias a widgets creados por el .ui (si existen) usando objectName
    QLabel      *usernameLabel       = findWidgetSafe<QLabel>(this, "usernameLabel");
    QPushButton *playBtn             = findWidgetSafe<QPushButton>(this, "playBtn");
    QPushButton *changeBackgroundBtn = findWidgetSafe<QPushButton>(this, "changeBackgroundBtn");
    QPushButton *selectSkinBtn       = findWidgetSafe<QPushButton>(this, "selectSkinBtn");
    QLabel      *avatarLabel         = findWidgetSafe<QLabel>(this, "avatarLabel");
    QListWidget *instanceList        = findWidgetSafe<QListWidget>(this, "instanceList");
    QPushButton *modsPageBtn         = findWidgetSafe<QPushButton>(this, "modsPageBtn");
    QPushButton *hostingPageBtn      = findWidgetSafe<QPushButton>(this, "hostingPageBtn");
    QPushButton *serversPageBtn      = findWidgetSafe<QPushButton>(this, "serversPageBtn");

    if (usernameLabel) usernameLabel->setText(tr("Usuario"));
    if (avatarLabel) avatarLabel->setVisible(true);

    if (playBtn) {
        connect(playBtn, &QPushButton::clicked, this, &HomeWindow::onPlayClicked);
    }

    if (instanceList) {
        connect(instanceList, &QListWidget::itemSelectionChanged, this, [this, instanceList](){
            if (instanceList->selectedItems().isEmpty()) return;
            // TODO: manejar selección de instancia
        });
    }

    if (modsPageBtn) connect(modsPageBtn, &QPushButton::clicked, this, [this](){ /* navegar a Mods */ });
    if (hostingPageBtn) connect(hostingPageBtn, &QPushButton::clicked, this, [this](){ /* navegar a Hosting */ });
    if (serversPageBtn) connect(serversPageBtn, &QPushButton::clicked, this, [this](){ /* navegar a Servers */ });

    updateCenterForInstance(hasActiveInstance());
}

void HomeWindow::setupUI()
{
    // Intentamos localizar la barra izquierda y el centro por objectName
    QWidget *leftBar = findChild<QWidget*>("leftBar");
    QVBoxLayout *leftLayout = nullptr;
    if (leftBar) leftLayout = qobject_cast<QVBoxLayout*>(leftBar->layout());

    if (!leftLayout) {
        leftBar = new QWidget(this);
        leftBar->setObjectName("leftBar");
        leftLayout = new QVBoxLayout(leftBar);
        leftLayout->setContentsMargins(8,8,8,8);
        leftLayout->setSpacing(6);

        QLayout *mainLayout = this->layout();
        if (!mainLayout) {
            auto *h = new QHBoxLayout(this);
            this->setLayout(h);
            mainLayout = h;
        }
        if (mainLayout) mainLayout->addWidget(leftBar);
    }

    // Botón "Regresar" arriba a la izquierda
    m_backButton = new QPushButton(QIcon(":/icons/back.svg"), QString(), this);
    m_backButton->setToolTip(tr("Regresar"));
    m_backButton->setFixedSize(36,36);
    m_backButton->setObjectName("btnBack");
    m_backButton->setFlat(true);

    if (leftLayout) {
        leftLayout->insertWidget(0, m_backButton, 0, Qt::AlignLeft | Qt::AlignTop);
        leftLayout->insertSpacing(1, 6);
    }

    // Botones extra en la barra izquierda
    m_extraButton1 = new QPushButton(QIcon(":/icons/extra1.svg"), tr("Extra 1"), this);
    m_extraButton1->setObjectName("btnExtra1");
    m_extraButton1->setFixedHeight(36);
    m_extraButton1->setFlat(true);

    m_extraButton2 = new QPushButton(QIcon(":/icons/extra2.svg"), tr("Extra 2"), this);
    m_extraButton2->setObjectName("btnExtra2");
    m_extraButton2->setFixedHeight(36);
    m_extraButton2->setFlat(true);

    if (leftLayout) {
        leftLayout->addSpacing(8);
        leftLayout->addWidget(m_extraButton1);
        leftLayout->addWidget(m_extraButton2);
        leftLayout->addStretch(1);
    }

    connect(m_backButton, &QPushButton::clicked, this, &HomeWindow::onBackButtonClicked);
    connect(m_extraButton1, &QPushButton::clicked, this, &HomeWindow::onExtraButton1Clicked);
    connect(m_extraButton2, &QPushButton::clicked, this, &HomeWindow::onExtraButton2Clicked);

    // Localizar o crear el widget central
    m_centerWidget = findChild<QWidget*>("centerWidget");
    if (!m_centerWidget) {
        m_centerWidget = new QWidget(this);
        m_centerWidget->setObjectName("centerWidget");
        m_centerWidget->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
        if (this->layout()) {
            this->layout()->addWidget(m_centerWidget, 1);
        } else {
            auto *main = new QHBoxLayout(this);
            main->addWidget(m_centerWidget, 1);
            this->setLayout(main);
        }
    }
}

void HomeWindow::updateCenterForInstance(bool hasInstance)
{
    if (!m_centerWidget) return;

    QLayout *L = m_centerWidget->layout();
    if (L) {
        QLayoutItem *item;
        while ((item = L->takeAt(0)) != nullptr) {
            if (QWidget *w = item->widget()) w->deleteLater();
            delete item;
        }
        delete L;
    }

    auto *layout = new QVBoxLayout(m_centerWidget);
    layout->setContentsMargins(24,24,24,24);
    layout->setSpacing(12);
    m_centerWidget->setLayout(layout);

    if (hasInstance) {
        QWidget *downloadCard = new QWidget(m_centerWidget);
        downloadCard->setObjectName("downloadCard");
        auto *cardLayout = new QHBoxLayout(downloadCard);
        cardLayout->setContentsMargins(16,12,16,12);

        auto *left = new QWidget(downloadCard);
        auto *leftL = new QVBoxLayout(left);
        leftL->setContentsMargins(0,0,0,0);
        QLabel *title = new QLabel(tr("Descargando..."), left);
        QFont f = title->font(); f.setBold(true); title->setFont(f);
        QProgressBar *progress = new QProgressBar(left);
        progress->setRange(0,100);
        progress->setValue(0);
        progress->setFixedHeight(12);
        QLabel *speed = new QLabel(tr("0 MB/s"), left);
        leftL->addWidget(title);
        leftL->addSpacing(6);
        leftL->addWidget(progress);
        leftL->addSpacing(6);
        leftL->addWidget(speed);

        auto *right = new QWidget(downloadCard);
        auto *rightL = new QVBoxLayout(right);
        rightL->setContentsMargins(0,0,0,0);
        rightL->setAlignment(Qt::AlignCenter);
        QLabel *statusDot = new QLabel(right);
        statusDot->setFixedSize(18,18);
        statusDot->setStyleSheet("background:#2b2f3a; border-radius:9px;");
        rightL->addWidget(statusDot);

        cardLayout->addWidget(left, 1);
        cardLayout->addWidget(right, 0);

        downloadCard->setStyleSheet(R"(
            #downloadCard { background:#1f2128; border-radius:12px; }
            QProgressBar { background: rgba(255,255,255,0.03); border-radius:6px; }
            QProgressBar::chunk { background: qlineargradient(x1:0,y1:0,x2:1,y2:0, stop:0 #5b8cff, stop:1 #2fe3a6); border-radius:6px; }
        )");

        layout->addWidget(downloadCard);
    } else {
        QLabel *msg = new QLabel(tr("No estás dentro de ninguna instancia."), m_centerWidget);
        msg->setAlignment(Qt::AlignCenter);
        QFont fm = msg->font(); fm.setPointSize(fm.pointSize() + 1); msg->setFont(fm);

        QWidget *btnRow = new QWidget(m_centerWidget);
        auto *r = new QHBoxLayout(btnRow);
        r->setContentsMargins(0,0,0,0);
        r->setSpacing(12);
        QPushButton *createBtn = new QPushButton(tr("Crear instancia"), btnRow);
        QPushButton *browseBtn = new QPushButton(tr("Explorar instancias"), btnRow);
        createBtn->setFixedHeight(36);
        browseBtn->setFixedHeight(36);
        r->addStretch();
        r->addWidget(createBtn);
        r->addWidget(browseBtn);
        r->addStretch();

        layout->addStretch();
        layout->addWidget(msg);
        layout->addSpacing(12);
        layout->addWidget(btnRow);
        layout->addStretch();

        connect(createBtn, &QPushButton::clicked, this, [this](){
            // TODO: abrir diálogo/ventana de creación
        });
        connect(browseBtn, &QPushButton::clicked, this, [this](){
            // TODO: navegar a la vista de instancias
        });
    }
}

// slots y handlers mínimos
void HomeWindow::onBackButtonClicked()
{
    emit backRequested();
}

void HomeWindow::onExtraButton1Clicked()
{
    // TODO: implementar acción del botón extra 1
}

void HomeWindow::onExtraButton2Clicked()
{
    // TODO: implementar acción del botón extra 2
}

void HomeWindow::onPlayClicked()
{
    // TODO: implementar la acción de Play
}