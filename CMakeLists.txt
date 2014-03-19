cmake_minimum_required(VERSION 2.6 FATAL_ERROR)

project(g4lbne)

# Hook into ROOT
message(STATUS "Project source dir is  ${PROJECT_SOURCE_DIR}")
#SET(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "$ENV{ROOTSYS}/etc/cmake" )
SET(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "${PROJECT_SOURCE_DIR}") # ugly! to get the ROOT to work.. 
message(STATUS " module path for now is ${CMAKE_MODULE_PATH}")
find_package(ROOT REQUIRED)
#message("found ROOT_USE_FILE=\"${ROOT_USE_FILE}\"")
#include(${ROOT_USE_FILE})
include_directories(${ROOT_INCLUDE_DIR})

# Hook into Geant4
SET(CMAKE_PREFIX_PATH ${CMAKE_PREFIX_PATH} "$ENV{G4LIB}")
SET(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} "$ENV{G4LIB}/Geant4-9.6.2")
find_package(Geant4 REQUIRED CONFIG NO_MODULE)
include(${Geant4_USE_FILE})
message(STATUS "Geant4 dirs = ${Geant4_USE_FILE}")


include_directories(${PROJECT_SOURCE_DIR}/include)
file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)

ROOT_GENERATE_DICTIONARY(g4lbnedict ${PROJECT_SOURCE_DIR}/include/TrackPoint_t.hh ${PROJECT_SOURCE_DIR}/include/LBNEDataNtp_t.hh  LINKDEF Linkdef.h OPTIONS -p)

add_executable(g4lbne g4lbne.cc ${sources} ${headers} g4lbnedict.cxx)
target_link_libraries(g4lbne ${Geant4_LIBRARIES} ${ROOT_LIBRARIES} Tree)

install(TARGETS g4lbne DESTINATION bin)
