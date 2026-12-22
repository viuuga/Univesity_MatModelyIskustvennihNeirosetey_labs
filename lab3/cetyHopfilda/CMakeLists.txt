cmake_minimum_required(VERSION 3.16)
project(cetyHopfilda LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Core Gui Qml Quick QuickControls2)
find_package(OpenMP REQUIRED)

add_executable(cetyHopfilda
    main.cpp
    dataset.h    dataset.cpp
    hopfield.h   hopfield.cpp
    Main.qml
)

target_link_libraries(cetyHopfilda PRIVATE
    Qt${QT_VERSION_MAJOR}::Core
    Qt${QT_VERSION_MAJOR}::Gui
    Qt${QT_VERSION_MAJOR}::Qml
    Qt${QT_VERSION_MAJOR}::Quick
    Qt${QT_VERSION_MAJOR}::QuickControls2
    OpenMP::OpenMP_CXX
)

target_compile_definitions(cetyHopfilda PRIVATE
    DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data2"
    TEST_DIR="${CMAKE_CURRENT_SOURCE_DIR}/test2"
    QML_FILE="${CMAKE_CURRENT_SOURCE_DIR}/Main.qml"
)

include(GNUInstallDirs)
install(TARGETS cetyHopfilda
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
