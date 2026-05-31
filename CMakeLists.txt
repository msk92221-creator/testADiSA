cmake_minimum_required(VERSION 3.16)
project(FileTest LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# QImage/QLabel 방식이라 Charts 모듈은 필요 없습니다.
find_package(Qt6 REQUIRED COMPONENTS Core Widgets Gui)

add_executable(FileTest
    main.cpp
    FFTProcessor.cpp
    FFTProcessor.h
    makespectrogram.cpp
    makespectrogram.h
    mainwindow.cpp
    mainwindow.h
    automodulationrecognition.h automodulationrecognition.cpp
)

target_link_libraries(FileTest PRIVATE
    Qt6::Core
    Qt6::Widgets
    Qt6::Gui
)

include(GNUInstallDirs)
install(TARGETS FileTest
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
