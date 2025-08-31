cmake_minimum_required(VERSION 3.10)
project(HelloWorldQt)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 COMPONENTS Widgets REQUIRED)

add_executable(HelloWorldQt
    main/main.cpp
)

target_link_libraries(HelloWorldQt PRIVATE Qt6::Widgets)
