cmake_minimum_required(VERSION 3.18)
project(pysim LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Kernels live in a different translation unit from the loop that calls them,
# so inlining them requires link-time optimization.
include(CheckIPOSupported)
check_ipo_supported(RESULT PYSIM_LTO OUTPUT _lto_error LANGUAGES C CXX)
if(NOT PYSIM_LTO)
  message(WARNING "Link-time optimization unavailable; kernels will not be inlined:\n${_lto_error}")
endif()

find_package(Python3 REQUIRED COMPONENTS Interpreter Development.Embed)

# Cython is needed only at build time to translate kernels to C.
execute_process(
  COMMAND ${Python3_EXECUTABLE} -c "import Cython"
  RESULT_VARIABLE _cython_missing OUTPUT_QUIET ERROR_QUIET)
if(_cython_missing)
  message(FATAL_ERROR
    "Cython not found for ${Python3_EXECUTABLE}. Install it (pip install cython) "
    "or pass -DPython3_EXECUTABLE=<python with cython>.")
endif()

# Each name builds kernels/<name>.pyx, which must define kernel_<name>.
set(PYSIM_KERNELS add sub)

set(CYTHON_OUT ${CMAKE_BINARY_DIR}/cython)
set(kernel_sources)
set(kernel_includes)
set(kernel_entries)
foreach(name IN LISTS PYSIM_KERNELS)
  set(pyx ${CMAKE_SOURCE_DIR}/kernels/${name}.pyx)
  add_custom_command(
    OUTPUT ${CYTHON_OUT}/${name}.c ${CYTHON_OUT}/${name}.h
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CYTHON_OUT}
    COMMAND ${Python3_EXECUTABLE} -m cython -3 ${pyx} -o ${CYTHON_OUT}/${name}.c
    DEPENDS ${pyx}
    COMMENT "Cythonizing ${name}.pyx")
  list(APPEND kernel_sources ${CYTHON_OUT}/${name}.c)
  string(APPEND kernel_includes "#include \"${name}.h\"\n")
  string(APPEND kernel_entries " X(${name})")
endforeach()

file(CONFIGURE OUTPUT ${CYTHON_OUT}/kernels.h CONTENT
"#pragma once
// Lets several Cython public headers be included in one translation unit.
#ifndef CYTHON_EXTERN_C
#  ifdef __cplusplus
#    define CYTHON_EXTERN_C extern \"C\"
#  else
#    define CYTHON_EXTERN_C extern
#  endif
#endif
${kernel_includes}
#define PYSIM_KERNELS(X)${kernel_entries}
")

add_executable(pysim src/main.cpp ${kernel_sources})
target_include_directories(pysim PRIVATE ${CYTHON_OUT})
target_link_libraries(pysim PRIVATE Python3::Python)
set_property(TARGET pysim PROPERTY INTERPROCEDURAL_OPTIMIZATION ${PYSIM_LTO})

# numbasim: same program, but kernels are numba cfuncs in numba_kernels/*.py,
# JIT-compiled when the program starts. numba is needed only at runtime.
add_executable(numbasim src/numbasim.cpp)
target_link_libraries(numbasim PRIVATE Python3::Python)
target_compile_definitions(numbasim PRIVATE
  NUMBASIM_PYTHON="${Python3_EXECUTABLE}"
  NUMBASIM_KERNEL_DIR="${CMAKE_SOURCE_DIR}/numba_kernels")
