cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
#----------------------------------------------------------------------------
# Setup the project, first we make sure the compiler is the one corresponding 
# to the ups e7 compiler.. 
#
SET(CMAKE_C_COMPILER "$ENV{GCC_FQ_DIR}/bin/gcc")
SET(CMAKE_CXX_COMPILER "$ENV{GCC_FQ_DIR}/bin/g++")

project(g4lbnf C CXX)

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
		    ${Geant4_INCLUDE_DIR} 
		    $ENV{DK2NU_FQ_DIR}/include
		    $ENV{ROOTSYS}/include
		    )

file(GLOB sources  ${PROJECT_SOURCE_DIR}/src/*.cc)
file(GLOB hheaders ${PROJECT_SOURCE_DIR}/include/*.hh)
file(GLOB headers  ${PROJECT_SOURCE_DIR}/include/*.h)

set(CMAKE_CXX_FLAGS  "${CMAKE_CXX_FLAGS} -g" )
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${PROJECT_SOURCE_DIR}/build) # just for libg4lbnfDict.so


set(libraries ${libraries} 
	      ${ROOT_LIBRARIES}
	      $ENV{ROOTSYS}/lib/libCore.so
	      $ENV{ROOTSYS}/lib/libRIO.so
	      $ENV{ROOTSYS}/lib/libHist.so
	      $ENV{ROOTSYS}/lib/libGpad.so
	      $ENV{ROOTSYS}/lib/libTree.so
	      $ENV{ROOTSYS}/lib/libPhysics.so
	      $ENV{ROOTSYS}/lib/libMathCore.so
	      )

#----------------------------------------------------------------------------
#g4lbnfCint
#
add_custom_command(OUTPUT ${PROJECT_SOURCE_DIR}/g4lbnfCint.cc COMMAND rootcint -f 
                   g4lbnfCint.cc -c include/TrackPoint_t.hh include/LBNEDataNtp_t.hh Linkdef.h)
add_library(g4lbnfDict SHARED ${PROJECT_SOURCE_DIR}/g4lbnfCint.cc
            ${PROJECT_SOURCE_DIR}/src/TrackPoint_t.cc 
	    ${PROJECT_SOURCE_DIR}/src/LBNEDataNtp_t.cc )

#----------------------------------------------------------------------------
#generateVersionAndContext		   
#
add_executable(generateVersionAndContext  generateVersionAndContext.cc )
add_custom_command(OUTPUT ${PROJECT_SOURCE_DIR}/VersionAndContext.cc COMMAND generateVersionAndContext 
                   ${PROJECT_SOURCE_DIR} DEPENDS ${sources} ${headers} ${hheaders} ${physics} )
add_library(myVersion SHARED ${PROJECT_SOURCE_DIR}/VersionAndContext.cc )

#----------------------------------------------------------------------------
#Build g4lbnf
#
link_directories($ENV{CLHEP_LIB_DIR} $ENV{DK2NU_FQ_DIR}/lib ${PROJECT_SOURCE_DIR}/build)
add_executable(g4lbnf g4lbnf.cc ${sources} ${headers} ${hheaders} ${physics} )
#target_link_libraries(g4lbnf myVersion g4lbnfDict ${Geant4_LIBRARIES} libdk2nuTree.so ${ROOT_LIBRARIES} )
target_link_libraries(g4lbnf myVersion g4lbnfDict ${Geant4_LIBRARIES} libdk2nuTree.so ${libraries} )

#----------------------------------------------------------------------------
# Install the executable to 'bin' directory under CMAKE_INSTALL_PREFIX
#
install(TARGETS g4lbnf  DESTINATION bin)

