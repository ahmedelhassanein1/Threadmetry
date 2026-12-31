add_library(threadmetry_common STATIC
  parser.cpp
  codec.cpp
  validate.cpp
)
target_include_directories(threadmetry_common PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_compile_options(threadmetry_common PRIVATE -Wall -Wextra -Wpedantic)