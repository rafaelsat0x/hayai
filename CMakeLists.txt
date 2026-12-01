cmake_minimum_required(VERSION 3.21)
project(Hayai VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(Qt6 REQUIRED COMPONENTS Core Gui Widgets Test)

add_compile_options(-Wall -Wextra -Wpedantic)

# All logic. Qt Core only (no widgets) so every piece is unit-testable.
add_library(hayai_core STATIC
    src/core/keys.cpp
    src/core/msgpack.cpp
    src/core/nvimclient.cpp
    src/core/screen.cpp
    src/core/settings.cpp
)
target_include_directories(hayai_core PUBLIC src)
target_link_libraries(hayai_core PUBLIC Qt6::Core)

# The app: a thin widget layer on top of hayai_core.
add_executable(hayai
    src/main.cpp
    src/ui/editorwidget.cpp
    src/ui/filetree.cpp
    src/ui/mainwindow.cpp
    src/ui/theme.cpp
    src/ui/topbar.cpp
)
target_link_libraries(hayai PRIVATE hayai_core Qt6::Widgets)

enable_testing()
add_subdirectory(tests)
