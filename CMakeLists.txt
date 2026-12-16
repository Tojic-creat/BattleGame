cmake_minimum_required(VERSION 3.20)
project(ProjectWar LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(PROJECT_WAR_ENABLE_QT "Build the Qt Widgets graphical interface when Qt is available" ON)
option(PROJECT_WAR_BUILD_TESTS "Build Project War smoke tests" ON)

add_library(project_war_core
    src/war/configuration_manager.cpp
    src/war/legacy/gulyay_gorod.cpp
    src/war/gulyay_gorod_adapter.cpp
    src/war/factory_method.cpp
    src/war/army_unit_abstract_factory.cpp
    src/war/unit_prototype_registry.cpp
    src/war/game_command.cpp
    src/war/buff_decorator.cpp
    src/war/formation.cpp
    src/war/game_session.cpp
    src/war/save_system.cpp
    src/war/unit_factory.cpp
)
target_include_directories(project_war_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/src")

if(WIN32)
    target_link_libraries(project_war_core PUBLIC winmm)
endif()

add_executable(project_war_cpp src/main.cpp)
target_link_libraries(project_war_cpp PRIVATE project_war_core)

if(PROJECT_WAR_ENABLE_QT)
    find_package(Qt6 COMPONENTS Widgets QUIET)
    if(Qt6Widgets_FOUND)
        target_compile_definitions(project_war_cpp PRIVATE PROJECT_WAR_GUI)
        target_compile_definitions(project_war_core PRIVATE PROJECT_WAR_GUI)
        target_link_libraries(project_war_cpp PRIVATE Qt6::Widgets)
        message(STATUS "Qt 6 Widgets found: building graphical application")
    else()
        message(STATUS "Qt 6 Widgets not found: building console application")
    endif()
endif()

if(PROJECT_WAR_BUILD_TESTS)
    enable_testing()
    add_executable(ability_rules_smoke tests/ability_rules_smoke.cpp)
    target_link_libraries(ability_rules_smoke PRIVATE project_war_core)
    add_test(NAME ability_rules_smoke COMMAND ability_rules_smoke)
endif()
