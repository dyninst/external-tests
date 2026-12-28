cmake_minimum_required(VERSION 3.14.0 FATAL_ERROR)
project(Dyninst-External-Tests)

# Tests that drive a live process (create, attach, dlopen) need ProcControl.
# Turning this off leaves the tests that only rewrite files on disk.
option(
  DYNINST_ENABLE_DYNAMIC_TESTS
  "Enable building and executing tests that drive a live process"
  ON
)

find_package(Dyninst 13.0.0 REQUIRED)

include(CTest)

# cmake/common is a copy of Dyninst's, shared unchanged; see its README.md
list(
  APPEND CMAKE_MODULE_PATH
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake"
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/common/ctest"
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/common/gersemi"
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/common/warnings"
)
# The largest stack frame here is about 4 KiB (a path buffer)
set(REQUESTED_MAX_FRAME_SIZE 8192)
include(DyninstWarnings)
include(DyninstTestRequirements)

# The cmake-check and cmake-reformat targets, with the pinned gersemi
set(
  DYNINST_GERSEMI_VERSIONS_FILE
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/dependencies.versions"
)
include(DyninstCMakeFormat)

add_subdirectory(common)
add_subdirectory(dataflowAPI)
add_subdirectory(dynC_API)
add_subdirectory(dyninstAPI)
add_subdirectory(generic)
add_subdirectory(instructionAPI)
add_subdirectory(parseAPI)
add_subdirectory(patchAPI)
add_subdirectory(proccontrol)
add_subdirectory(stackwalk)
add_subdirectory(symtab)
