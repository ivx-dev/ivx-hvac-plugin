# The Cabin plugin's view. It knows nothing of Climate: only the scene and what the vehicle reports. It shows and sets nothing.
qt_add_library(cabinview STATIC)
qt_add_qml_module(cabinview URI Cabin VERSION 1.0 RESOURCE_PREFIX /qt/qml OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/Cabin
  QML_FILES qml/CollapsedView.qml qml/ExpandedView.qml)
target_link_libraries(cabinview PUBLIC Qt6::Quick cabinscene)
