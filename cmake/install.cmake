# Only install named runtime files. Game resources, captures and build tools stay local.
install(TARGETS flanker RUNTIME DESTINATION . COMPONENT Runtime)
install(FILES README.md NOTICE.md DESTINATION . COMPONENT Runtime)
install(FILES docs/validation.md docs/build-release.md DESTINATION docs COMPONENT Runtime)
install(FILES "${miniaudio_SOURCE_DIR}/LICENSE" DESTINATION licenses/miniaudio COMPONENT Runtime)
if(DEFINED glfw_SOURCE_DIR AND EXISTS "${glfw_SOURCE_DIR}/LICENSE.md")
  install(FILES "${glfw_SOURCE_DIR}/LICENSE.md" DESTINATION licenses/glfw COMPONENT Runtime)
endif()
