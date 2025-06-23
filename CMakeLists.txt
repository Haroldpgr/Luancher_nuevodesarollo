cmake_minimum_required(VERSION 3.10)
project(MinecraftLauncher)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)

# Qt6
find_package(Qt6 COMPONENTS Widgets Network REQUIRED)

# Incluye rutas necesarias
include_directories(src)

# Ejecutable principal
add_executable(DarkyvanLauncher
    src/main.cpp
    src/MainWindow.cpp
    src/MainWindow.h
    src/Account.h
    src/resources/arrow_back_data.h
    src/resources/settings_data.h
    src/home/HomeWindow.cpp
    src/home/HomeWindow.h
    src/home/InstanceWidget.cpp
    src/home/InstanceWidget.h
    src/microsoft/MicrosoftDialog.cpp
    src/microsoft/MicrosoftDialog.h
    src/microsoft/MicrosoftOAuth.cpp
    src/microsoft/MicrosoftOAuth.h
    src/microsoft/MicrosoftVerifier.cpp
    src/microsoft/MicrosoftVerifier.h
    src/nopremium/NoPremiumDialog.cpp
    src/nopremium/NoPremiumDialog.h
    src/render/HeadWidget.cpp
    src/render/HeadWidget.h
    src/render/Skin3DWidget.cpp
    src/render/Skin3DWidget.h
    src/resources/launcher_logo_data.h
    src/launcher_icon.rc
    src/networking/VersionFetcher.cpp
    src/networking/VersionFetcher.h
    src/crear/NewCrearInstanceWidget.cpp
    src/crear/NewCrearInstanceWidget.h
    src/editar/NewEditInstanceWidget.cpp
    src/editar/NewEditInstanceWidget.h
    src/mods/ModsPageWidget.cpp
    src/mods/ModsPageWidget.h
    src/mods/ModListItemWidget.cpp
    src/mods/ModListItemWidget.h
    src/hosting/HostingPageWidget.cpp
    src/hosting/HostingPageWidget.h
    src/hosting/HostingListItemWidget.cpp
    src/hosting/HostingListItemWidget.h
    src/servers/ServersPageWidget.cpp
    src/servers/ServersPageWidget.h
    src/servers/ServerListItemWidget.cpp
    src/servers/ServerListItemWidget.h
)

# Carga recursos desde el nuevo archivo extra.qrc
qt_add_resources(APP_RESOURCES src/resources/extra.qrc)
target_sources(DarkyvanLauncher PRIVATE ${APP_RESOURCES})



# Incluye directorios necesarios
target_include_directories(DarkyvanLauncher PRIVATE src/render src/networking src/crear src/editar)

# Qt y OpenGL
find_package(Qt6 REQUIRED COMPONENTS Widgets Network OpenGL OpenGLWidgets)
target_link_libraries(DarkyvanLauncher PRIVATE
    Qt6::Widgets
    Qt6::Network
    Qt6::OpenGL
    Qt6::OpenGLWidgets
    opengl32
    glu32
)
