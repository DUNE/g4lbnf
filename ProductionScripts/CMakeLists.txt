cmake_minimum_required(VERSION 3.10 FATAL_ERROR)

project(histo)

find_package(ROOT REQUIRED)
find_library(DK2NU_LIB NAMES libdk2nuTree.so)

foreach(SUFFIX "" Alcove Prism)
  add_executable(makeFluxHistograms${SUFFIX}L ${PROJECT_SOURCE_DIR}/makeFluxHistograms${SUFFIX}L.cc ${PROJECT_SOURCE_DIR}/eventRates${SUFFIX}L.cc ${PROJECT_SOURCE_DIR}/eventRates${SUFFIX}.h)
  target_link_libraries(makeFluxHistograms${SUFFIX}L ${DK2NU_LIB} ${ROOT_LIBRARIES})
endforeach()

foreach(FNAME aggregateFluxFilesL aggregateAlcoveFilesL merge_histosL merge_AggregatedAlcoveHistosL)
  add_executable(${FNAME} ${PROJECT_SOURCE_DIR}/${FNAME}.cc)
  target_link_libraries(${FNAME} ${DK2NU_LIB} ${ROOT_LIBRARIES})
endforeach()

