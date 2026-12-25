# The cabin's picture, shared by Climate and Cabin. It knows neither of them. Nothing here comes from elsewhere, so that it can
# go with a public plugin; a photograph is handed in from outside (PhotoScene).
qt_add_library(cabinscene STATIC)
qt_add_qml_module(cabinscene URI CabinScene VERSION 1.0 RESOURCE_PREFIX /qt/qml OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/CabinScene
  SOURCES report.h report.cpp ../vehicle/link.h ../vehicle/signals.h
  QML_FILES qml/CarState.qml qml/LiveCar.qml qml/LiveSeat.qml qml/Scene.qml qml/PhotoScene.qml qml/SideWindow.qml qml/Roof.qml qml/Wiper.qml qml/SeatState.qml qml/SeatFigure.qml qml/SeatFront.qml qml/SeatView.qml)
target_include_directories(cabinscene PUBLIC . ../vehicle ${LINK})
target_link_libraries(cabinscene PUBLIC Qt6::Quick)
