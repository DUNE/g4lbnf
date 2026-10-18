cmake_minimum_required(VERSION 3.10 FATAL_ERROR)
#----------------------------------------------------------------------------
# Setup the project
project(g4lbnf C CXX)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/bin)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib)
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/lib)
set(CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} -g -O3 -std=c++17 -DNDEBUG -fno-omit-frame-pointer" )

#----------------------------------------------------------------------------
# Setup geant4, root and boost
#
find_package(Geant4 REQUIRED)
include(${Geant4_USE_FILE})
find_package(ROOT REQUIRED)
include(${ROOT_USE_FILE})
find_package(Boost CONFIG REQUIRED COMPONENTS program_options)

#----------------------------------------------------------------------------
# Locate sources and headers for this project
#
include_directories(${PROJECT_SOURCE_DIR}/include
		    $ENV{CMAKE_PREFIX_PATH}/include
		  )
# Geant4 11 adds its headers as SYSTEM includes, which rootcling does not see; name them explicitly
include_directories(${Geant4_INCLUDE_DIRS})
		  
# On SL7 have to add dk2nu include dir 
if (DEFINED ENV{DK2NU_FQ_DIR})
  include_directories($ENV{DK2NU_FQ_DIR}/include)
endif()

file(GLOB sources  ${PROJECT_SOURCE_DIR}/src/*.cc)
# The worm-plot graphics system uses vis classes removed in Geant4 11; build it only for 10.x
if(Geant4_VERSION VERSION_GREATER_EQUAL 11.0)
  list(FILTER sources EXCLUDE REGEX "LBNFWormPlot")
endif()
file(GLOB hheaders ${PROJECT_SOURCE_DIR}/include/*.hh)
file(GLOB headers  ${PROJECT_SOURCE_DIR}/include/*.h)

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
                   COMMAND ${CMAKE_COMMAND} -E env
                   G4LBNE_DIR="${PROJECT_SOURCE_DIR}"
                   $<TARGET_FILE_DIR:generateVersionAndContext>/generateVersionAndContext ${PROJECT_SOURCE_DIR}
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
add_subdirectory(ProductionScripts)
       
