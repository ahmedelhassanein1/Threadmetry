add_library(threadmetry_server_lib STATIC
  config.cpp
  shutdown.cpp
  watchdog.cpp
  memory_sink.cpp
  session.cpp
  listener.cpp
)
target_link_libraries(threadmetry_server_lib PUBLIC threadmetry_common pthread)
target_include_directories(threadmetry_server_lib PUBLIC ${CMAKE_SOURCE_DIR})
target_compile_options(threadmetry_server_lib PRIVATE -Wall -Wextra -Wpedantic)

add_executable(threadmetry_server main.cpp)
target_link_libraries(threadmetry_server PRIVATE threadmetry_server_lib)
threadmetry_apply_sanitizers(threadmetry_server)