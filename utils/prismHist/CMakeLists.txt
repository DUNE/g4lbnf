cmake_minimum_required(VERSION 3.10 FATAL_ERROR)

# Built with g4lbnf, or on its own: cmake -S utils/prismHist -B build-prismHist && cmake --build build-prismHist
project(prismHist CXX)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -O3 -std=c++17 -DNDEBUG -fno-omit-frame-pointer")

find_package(ROOT REQUIRED)
include(${ROOT_USE_FILE})

find_path(DK2NU_INCLUDE dk2nu/tree/dk2nu.h)
find_library(DK2NU_LIB NAMES dk2nuTree)
if(NOT DK2NU_LIB OR NOT DK2NU_INCLUDE)
  message(FATAL_ERROR "dk2nu not found. Set up dk2nu (or the g4lbnf spack environment) first.")
endif()

add_executable(prismHist prismHist.cc)
target_include_directories(prismHist PRIVATE ${DK2NU_INCLUDE})
target_link_libraries(prismHist ${DK2NU_LIB} ${ROOT_LIBRARIES})

file(GLOB scripts ${PROJECT_SOURCE_DIR}/*.sh)
add_custom_command(
    TARGET prismHist POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    ${scripts}
    $<TARGET_FILE_DIR:prismHist>
)

#----------------------------------------------------------------------------
# tests, when built with g4lbnf: prismHist must give the same flux as beamHist, bin by bin, on axis,
# 6, 18 and 30 m off axis and at the far detector, for the dk2nu file of the run_1000_evts test
#
if(TARGET beamHist)
  set(TESTS_DIR ${CMAKE_SOURCE_DIR}/tests)
  set(DK2NU_FILES "test_1000_0*.dk2nu.root")

  function(prismHist_test NAME AFTER)
    add_test(NAME ${NAME} COMMAND ${ARGN} WORKING_DIRECTORY ${TESTS_DIR})
    set_tests_properties(${NAME} PROPERTIES DEPENDS "${AFTER}")
  endfunction()

  # beamHist reads positions as integers: 1 m off-axis bins, centered on whole meters, at z = 57400 cm
  prismHist_test(prismHist_ND g4lbnf_run_1000_evts ../bin/prismHist --detector ND --z 57400 --height 300 --decay-position
                 --offaxis-min -0.5 --offaxis-max 36.5 --offaxis-step 1 -i ${DK2NU_FILES} -o prismHist_ND.root)
  prismHist_test(prismHist_FD g4lbnf_run_1000_evts ../bin/prismHist --detector FD -i ${DK2NU_FILES} -o prismHist_FD.root)

  # the comparison itself, if its macro is here
  if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/compareWithBeamHist.C)
    return()
  endif()
  set(COMPARED prismHist_ND prismHist_FD)
  foreach(POSITION "OA0:0 0 57400" "OA6:-600 0 57400" "OA18:-1800 0 57400" "OA30:-3000 0 57400" "FD:0 0 129700000")
    string(REPLACE ":" ";" POSITION "${POSITION}")
    list(GET POSITION 0 LABEL)
    list(GET POSITION 1 XYZ)
    prismHist_test(beamHist_${LABEL} g4lbnf_run_1000_evts ../bin/beamHist -i ${DK2NU_FILES} -n 1200 -e 120
                   "--detector-position=${XYZ}" -o beamHist_at_${LABEL}.root)
    list(APPEND COMPARED beamHist_${LABEL})
  endforeach()
  prismHist_test(prismHist_vs_beamHist "${COMPARED}" root -l -b -q
                 "${CMAKE_CURRENT_SOURCE_DIR}/compareWithBeamHist.C(\"prismHist_ND.root\",\"prismHist_FD.root\",\"beamHist_at_*.root\")")
endif()
