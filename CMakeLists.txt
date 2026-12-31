cmake_minimum_required(VERSION 3.20)
project(threadmetry VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

option(THREADMETRY_SANITIZE_ADDRESS "Build with AddressSanitizer" OFF)
option(THREADMETRY_SANITIZE_THREAD "Build with ThreadSanitizer" OFF)

if(THREADMETRY_SANITIZE_ADDRESS AND THREADMETRY_SANITIZE_THREAD)
  message(FATAL_ERROR "Do not enable ASan and TSan in the same binary")
endif()

function(threadmetry_apply_sanitizers target)
  if(THREADMETRY_SANITIZE_ADDRESS)
    target_compile_options(${target} PRIVATE -fsanitize=address -fno-omit-frame-pointer)
    target_link_options(${target} PRIVATE -fsanitize=address)
  elseif(THREADMETRY_SANITIZE_THREAD)
    target_compile_options(${target} PRIVATE -fsanitize=thread -fno-omit-frame-pointer)
    target_link_options(${target} PRIVATE -fsanitize=thread)
  endif()
endfunction()

add_subdirectory(common)
add_subdirectory(server)
add_subdirectory(simulator)

enable_testing()
add_subdirectory(tests)
