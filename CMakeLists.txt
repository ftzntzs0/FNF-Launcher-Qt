cmake_minimum_required(VERSION 3.16)

project(FNFVsliceLauncher VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_add_executable(FNFVsliceLauncher
    src/main.cpp
    src/ModItem.h
    src/FlowLayout.h
    src/FlowLayout.cpp
    src/ModCardWidget.h
    src/ModCardWidget.cpp
    src/MainWindow.h
    src/MainWindow.cpp
    resources.qrc
)

target_link_libraries(FNFVsliceLauncher PRIVATE Qt6::Widgets)

include(GNUInstallDirs)
install(TARGETS FNFVsliceLauncher RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES fnf-vslice-launcher.desktop DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES assets/app-icon.png DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/256x256/apps RENAME fnf-vslice-launcher.png)
