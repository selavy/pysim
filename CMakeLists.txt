cmake_minimum_required(VERSION 3.18)
project(pysim LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Python3 REQUIRED COMPONENTS Interpreter Development.Module Development.Embed)

# Cython is needed only at build time to translate kernels to C.
execute_process(
  COMMAND ${Python3_EXECUTABLE} -c "import Cython"
  RESULT_VARIABLE _cython_missing OUTPUT_QUIET ERROR_QUIET)
if(_cython_missing)
  message(FATAL_ERROR
    "Cython not found for ${Python3_EXECUTABLE}. Install it (pip install cython) "
    "or pass -DPython3_EXECUTABLE=<python with cython>.")
endif()

set(KERNEL_DIR ${CMAKE_BINARY_DIR}/kernels)

# add_cython_kernel(<name>): builds kernels/<name>.pyx into an importable module.
function(add_cython_kernel name)
  set(pyx ${CMAKE_SOURCE_DIR}/kernels/${name}.pyx)
  set(c_src ${CMAKE_BINARY_DIR}/cython/${name}.c)
  add_custom_command(
    OUTPUT ${c_src}
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/cython
    COMMAND ${Python3_EXECUTABLE} -m cython -3 ${pyx} -o ${c_src}
    DEPENDS ${pyx}
    COMMENT "Cythonizing ${name}.pyx")
  Python3_add_library(${name} MODULE WITH_SOABI ${c_src})
  set_target_properties(${name} PROPERTIES LIBRARY_OUTPUT_DIRECTORY ${KERNEL_DIR})
endfunction()

add_cython_kernel(add)
add_cython_kernel(sub)

add_executable(pysim src/main.cpp)
target_link_libraries(pysim PRIVATE Python3::Python)
target_compile_definitions(pysim PRIVATE PYSIM_KERNEL_DIR="${KERNEL_DIR}")
add_dependencies(pysim add sub)
