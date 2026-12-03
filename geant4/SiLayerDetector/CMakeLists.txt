cmake_minimum_required(VERSION 3.16)
project(SiPlate)

# GDML is how GeometryStream hands the plate to Python. Optional: a Geant4
# without it still builds, and --export-gdml then says so.
find_package(Geant4 REQUIRED COMPONENTS ui_all vis_all OPTIONAL_COMPONENTS gdml)
include(${Geant4_USE_FILE})

file(GLOB SOURCES ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB HEADERS ${PROJECT_SOURCE_DIR}/include/*.hh)

add_executable(siplate main.cc ${SOURCES} ${HEADERS})
target_include_directories(siplate PRIVATE
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/../commons)
target_compile_features(siplate PRIVATE cxx_std_17)
target_link_libraries(siplate PRIVATE ${Geant4_LIBRARIES})

if(Geant4_gdml_FOUND)
  target_compile_definitions(siplate PRIVATE RL4PHY_ENABLE_GDML)
endif()

# gRPC carries SiPlateEvent and the GDML. Absent, the executable still runs.
option(RL4PHY_ENABLE_GRPC "Send events and geometry over gRPC when available" ON)
if(RL4PHY_ENABLE_GRPC)
  find_package(Protobuf CONFIG QUIET)
  if(NOT Protobuf_FOUND)
    find_package(Protobuf QUIET)
  endif()
  find_package(gRPC CONFIG QUIET)

  if(gRPC_FOUND)
    set(RL4PHY_GRPC_LIBS gRPC::grpc++)
    set(RL4PHY_GRPC_PLUGIN $<TARGET_FILE:gRPC::grpc_cpp_plugin>)
  else()
    find_library(RL4PHY_GRPCPP NAMES grpc++)
    find_library(RL4PHY_GRPC NAMES grpc)
    find_library(RL4PHY_GPR NAMES gpr)
    find_program(RL4PHY_GRPC_PLUGIN NAMES grpc_cpp_plugin)
    set(RL4PHY_GRPC_LIBS ${RL4PHY_GRPCPP} ${RL4PHY_GRPC} ${RL4PHY_GPR})
  endif()

  if(TARGET protobuf::protoc)
    set(RL4PHY_PROTOC $<TARGET_FILE:protobuf::protoc>)
  else()
    find_program(RL4PHY_PROTOC NAMES protoc)
  endif()
  if(TARGET protobuf::libprotobuf)
    list(APPEND RL4PHY_GRPC_LIBS protobuf::libprotobuf)
  else()
    list(APPEND RL4PHY_GRPC_LIBS ${Protobuf_LIBRARIES})
  endif()

  if(Protobuf_FOUND AND RL4PHY_PROTOC AND RL4PHY_GRPC_PLUGIN AND (gRPC_FOUND OR RL4PHY_GRPCPP))
    set(RL4PHY_PROTO_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../../proto)
    set(RL4PHY_GEN_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
    file(MAKE_DIRECTORY ${RL4PHY_GEN_DIR})
    add_custom_command(
      OUTPUT ${RL4PHY_GEN_DIR}/rl4phy.pb.cc ${RL4PHY_GEN_DIR}/rl4phy.grpc.pb.cc
             ${RL4PHY_GEN_DIR}/rl4phy.pb.h  ${RL4PHY_GEN_DIR}/rl4phy.grpc.pb.h
      COMMAND ${RL4PHY_PROTOC}
              --proto_path=${RL4PHY_PROTO_DIR}
              --cpp_out=${RL4PHY_GEN_DIR}
              --grpc_out=${RL4PHY_GEN_DIR}
              --plugin=protoc-gen-grpc=${RL4PHY_GRPC_PLUGIN}
              ${RL4PHY_PROTO_DIR}/rl4phy.proto
      DEPENDS ${RL4PHY_PROTO_DIR}/rl4phy.proto
      COMMENT "Generating gRPC sources from rl4phy.proto")
    target_sources(siplate PRIVATE
      ${RL4PHY_GEN_DIR}/rl4phy.pb.cc ${RL4PHY_GEN_DIR}/rl4phy.grpc.pb.cc)
    target_include_directories(siplate PRIVATE ${RL4PHY_GEN_DIR})
    target_link_libraries(siplate PRIVATE ${RL4PHY_GRPC_LIBS})
    target_compile_definitions(siplate PRIVATE RL4PHY_ENABLE_GRPC)
  else()
    message(STATUS "gRPC not found: siplate will run without sending events.")
  endif()
endif()

file(GLOB MACROS RELATIVE ${PROJECT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/macros/*.mac)
foreach(macro ${MACROS})
  configure_file(${PROJECT_SOURCE_DIR}/${macro} ${CMAKE_BINARY_DIR}/${macro} COPYONLY)
endforeach()
