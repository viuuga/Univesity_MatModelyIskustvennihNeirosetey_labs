cmake_minimum_required(VERSION 3.16)
project(classifier_rucopis_zifra LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui)

add_executable(classifier_rucopis_zifra
    main.cpp
    dataset.h    dataset.cpp
    perceptron.h perceptron.cpp
)

target_link_libraries(classifier_rucopis_zifra PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
)

target_compile_definitions(classifier_rucopis_zifra PRIVATE
    DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
)