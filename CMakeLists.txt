cmake_minimum_required(VERSION 2.6 FATAL_ERROR)

project(g4lbne)

# Hook into ROOT
find_package(ROOT REQUIRED)
message("found ROOT_USE_FILE=\"${ROOT_USE_FILE}\"")
include(${ROOT_USE_FILE})

# shun FindGEANT4 and similar for now and require -D<PACKAGE>_DIR variables

set(DK2NU_INCLUDE_DIR "${DK2NU_DIR}/include")
set(DK2NU_LIBRARY_DIR "${DK2NU_DIR}/lib")
set(DK2NU_LIBRARIES "dk2nuTree")
message(STATUS "Dk2Nu at ${DK2NU_DIR}")

set(XERCESC_INCLUDE_DIR "${XERCESC_DIR}/include")
set(XERCESC_LIBRARY_DIR "${XERCESC_DIR}/lib")
set(XERCESC_LIBRARIES "xerces-c")
message(STATUS "XERCESC at ${XERCESC_DIR}")

set(CLHEP_INCLUDE_DIR "${CLHEP_DIR}/include")
set(CLHEP_LIBRARY_DIR "${CLHEP_DIR}/lib")
set(CLHEP_LIBRARIES "CLHEP")
message(STATUS "CLHEP at ${CLHEP_DIR}")

set(GEANT4_INCLUDE_DIR "${GEANT4_DIR}/include/geant4")
set(GEANT4_LIBRARY_DIR "${GEANT4_DIR}/lib")
execute_process(
    COMMAND ${GEANT4_DIR}/bin/geant4-config --libs
    OUTPUT_VARIABLE GEANT4_LIBRARIES
    OUTPUT_STRIP_TRAILING_WHITESPACE)
message(STATUS "Geant4 at ${GEANT4_DIR}")


link_directories("${XERCESC_LIBRARY_DIR}" "${CLHEP_LIBRARY_DIR}" "${GEANT4_LIBRARY_DIR}" "${DK2NU_LIBRARY_DIR}")
include_directories("${PROJECT_SOURCE_DIR}/include" "${DK2NU_INCLUDE_DIR}" "${GEANT4_INCLUDE_DIR}" "${CLHEP_INCLUDE_DIR}" "${XERCESC_INCLUDE_DIR}")
file(GLOB sources ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB headers ${PROJECT_SOURCE_DIR}/include/*.hh)

ROOT_GENERATE_DICTIONARY(g4lbnedict ${PROJECT_SOURCE_DIR}/include/TrackPoint_t.hh ${PROJECT_SOURCE_DIR}/include/LBNEDataNtp_t.hh  LINKDEF Linkdef.h OPTIONS -p)

add_executable(g4lbne g4lbne.cc ${sources} ${headers} g4lbnedict.cxx)
target_link_libraries(g4lbne ${ROOT_LIBRARIES} Tree ${GEANT4_LIBRARIES} ${CLHEP_LIBRARIES} ${XERCESC_LIBRARIES} ${DK2NU_LIBRARIES})

install(TARGETS g4lbne DESTINATION bin)