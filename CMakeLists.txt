cmake_minimum_required(VERSION 3.16)

project(buzzerapp VERSION 0.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

qt_standard_project_setup()

qt_add_executable(buzzerapp
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
)

target_include_directories(buzzerapp PRIVATE "C:/lib/asio/asio-1.38.2/include")

target_compile_definitions(buzzerapp PRIVATE 
    ASIO_STANDALONE 
    _WIN32_WINNT=0x0A00
)

target_link_libraries(buzzerapp PRIVATE 
    Qt${QT_VERSION_MAJOR}::Widgets
    ws2_32
    mswsock
)

set_target_properties(buzzerapp PROPERTIES
    MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
    MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION_MAJOR}.${PROJECT_VERSION_MINOR}
    MACOSX_BUNDLE TRUE
    WIN32_EXECUTABLE TRUE
)

include(GNUInstallDirs)
install(TARGETS buzzerapp
    BUNDLE DESTINATION .
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
