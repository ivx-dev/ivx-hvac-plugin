# The cabin's picture, shared by Climate and Cabin. It knows neither of them, and nothing here comes from elsewhere: all is
# drawn new, so that it can go with a public plugin.
qt_add_library(cabinscene STATIC)
qt_add_qml_module(cabinscene URI CabinScene VERSION 1.0 RESOURCE_PREFIX /qt/qml OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/CabinScene
  QML_FILES qml/CarState.qml qml/Scene.qml qml/SideWindow.qml qml/Wiper.qml qml/SeatState.qml qml/SeatFigure.qml qml/SeatFront.qml qml/SeatView.qml)
target_link_libraries(cabinscene PUBLIC Qt6::Quick)
