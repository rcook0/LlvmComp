cmake_minimum_required(VERSION 3.16)
project(MyCompilerV2 LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED YES)

find_package(LLVM REQUIRED CONFIG)
message(STATUS "Using LLVM ${LLVM_PACKAGE_VERSION}")
include_directories(${LLVM_INCLUDE_DIRS} include)
add_definitions(${LLVM_DEFINITIONS})

add_custom_command(
  OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/lexer.cpp
  COMMAND re2c -o lexer.cpp ${CMAKE_CURRENT_SOURCE_DIR}/src/lexer.re
  DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/src/lexer.re
  VERBATIM
)

find_package(BISON REQUIRED)
BISON_TARGET(Parser ${CMAKE_CURRENT_SOURCE_DIR}/src/parser.y ${CMAKE_CURRENT_BINARY_DIR}/parser.cpp
             DEFINES_FILE ${CMAKE_CURRENT_BINARY_DIR}/parser.hpp)

add_executable(mycompiler
  ${BISON_Parser_OUTPUTS}
  ${CMAKE_CURRENT_BINARY_DIR}/lexer.cpp
  src/ast.cpp
  src/semantic.cpp
  src/codegen.cpp
  src/main.cpp
  runtime/runtime.c
)

llvm_map_components_to_libnames(LLVM_LIBS core irreader support analysis passes)
target_link_libraries(mycompiler PRIVATE ${LLVM_LIBS})
target_include_directories(mycompiler PRIVATE ${CMAKE_CURRENT_BINARY_DIR})
