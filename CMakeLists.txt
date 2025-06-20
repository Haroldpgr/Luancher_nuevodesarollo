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
    src/resources/icons.qrc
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
    src/networking/VersionFetcher.cpp # Added
    src/networking/VersionFetcher.h # Added
    src/crear/NewCrearInstanceWidget.cpp # Added
    src/crear/NewCrearInstanceWidget.h # Added
    src/editar/NewEditInstanceWidget.cpp # Added
    src/editar/NewEditInstanceWidget.h # Added
)

target_include_directories(DarkyvanLauncher PRIVATE src/render src/networking src/crear src/editar) # Added src/editar

find_package(Qt6 REQUIRED COMPONENTS Widgets Network OpenGL OpenGLWidgets)

# Link con Qt y OpenGL
target_link_libraries(DarkyvanLauncher PRIVATE
    Qt6::Widgets
    Qt6::Network
    Qt6::OpenGL
    Qt6::OpenGLWidgets
    opengl32
    glu32
)

