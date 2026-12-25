# The climate plugin on the build machine: the view (view/), the presenter (presenter/), and the host application (host/).
cmake_minimum_required(VERSION 3.25)
project(ivx-hvac-plugin LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickTest ShaderTools)
qt_standard_project_setup(REQUIRES 6.8)

add_subdirectory(scene)
add_subdirectory(view)
qt_add_library(climatehost STATIC)
qt_add_qml_module(climatehost URI ClimateHost VERSION 1.0 RESOURCE_PREFIX /qt/qml OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/ClimateHost
  QML_FILES host/Main.qml host/Encoder.qml host/Pick.qml)
qt_add_executable(hvac-host host/main.cpp)
target_compile_definitions(hvac-host PRIVATE CABINS="${CMAKE_CURRENT_SOURCE_DIR}/assets/cars")
target_link_libraries(hvac-host PRIVATE climateview climateviewplugin cabinsceneplugin climatehostplugin Qt6::Quick)

enable_testing()
qt_add_executable(tst_views tests/main.cpp)
target_link_libraries(tst_views PRIVATE climateviewplugin cabinsceneplugin climatehostplugin Qt6::QuickTest)
qt_add_executable(state_test tests/state_test.cpp presenter/state.cpp)
target_include_directories(state_test PRIVATE presenter)
add_test(NAME state COMMAND state_test)      # "state_test all" walks every state of a small vehicle, over a minute
add_test(NAME views COMMAND tst_views -input ${CMAKE_CURRENT_SOURCE_DIR}/tests)
