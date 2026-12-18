cmake_minimum_required(VERSION 3.16)
project(RecipeBook VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 QUIET COMPONENTS Widgets Sql Network Test)
if (Qt6_FOUND)
    set(QT_VERSION_MAJOR 6)
else()
    find_package(Qt5 REQUIRED COMPONENTS Widgets Sql Network Test)
    set(QT_VERSION_MAJOR 5)
endif()

set(SOURCES
    src/main.cpp
    src/MainWindow.cpp
    src/RecipeDialog.cpp
    src/RecipeModel.cpp
    src/DatabaseManager.cpp
    src/RecipeChart.cpp
    src/RecipeService.cpp
    src/JsonImportWorker.cpp
)
set(HEADERS
    src/MainWindow.h
    src/RecipeDialog.h
    src/RecipeModel.h
    src/DatabaseManager.h
    src/RecipeChart.h
    src/RecipeService.h
    src/JsonImportWorker.h
)

add_executable(RecipeBook ${SOURCES} ${HEADERS} resources/resources.qrc)
if (Qt6_FOUND)
    target_link_libraries(RecipeBook PRIVATE Qt6::Widgets Qt6::Sql Qt6::Network)
else()
    target_link_libraries(RecipeBook PRIVATE Qt5::Widgets Qt5::Sql Qt5::Network)
endif()

enable_testing()
add_executable(RecipeBookTests tests/test_database.cpp
    src/DatabaseManager.cpp src/DatabaseManager.h
    src/RecipeModel.cpp src/RecipeModel.h)
target_include_directories(RecipeBookTests PRIVATE src)
if (Qt6_FOUND)
    target_link_libraries(RecipeBookTests PRIVATE Qt6::Widgets Qt6::Sql Qt6::Test)
else()
    target_link_libraries(RecipeBookTests PRIVATE Qt5::Widgets Qt5::Sql Qt5::Test)
endif()
add_test(NAME RecipeBookTests COMMAND RecipeBookTests)
