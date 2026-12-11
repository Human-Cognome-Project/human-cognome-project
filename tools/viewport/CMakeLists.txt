cmake_minimum_required(VERSION 3.20)
project(hcp_viewport LANGUAGES CXX)

find_package(Threads REQUIRED)
set(web_root "${CMAKE_CURRENT_BINARY_DIR}/web")
foreach(asset index.html viewport.css vendor/viewer.bundle.js vendor/viewer.bundle.js.LEGAL.txt
    vendor/THREE-LICENSE.MIT vendor/AJV-LICENSE.MIT)
  configure_file("${asset}" "${web_root}/${asset}" COPYONLY)
endforeach()

add_executable(viewport_serve native/serve_main.cpp)
target_compile_features(viewport_serve PRIVATE cxx_std_17)
target_compile_options(viewport_serve PRIVATE -Wall -Wextra -Werror)
target_compile_definitions(viewport_serve PRIVATE HCP_VIEWPORT_WEB_ROOT="${web_root}")
target_link_libraries(viewport_serve PRIVATE Threads::Threads)
