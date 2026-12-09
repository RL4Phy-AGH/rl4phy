cmake_minimum_required(VERSION 3.16)
project(SiPlate)

find_package(Geant4 REQUIRED ui_all vis_all)
include(${Geant4_USE_FILE})

file(GLOB SOURCES CONFIGURE_DEPENDS src/*.cc)
add_library(siplate_core STATIC ${SOURCES})
target_include_directories(siplate_core PUBLIC include)
target_compile_features(siplate_core PUBLIC cxx_std_17)
target_link_libraries(siplate_core PUBLIC ${Geant4_LIBRARIES})

add_executable(siplate main.cc)
target_link_libraries(siplate PRIVATE siplate_core)

option(RL4PHY_ENABLE_GRPC "Build the SiLayerDetector RL4Phy adapter" OFF)
if(RL4PHY_ENABLE_GRPC)
  find_package(Geant4 REQUIRED gdml)
  include(../cmake/RL4PhyGrpc.cmake)
  add_executable(SiLayerDetector_rl4phy SiLayerDetector_rl4phy.cc)
  target_include_directories(SiLayerDetector_rl4phy PRIVATE ../commons)
  target_link_libraries(SiLayerDetector_rl4phy PRIVATE siplate_core ${Geant4_LIBRARIES})
  rl4phy_enable_grpc(SiLayerDetector_rl4phy)
endif()

file(GLOB MACROS RELATIVE ${PROJECT_SOURCE_DIR} ${PROJECT_SOURCE_DIR}/macros/*.mac)
foreach(macro ${MACROS})
  configure_file(${PROJECT_SOURCE_DIR}/${macro} ${CMAKE_BINARY_DIR}/${macro} COPYONLY)
endforeach()
