cmake_minimum_required(VERSION 3.16)
project(chetnay_nechetnay_zifra LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui)

add_executable(chetnay_nechetnay_zifra
    main.cpp mpneuron.h mpneuron.cpp dataset.h dataset.cpp)

target_link_libraries(chetnay_nechetnay_zifra PRIVATE
    Qt${QT_VERSION_MAJOR}::Core Qt${QT_VERSION_MAJOR}::Gui)