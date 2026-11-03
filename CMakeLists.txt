cmake_minimum_required(VERSION 3.30)
project(su27_flanker VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_SCAN_FOR_MODULES OFF)
include(CTest)

function(configure_first_party target)
  target_compile_features(${target} PUBLIC cxx_std_26)
  target_include_directories(${target} PUBLIC "${PROJECT_SOURCE_DIR}/src")
  set_target_properties(${target} PROPERTIES CXX_EXTENSIONS OFF)
  target_compile_options(${target} PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall;-Wextra;-Wpedantic;-Wconversion;-ffp-contract=off>
  )
endfunction()

add_library(flanker_core
  src/io/binary.cpp src/io/binary.h
  src/resources/archive.cpp src/resources/archive.h
  src/resources/executable.cpp src/resources/executable.h
  src/resources/image.cpp src/resources/image.h
  src/resources/mission.cpp src/resources/mission.h
  src/resources/shape.cpp src/resources/shape.h
)
configure_first_party(flanker_core)

add_executable(flanker_data_check tools/data_check.cpp)
configure_first_party(flanker_data_check)
target_link_libraries(flanker_data_check PRIVATE flanker_core)

if(BUILD_TESTING)
  add_executable(flanker_core_tests tests/core_tests.cpp)
  configure_first_party(flanker_core_tests)
  target_link_libraries(flanker_core_tests PRIVATE flanker_core)
  add_test(NAME core COMMAND flanker_core_tests)
  set(FLANKER_TEST_DATA "" CACHE PATH "Optional original installation for resource checks")
  if(FLANKER_TEST_DATA)
    add_test(NAME original_resources COMMAND flanker_data_check "${FLANKER_TEST_DATA}")
  endif()
endif()
