cmake_minimum_required(VERSION 3.15)
project(ContainerVM C)

set(CMAKE_C_STANDARD 11)

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# --- CLI Tool ---
add_executable(cvm_cli src/cli/main.c)

# --- TUI Dashboard ---
add_executable(cvm_dashboard src/tui/tui_main.c)

# --- Test Payload Generator ---
add_executable(generate_bin tests/generate_bin.c)

# --- Common Includes ---
target_include_directories(cvm_cli PRIVATE src/include)
target_include_directories(cvm_dashboard PRIVATE src/include)

# Note: The Kernel Driver (ContainerVM.sys) is typically built with MSBuild .vcxproj
# because CMake support for WDK is limited.
# However, these User Mode tools will build fine with MSVC.

message(STATUS "Build ready: cvm_cli, cvm_dashboard, generate_bin")
