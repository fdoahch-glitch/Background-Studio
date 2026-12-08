cmake_minimum_required(VERSION 3.24)

project(AIBackgroundStudio
    VERSION 0.1.0
    DESCRIPTION "Open-source AI background and virtual camera studio"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Gui Qml Quick)

qt_add_executable(ai-background-studio
    src/main.cpp
)

qt_add_qml_module(ai-background-studio
    URI AIBackgroundStudio
    VERSION 1.0
    QML_FILES
        app/qml/Main.qml
)

target_link_libraries(ai-background-studio
    PRIVATE Qt6::Core Qt6::Gui Qt6::Qml Qt6::Quick
)

if(WIN32)
    set_target_properties(ai-background-studio PROPERTIES WIN32_EXECUTABLE TRUE)
endif()

install(TARGETS ai-background-studio
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)
