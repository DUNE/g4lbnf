cmake_minimum_required(VERSION 3.10 FATAL_ERROR)
#----------------------------------------------------------------------------
# Setup the project
project(g4lbnf C CXX)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib)
set(CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} -g -O3 -std=c++17 -DNDEBUG -fno-omit-frame-pointer" )

include(CTest)

#----------------------------------------------------------------------------
# Setup geant4, root and boost
#
find_package(Geant4 REQUIRED)
include(${Geant4_USE_FILE})
include_directories(${Geant4_INCLUDE_DIRS})

find_package(ROOT REQUIRED)
include(${ROOT_USE_FILE})
find_package(Boost CONFIG REQUIRED COMPONENTS program_options)

#----------------------------------------------------------------------------
# Locate sources and headers for this project
#
include_directories(${PROJECT_SOURCE_DIR}/include )
		  
file(GLOB sources  ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB hheaders ${PROJECT_SOURCE_DIR}/include/*.hh)
file(GLOB headers  ${PROJECT_SOURCE_DIR}/include/*.h)

find_path(DK2NU_INCLUDE dk2nu/tree/dk2nu.h)
include_directories(${DK2NU_INCLUDE})

find_library(DK2NU_LIB
	     NAMES libdk2nuTree.so)      

#----------------------------------------------------------------------------
# g4lbnfCint
root_generate_dictionary(g4lbnfCint ${PROJECT_SOURCE_DIR}/include/LBNFTrackVolData.hh ${PROJECT_SOURCE_DIR}/include/LBNFMuMonData.hh LINKDEF ${PROJECT_SOURCE_DIR}/Linkdef.h NOINSTALL)
add_library(g4lbnfDict SHARED g4lbnfCint.cxx
            ${PROJECT_SOURCE_DIR}/src/LBNFTrackVolData.cc
            ${PROJECT_SOURCE_DIR}/src/LBNFMuMonData.cc 
  	   )
add_custom_command(TARGET g4lbnfDict POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE_DIR:g4lbnfDict>/libg4lbnfCint_rdict.pcm" "$<TARGET_FILE_DIR:g4lbnf>/")

#----------------------------------------------------------------------------
# generateVersionAndContext		   
#
add_executable(generateVersionAndContext generateVersionAndContext.cc )
add_custom_command(OUTPUT ${PROJECT_SOURCE_DIR}/VersionAndContext.cc
                   COMMAND $<TARGET_FILE:generateVersionAndContext> "${PROJECT_SOURCE_DIR}"
		   DEPENDS generateVersionAndContext ${sources} ${headers} ${hheaders} )
add_library(myVersion SHARED ${PROJECT_SOURCE_DIR}/VersionAndContext.cc )

#----------------------------------------------------------------------------
# build g4lbnf
#
link_directories($ENV{CLHEP_LIB_DIR} ${CMAKE_BINARY_DIR})
add_executable(g4lbnf g4lbnf.cc ${sources} ${headers} ${hheaders} g4lbnfCint.cxx)
target_link_libraries(g4lbnf myVersion ${Geant4_LIBRARIES} ${DK2NU_LIB} ${ROOT_LIBRARIES} ${Boost_LIBRARIES})

#----------------------------------------------------------------------------
# build tools
#
add_subdirectory(utils/beamHist)
add_subdirectory(utils/prismHist)
add_subdirectory(ProductionScripts)

#----------------------------------------------------------------------------
# build ppfx (if present)
#
if(IS_DIRECTORY "ppfx")
  find_package(ROOT REQUIRED COMPONENTS Tree EG)

  file(GLOB PPFXPROGS  ${PROJECT_SOURCE_DIR}/ppfx/src/*.C)
  file(GLOB PPFXSOURCES  ${PROJECT_SOURCE_DIR}/ppfx/src/*.cpp)

  include_directories(${PROJECT_SOURCE_DIR}/ppfx/include)
  add_library(ppfx SHARED ${PPFXSOURCES})
  target_compile_options(ppfx PRIVATE -w)
  set_target_properties(ppfx PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/ppfx/lib"
  )
  foreach(PPFXPROG ${PPFXPROGS})
    get_filename_component(FILENAME ${PPFXPROG} NAME_WE)
    add_executable(${FILENAME} ${PPFXPROG})
    target_compile_options(${FILENAME} PRIVATE -w)
    target_link_libraries(${FILENAME} ${DK2NU_LIB} ${ROOT_LIBRARIES} ${EG_LIB} ppfx )
    set_target_properties(${FILENAME} PROPERTIES
      RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/ppfx/bin"
    )
  endforeach()
endif()

#----------------------------------------------------------------------------
# tests
#
file(MAKE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/tests")
file(CREATE_LINK
  "${CMAKE_CURRENT_SOURCE_DIR}/gdml"
  "${CMAKE_CURRENT_SOURCE_DIR}/tests/gdml"
  SYMBOLIC
)
file(GLOB CI_TESTS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/macros/tests/*.mac")
foreach(TEST_FILE IN LISTS CI_TESTS)
    # Extract the filename without directory/extension for a clean test name
    get_filename_component(TEST_NAME "${TEST_FILE}" NAME_WE)

    # Register the test, passing the file path as an argument
    add_test(
        NAME "g4lbnf_${TEST_NAME}"
        COMMAND ../bin/g4lbnf "${TEST_FILE}"
	      WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests
    )
endforeach()

add_test(NAME beamHist_nom 
         COMMAND ../bin/beamHist -i "test_1000_0*.dk2nu.root" -o beamHist_nom.root
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests/)
set_tests_properties(beamHist_nom PROPERTIES DEPENDS g4lbnf_run_1000_evts)
add_test(NAME beamHist_dps 
         COMMAND ../bin/beamHist -i "test_1000_s*.dk2nu.root" -o beamHist_dps.root
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests/)
set_tests_properties(beamHist_dps PROPERTIES DEPENDS g4lbnf_run_1000_evts_simple_decay_pipe)
add_test(NAME plotBeamHist.py_nom 
         COMMAND ../bin/plotBeamHist.py -i beamHist_nom.root -o plots_beamHist_nom.pdf
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests/)
set_tests_properties(plotBeamHist.py_nom PROPERTIES DEPENDS beamHist_nom)
add_test(NAME plotBeamHist.py_dps 
         COMMAND ../bin/plotBeamHist.py -i beamHist_dps.root -o plots_beamHist_dps.pdf
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests/)
set_tests_properties(plotBeamHist.py_dps PROPERTIES DEPENDS beamHist_dps)

add_test(NAME compareBeamHist.py 
         COMMAND ../bin/compareBeamHist.py -i beamHist_nom.root beamHist_dps.root -o plots_compare.pdf
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests/)
set_tests_properties(compareBeamHist.py PROPERTIES DEPENDS "beamHist_nom;beamHist_dps")
add_test(NAME mergeBeamHist.py 
         COMMAND ../bin/mergeBeamHist.py -i beamHist_nom.root beamHist_dps.root -o beamHist_merged.root
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/tests/)
set_tests_properties(mergeBeamHist.py PROPERTIES DEPENDS "beamHist_nom;beamHist_dps")

add_test(NAME submit_flux.py 
         COMMAND ProductionScripts/submit_flux.py -f 1 -l 2 -m macros/OfficialEngDesignSept2021.mac -V test -d
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
add_test(NAME submit_flux_systematic_variations.py 
         COMMAND ProductionScripts/submit_flux_systematic_variations.py -f 1 -l 2 -m macros/OfficialEngDesignSept2021_sysvar.mac -V test -D
         WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR})
