cmake_minimum_required(VERSION 3.21)
project(log_analyzer LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(BUILD_TESTS ON)

include(FetchContent)
FetchContent_Declare(clargs
  GIT_REPOSITORY https://github.com/Varcrow/clargs.git
  GIT_TAG v0.1.1
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(clargs)

add_executable(${PROJECT_NAME} "src/main.cpp" "src/log_parser.cpp")
target_include_directories(${PROJECT_NAME} PRIVATE "include")
target_link_libraries(${PROJECT_NAME} PRIVATE clargs::clargs)
