cmake_minimum_required(VERSION 3.16)
project(gomoku LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Qt 6 的 moc/uic/rcc 自动处理
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

# macOS + Homebrew 下提示 CMake 去哪里找 Qt6
if(APPLE)
    list(APPEND CMAKE_PREFIX_PATH "/opt/homebrew")
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets Network)

add_executable(gomoku
    src/main.cpp
    src/protocol.h
    src/board.h
    src/board.cpp
    src/movelist.h
    src/movelist.cpp
    src/gamecontroller.h
    src/gamecontroller.cpp
    src/networksession.h
    src/networksession.cpp
    src/boardwidget.h
    src/boardwidget.cpp
    src/controlpanel.h
    src/controlpanel.cpp
    src/chatpanel.h
    src/chatpanel.cpp
    src/mainwindow.h
    src/mainwindow.cpp
    resources/resources.qrc
)

target_link_libraries(gomoku PRIVATE Qt6::Widgets Qt6::Network)
