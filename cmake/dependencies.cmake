find_package(OpenGL REQUIRED)
if(NOT TARGET glfw)
  include(FetchContent)
  set(GLFW_BUILD_DOCS OFF CACHE BOOL "Build GLFW documentation")
  set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "Build GLFW examples")
  set(GLFW_BUILD_TESTS OFF CACHE BOOL "Build GLFW tests")
  set(GLFW_INSTALL OFF CACHE BOOL "Install GLFW")
  FetchContent_Declare(glfw
    GIT_REPOSITORY https://github.com/glfw/glfw.git
    GIT_TAG master
    GIT_SHALLOW TRUE
  )
  FetchContent_MakeAvailable(glfw)
endif()

include(FetchContent)
find_package(Threads REQUIRED)
if(APPLE)
  # Homebrew's Boost uses libc++. Flanker's GCC build uses libstdc++.
  set(BOOST_INCLUDE_LIBRARIES program_options)
  FetchContent_Declare(boost
    URL https://github.com/boostorg/boost/releases/download/boost-1.90.0/boost-1.90.0-cmake.tar.xz
    URL_HASH SHA256=aca59f889f0f32028ad88ba6764582b63c916ce5f77b31289ad19421a96c555f
    EXCLUDE_FROM_ALL SYSTEM
  )
  FetchContent_MakeAvailable(boost)
else()
  if(FLANKER_STATIC_RUNTIME)
    set(Boost_USE_STATIC_LIBS ON)
  endif()
  find_package(Boost CONFIG REQUIRED COMPONENTS program_options)
endif()
FetchContent_Declare(miniaudio
  URL https://codeload.github.com/mackron/miniaudio/tar.gz/f40cf03f80cdb7e741d43e53b7e706e8c1394bcf
  URL_HASH SHA256=412326cf55133404cbfb81ec8974b10149dc68732ce5bdeee8ba9cfc2695d646
  SOURCE_SUBDIR unused_upstream_build
)
FetchContent_MakeAvailable(miniaudio)
