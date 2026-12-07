cmake_minimum_required(VERSION 3.16)
project(mkp_brkga LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Tipo de build" FORCE)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "-O3 -march=native")

add_compile_options(-Wall -Wextra -Wpedantic)

# Fontes compartilhadas entre o executável e os testes (preenchidas nas etapas 02-03).
set(MKP_LIB_SOURCES
  src/version.cpp
  src/instance.cpp
  src/solution.cpp
  src/efficiency.cpp
  src/greedy.cpp
  src/local_search.cpp
  src/reference.cpp
  src/decoder.cpp
  src/brkga.cpp
)
add_library(mkp_core STATIC ${MKP_LIB_SOURCES})
target_include_directories(mkp_core PUBLIC src)

add_executable(mkp_brkga src/main.cpp)
target_link_libraries(mkp_brkga PRIVATE mkp_core)

# Tabela de linha de base (guloso e guloso + BL) nas 270 instâncias.
add_executable(mkp_baseline src/baseline_main.cpp)
target_link_libraries(mkp_baseline PRIVATE mkp_core)

# Testes: framework mínimo próprio (sem dependências externas).
add_executable(mkp_tests
  tests/test_main.cpp
  tests/test_rng.cpp
  tests/test_instance.cpp
  tests/test_solution.cpp
  tests/test_brkga.cpp
)
target_link_libraries(mkp_tests PRIVATE mkp_core)
# Garante que assert() continue ativo mesmo em Release.
target_compile_options(mkp_tests PRIVATE -UNDEBUG)
target_compile_definitions(mkp_tests PRIVATE MKP_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

enable_testing()
add_test(NAME mkp_tests COMMAND mkp_tests WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
add_test(NAME cli_reproducibility
         COMMAND ${CMAKE_SOURCE_DIR}/tests/cli_reproducibility.sh $<TARGET_FILE:mkp_brkga> ${CMAKE_SOURCE_DIR}/data)
