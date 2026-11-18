add_subdirectory(common)
add_subdirectory(util)
add_subdirectory(core)
add_subdirectory(scmversion)

option(BUILD_DAVSTATION_FRONTEND "Build the DavStation frontend" OFF)

if(BUILD_DAVSTATION_FRONTEND)
  add_subdirectory(davstation)
endif()

if(BUILD_TESTS)
  add_subdirectory(common-tests EXCLUDE_FROM_ALL)
endif()
