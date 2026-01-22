cmake_minimum_required(VERSION 3.16)
project(msteams LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets WebEngineWidgets DBus)

qt_add_resources(RESOURCES resources.qrc)

add_executable(msteams
    main.cpp
    ${RESOURCES}
)

target_link_libraries(msteams Qt6::Widgets Qt6::WebEngineWidgets Qt6::DBus)
