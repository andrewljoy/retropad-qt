cmake_minimum_required(VERSION 3.16)
project(RetroPadQt)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui)

qt6_standard_project_setup()

qt6_add_executable(RetroPadQt
    main.cpp
    mainwindow.cpp
    mainwindow.h
)

target_link_libraries(RetroPadQt PRIVATE Qt6::Core Qt6::Widgets Qt6::Gui)
