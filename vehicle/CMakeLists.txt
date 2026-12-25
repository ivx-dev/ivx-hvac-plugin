# The link through the Databroker, and the simulated car behind one. As ivx-hmi's vehicle/link/CMakeLists.txt, but with pkg-config:
# the gRPC of this build machine has no CMake package.
find_package(PkgConfig REQUIRED)
pkg_check_modules(GRPC REQUIRED IMPORTED_TARGET grpc++ protobuf)
find_program(PROTOC protoc REQUIRED)
find_program(GRPC_CPP_PLUGIN grpc_cpp_plugin REQUIRED)
set(out ${CMAKE_CURRENT_BINARY_DIR}/kuksa_code)
file(MAKE_DIRECTORY ${out})
foreach(name types val)
  set(files ${out}/kuksa/val/v2/${name}.pb.cc ${out}/kuksa/val/v2/${name}.grpc.pb.cc)
  add_custom_command(OUTPUT ${files} DEPENDS ${LINK}/proto/kuksa/val/v2/${name}.proto
    COMMAND ${PROTOC} -I${LINK}/proto --plugin=protoc-gen-grpc=${GRPC_CPP_PLUGIN} --cpp_out=${out} --grpc_out=${out} ${LINK}/proto/kuksa/val/v2/${name}.proto)
  list(APPEND code ${files})
endforeach()
add_library(kuksa STATIC kuksa.cpp ${LINK}/Broker.cpp ${code})
target_include_directories(kuksa PUBLIC . ${LINK} ${out})
target_link_libraries(kuksa PUBLIC PkgConfig::GRPC)
add_library(kuksa_car STATIC kuksa_car.cpp)
target_link_libraries(kuksa_car PUBLIC kuksa)
