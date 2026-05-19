cmake_minimum_required(VERSION 3.16)
project(lab2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 COMPONENTS Widgets QUIET)
if (NOT Qt6_FOUND)
    find_package(Qt5 5.14 REQUIRED COMPONENTS Widgets)
    set(QT_LIBS Qt5::Widgets)
else()
    set(QT_LIBS Qt6::Widgets)
endif()

add_executable(lab2
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/imageview.cpp
    src/imageview.h
    src/histogramwidget.cpp
    src/histogramwidget.h
    src/curveeditor.cpp
    src/curveeditor.h
)

target_link_libraries(lab2 PRIVATE ${QT_LIBS})
