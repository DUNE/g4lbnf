cmake_minimum_required(VERSION 3.10 FATAL_ERROR)

project(beamHist C CXX)
set(CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} -g -O3 -std=c++17 -DNDEBUG -fno-omit-frame-pointer" )

find_package(ROOT REQUIRED COMPONENTS EG)
include(${ROOT_USE_FILE})
find_package(Boost CONFIG REQUIRED COMPONENTS program_options)

find_library(DK2NU_LIB
             NAMES libdk2nuTree.so)
	     
add_executable(beamHist beamHist.cc)
target_link_libraries(beamHist ${Boost_LIBRARIES} ${DK2NU_LIB} ${ROOT_LIBRARIES})

add_custom_command(
    TARGET beamHist POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${PROJECT_SOURCE_DIR}/mergeBeamHist.py ${PROJECT_SOURCE_DIR}/plotBeamHist.py
    $<TARGET_FILE_DIR:beamHist>
)
