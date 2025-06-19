#pragma once

#include <QMainWindow>
#include <QHBoxLayout>
#include <QStackedWidget>
#include <QListWidget>
#include <QLabel>             
#include <QNetworkAccessManager> 



// Declaraciones adelantadas para evitar includes pesados
class CrearInstanceWidget;
class EditInstanceWidget;
class InstanceWidget;
class HeadWidget;
class Skin3DWidget;
struct Account; // en lugar de class Account


class HomeWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit HomeWindow(const Account &account, QWidget *parent = nullptr);
signals:
    // ¡Nueva señal! Emítela cuando quieras volver a la ventana principal.
    void goBackToMainWindow();

private:
    QHBoxLayout *mainLayout = nullptr;
    QStackedWidget *centralStack = nullptr;
    QWidget *homePage = nullptr;
    CrearInstanceWidget *crearPage = nullptr;
    EditInstanceWidget *editPage = nullptr;
    QString currentSkinPath;
    QLabel *avatar = nullptr;
    QNetworkAccessManager *netManager = nullptr;
    HeadWidget *head3D = nullptr;
    Skin3DWidget *skinViewer = nullptr;
    


    // Conecta el menú contextual para un InstanceWidget
    void conectarContexto(InstanceWidget *widget, const QString &name,
                          QListWidget *instanceList, QListWidgetItem *item);
};
