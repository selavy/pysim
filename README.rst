pysim
=====

A minimal CMake-based C++ "Hello world" application.

Requirements
------------

- CMake (>= 3.10)
- GCC 12 (``gcc-12`` / ``g++-12``)

Building
--------

Configure and build using GCC 12::

    cmake -S . -B build -DCMAKE_C_COMPILER=gcc-12 -DCMAKE_CXX_COMPILER=g++-12
    cmake --build build

Running
-------

::

    ./build/pysim

Expected output::

    Hello world
