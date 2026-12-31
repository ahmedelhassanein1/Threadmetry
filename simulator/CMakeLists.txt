add_executable(threadmetry_sim
  main.cpp
  device.cpp
)
target_link_libraries(threadmetry_sim PRIVATE threadmetry_common pthread)
target_include_directories(threadmetry_sim PRIVATE ${CMAKE_SOURCE_DIR})
target_compile_options(threadmetry_sim PRIVATE -Wall -Wextra -Wpedantic)
threadmetry_apply_sanitizers(threadmetry_sim)