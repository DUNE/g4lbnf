cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
#----------------------------------------------------------------------------
# Setup the project
project(g4lbnf C CXX)
set(CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} -g -O3 -std=c++17 -DNDEBUG -fno-omit-frame-pointer" )
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/build) # just for libg4lbnfDict.so

#----------------------------------------------------------------------------
# Setup geant4 and root
#
find_package(Geant4 REQUIRED)
include(${Geant4_USE_FILE})
find_package(ROOT REQUIRED)

#----------------------------------------------------------------------------
# Locate sources and headers for this project
#
include_directories(${PROJECT_SOURCE_DIR}/include
                    ${PROJECT_SOURCE_DIR}
                    ${ROOT_INCLUDE_DIRS}
		    $ENV{CMAKE_PREFIX_PATH}/include
		  )
		  
# On SL7 have to add dk2nu include dir 
if (DEFINED ENV{DK2NU_FQ_DIR})
  include_directories($ENV{DK2NU_FQ_DIR}/include)
endif()

file(GLOB sources  ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB hheaders ${PROJECT_SOURCE_DIR}/include/*.hh)
file(GLOB headers  ${PROJECT_SOURCE_DIR}/include/*.h)

find_library(DK2NU_LIB
	     NAMES libdk2nuTree.so)      
		
#----------------------------------------------------------------------------
#g4lbnfCint

add_custom_command(OUTPUT ${PROJECT_SOURCE_DIR}/build/g4lbnfCint.cc
  COMMAND rootcint -f ${PROJECT_SOURCE_DIR}/build/g4lbnfCint.cc -c include/TrackPoint_t.hh include/LBNEDataNtp_t.hh Linkdef.h
)
add_library(g4lbnfDict SHARED ${PROJECT_SOURCE_DIR}/build/g4lbnfCint.cc
            ${PROJECT_SOURCE_DIR}/src/TrackPoint_t.cc 
	    ${PROJECT_SOURCE_DIR}/src/LBNEDataNtp_t.cc
	   )

#----------------------------------------------------------------------------
#generateVersionAndContext		   
#
add_executable(generateVersionAndContext  generateVersionAndContext.cc )
add_custom_command(OUTPUT ${PROJECT_SOURCE_DIR}/VersionAndContext.cc COMMAND generateVersionAndContext 
                   ${PROJECT_SOURCE_DIR} DEPENDS ${sources} ${headers} ${hheaders} )
add_library(myVersion SHARED ${PROJECT_SOURCE_DIR}/VersionAndContext.cc )

#----------------------------------------------------------------------------
#histograms
#
foreach(SUFFIX "" Alcove Prism)
  add_executable(makeFluxHistograms${SUFFIX}L ${PROJECT_SOURCE_DIR}/ProductionScripts/makeFluxHistograms${SUFFIX}L.cc ${PROJECT_SOURCE_DIR}/ProductionScripts/eventRates${SUFFIX}L.cc ${PROJECT_SOURCE_DIR}/ProductionScripts/eventRates${SUFFIX}.h)
  target_link_libraries(makeFluxHistograms${SUFFIX}L ${DK2NU_LIB} ${ROOT_LIBRARIES})
  set_target_properties(makeFluxHistograms${SUFFIX}L PROPERTIES 
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/ProductionScripts/"
)
endforeach()

foreach(FNAME aggregateFluxFilesL aggregateAlcoveFilesL merge_histosL merge_AggregatedAlcoveHistosL)
  add_executable(${FNAME} ${PROJECT_SOURCE_DIR}/ProductionScripts/${FNAME}.cc)
  target_link_libraries(${FNAME} ${DK2NU_LIB} ${ROOT_LIBRARIES})
  set_target_properties(${FNAME} PROPERTIES 
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_SOURCE_DIR}/ProductionScripts/"
  )
endforeach()

#----------------------------------------------------------------------------
#Build g4lbnf
#
link_directories($ENV{CLHEP_LIB_DIR} ${PROJECT_SOURCE_DIR}/build)
add_executable(g4lbnf g4lbnf.cc ${sources} ${headers} ${hheaders} )
target_link_libraries(g4lbnf myVersion g4lbnfDict ${Geant4_LIBRARIES} ${DK2NU_LIB} ${ROOT_LIBRARIES} )


