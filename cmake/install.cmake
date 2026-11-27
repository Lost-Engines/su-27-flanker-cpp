# Install only the curated runtime and bundled resources.
install(TARGETS flanker RUNTIME DESTINATION . COMPONENT Runtime)
install(FILES README.md NOTICE.md DESTINATION . COMPONENT Runtime)
install(FILES licenses/boost/LICENSE_1_0.txt DESTINATION licenses/boost COMPONENT Runtime)
install(FILES docs/validation.md docs/build-release.md docs/assets.md DESTINATION docs COMPONENT Runtime)
install(FILES "${miniaudio_SOURCE_DIR}/LICENSE" DESTINATION licenses/miniaudio COMPONENT Runtime)
if(DEFINED glfw_SOURCE_DIR AND EXISTS "${glfw_SOURCE_DIR}/LICENSE.md")
  install(FILES "${glfw_SOURCE_DIR}/LICENSE.md" DESTINATION licenses/glfw COMPONENT Runtime)
endif()

foreach(name IN LISTS FLANKER_ASSET_FILES)
  get_filename_component(directory "${name}" DIRECTORY)
  install(FILES "${PROJECT_SOURCE_DIR}/assets/${name}" DESTINATION "assets/${directory}" COMPONENT Runtime)
endforeach()
