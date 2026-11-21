pysim
=====

Generates two lists of random integers, picks a kernel written in Cython, runs
it on each zipped pair ``(a[i], b[i])``, and prints the sum of the results
(starting from 0).

Two kernels are included, selected by name on the command line:

=========  ======================  ===========
Kernel     Source                  Computes
=========  ======================  ===========
``add``    ``kernels/add.pyx``     ``a + b``
``sub``    ``kernels/sub.pyx``     ``a - b``
=========  ======================  ===========

``add`` is the default.

The kernels are compiled into the ``pysim`` executable, and the build uses
``-O3`` with link-time optimization, so the kernel is inlined into the summing
loop (and the loop is vectorized) rather than called once per element.

Requirements
------------

- CMake (>= 3.18)
- GCC 12 (``gcc-12`` / ``g++-12``)
- Python 3 with development headers (Cython-generated code needs the Python
  runtime, which ``pysim`` embeds)
- Cython (build time only)

On macOS with Homebrew::

    brew install cmake gcc@12 python

Building
--------

1. Create a virtualenv in the project root and install Cython into it::

       python3 -m venv .venv
       .venv/bin/pip install cython

2. Configure with GCC 12, pointing CMake at the virtualenv's Python so it can
   find Cython::

       cmake -S . -B build \
             -DCMAKE_C_COMPILER=gcc-12 \
             -DCMAKE_CXX_COMPILER=g++-12 \
             -DPython3_EXECUTABLE=$PWD/.venv/bin/python

   The build type defaults to ``Release`` (``-O3``). Pass
   ``-DCMAKE_BUILD_TYPE=Debug`` for an unoptimized build. If the compiler
   doesn't support link-time optimization, CMake prints a warning and the build
   still works, but the kernels won't be inlined.

3. Build::

       cmake --build build

   This produces the ``build/pysim`` executable with every kernel compiled in.
   The C code and headers Cython generates go in ``build/cython/``.

After editing ``src/main.cpp`` or a ``.pyx`` kernel, rerun step 3. To start
over from scratch, delete ``build/`` and repeat steps 2 and 3.

Running
-------

::

    ./build/pysim [kernel] [count]

- ``kernel``: name of the kernel to run, ``add`` or ``sub`` (default ``add``).
- ``count``: number of elements in each random list (default ``10``).

``./build/pysim --help`` prints the usage.

Run with the defaults (the ``a + b`` kernel on two lists of 10 numbers)::

    ./build/pysim

Example output (the numbers are random each run)::

    a = [40, 90, 12, 98, 85, 25, 64, 1, 49, 0]
    b = [97, 57, 39, 74, 47, 6, 85, 58, 75, 38]
    result = 1040

Run the ``a - b`` kernel::

    ./build/pysim sub

Run the ``a + b`` kernel on 5-element lists::

    ./build/pysim add 5

An unknown kernel name prints an error and the usage, and exits with
status 1.

Writing a kernel
----------------

1. Create ``kernels/<name>.pyx`` defining a ``cdef public`` function named
   ``kernel_<name>`` with this signature::

       cdef public long long kernel_mul(long long a, long long b) noexcept nogil:
           return a * b

2. Add the name to ``PYSIM_KERNELS`` in ``CMakeLists.txt``::

       set(PYSIM_KERNELS add sub mul)

3. Rebuild with ``cmake --build build``. CMake regenerates the kernel table,
   so ``main.cpp`` needs no changes, and the new kernel can be run with
   ``./build/pysim mul``.
