include(FetchContent)
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(threadmetry_tests
  parser_test.cpp
  queue_test.cpp
)
target_link_libraries(threadmetry_tests PRIVATE threadmetry_common GTest::gtest_main pthread)
target_include_directories(threadmetry_tests PRIVATE ${CMAKE_SOURCE_DIR})
threadmetry_apply_sanitizers(threadmetry_tests)

include(GoogleTest)
gtest_discover_tests(threadmetry_tests)