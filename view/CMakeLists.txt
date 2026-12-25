# One library: the host application and the plugin in the car load the same one.
qt_add_library(climateview STATIC)
set_source_files_properties(qml/Autumn.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)
qt_add_qml_module(climateview URI Climate VERSION 1.0 RESOURCE_PREFIX /qt/qml OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Climate
  SOURCES ../presenter/presenter.h ../presenter/presenter.cpp ../presenter/session.h ../presenter/session.cpp ../presenter/state.h ../presenter/state.cpp
  QML_FILES qml/CollapsedView.qml qml/ExpandedView.qml qml/SimpleView.qml qml/FullView.qml qml/TemperatureDial.qml qml/FanDial.qml qml/DialFace.qml
            qml/AirStream.qml qml/AirClock.qml qml/Seat.qml qml/Glyph.qml qml/Key.qml
            qml/Stepper.qml qml/Track.qml qml/FanBar.qml qml/KeyRow.qml qml/Autumn.qml qml/Icons.js)
qt_add_shaders(climateview air PREFIX /qt/qml/Climate BASE ${CMAKE_CURRENT_SOURCE_DIR} GLSL "300es,330"
  FILES shaders/air.vert shaders/air.frag)
target_include_directories(climateview PUBLIC ../presenter ../vehicle ${LINK})
target_link_libraries(climateview PUBLIC Qt6::Quick cabinscene)
