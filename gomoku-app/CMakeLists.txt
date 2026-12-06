cmake_minimum_required(VERSION 3.16)
project(gomoku VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Network Concurrent)

set(SOURCES
    main.cpp
    mainwindow.cpp
    selftest.cpp
    gomoku_ai.cpp
    net/gameserver.cpp
    net/gameclient.cpp
    ai/llmplayer.cpp
    ui/boardwidget.cpp
    ui/homescreen.cpp
    ui/hostscreen.cpp
    ui/joinscreen.cpp
    ui/watchconnectscreen.cpp
    ui/gamescreen.cpp
    ui/watchscreen.cpp
    ui/aimodedialog.cpp
    ui/llmsettingsdialog.cpp
)

set(HEADERS
    mainwindow.h
    selftest.h
    gomoku_ai.h
    core/protocol.h
    net/gamelink.h
    net/gameserver.h
    net/gameclient.h
    ai/localai.h
    ai/llmplayer.h
    ui/cardwidget.h
    ui/boardwidget.h
    ui/homescreen.h
    ui/hostscreen.h
    ui/joinscreen.h
    ui/watchconnectscreen.h
    ui/gamescreen.h
    ui/watchscreen.h
    ui/aimodedialog.h
    ui/llmsettingsdialog.h
)

add_executable(gomoku ${SOURCES} ${HEADERS})
target_include_directories(gomoku PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(gomoku PRIVATE Qt6::Widgets Qt6::Network Qt6::Concurrent)
