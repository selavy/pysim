pysim
=====

Generates two lists of random integers, picks a kernel written in Cython, runs
it on each zipped pair ``(a[i], b[i])``, and prints the sum of the results
(starting from 0).

``pysim`` also passes each kernel a callback, which the kernel calls whenever
``a`` is even. The callback increments a counter in the C++ program, and the
final count is printed after the result.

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
loop rather than called once per element. The callback is inlined too, so the
loop is still vectorized.

Requirements
------------

- CMake (>= 3.18)
- GCC 12 (``gcc-12`` / ``g++-12``)
- Python 3 with development headers (Cython-generated code needs the Python
  runtime, which ``pysim`` embeds)
- Cython (build time only, for ``pysim``)
- numba (run time only, for ``numbasim``)

On macOS with Homebrew::

    brew install cmake gcc@12 python

Building
--------

1. Create a virtualenv in the project root and install Cython into it::

       python3 -m venv .venv
       .venv/bin/pip install cython numba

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

   This produces the ``build/pysim`` executable with every kernel compiled in,
   and the ``build/numbasim`` executable (see `numbasim`_ below).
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

    a = [88, 80, 35, 86, 65, 25, 58, 69, 18, 41]
    b = [35, 91, 44, 87, 47, 45, 96, 40, 24, 37]
    result = 1111
    callbacks = 5

``callbacks`` is the number of even values in ``a``.

Run the ``a - b`` kernel::

    ./build/pysim sub

Run the ``a + b`` kernel on 5-element lists::

    ./build/pysim add 5

An unknown kernel name prints an error and the usage, and exits with
status 1.

Writing a kernel
----------------

1. Create ``kernels/<name>.pyx`` defining a ``cdef public`` function named
   ``kernel_<name>`` with this signature. It must call ``callback(ctx)``
   whenever ``a`` is even::

       # cython: language_level=3, cdivision=True

       cdef public long long kernel_mul(long long a, long long b,
                                        void (*callback)(void*) noexcept nogil,
                                        void* ctx) noexcept nogil:
           if a % 2 == 0:
               callback(ctx)
           return a * b

   ``cdivision=True`` makes ``%`` use C semantics, which avoids extra
   sign-handling code in the loop.

2. Add the name to ``PYSIM_KERNELS`` in ``CMakeLists.txt``::

       set(PYSIM_KERNELS add sub mul)

3. Rebuild with ``cmake --build build``. CMake regenerates the kernel table,
   so ``main.cpp`` needs no changes, and the new kernel can be run with
   ``./build/pysim mul``.

numbasim
========

``numbasim`` is the same program with kernels written in numba instead of
Cython. It takes the same arguments and prints the same output::

    ./build/numbasim [kernel] [count]
    ./build/numbasim sub 5

The kernels are ``numba_kernels/add.py`` and ``numba_kernels/sub.py``.

How it differs from ``pysim``
-----------------------------

numba compiles when the program runs, not when it's built. ``numbasim``
embeds Python, imports the kernel module (which makes numba compile its
``@cfunc``), and calls the resulting machine code through a function pointer.
This means:

- Kernels are plain ``.py`` files. You can add or edit one without rebuilding
  ``numbasim``.
- The kernel can't be inlined into the C++ loop, because the C++ compiler never
  sees it. Each element costs an indirect call, and the loop isn't vectorized.
- Startup is slower. The first run of a kernel compiles it (about 0.7 s);
  numba caches the result in ``numba_kernels/__pycache__``, so later runs
  start in about 0.25 s.

``numbasim`` runs Python as the interpreter CMake was configured with
(``Python3_EXECUTABLE``), so numba must be installed in that environment.

Writing a numba kernel
----------------------

Create ``numba_kernels/<name>.py`` defining ``kernel`` with the shared
signature, and run it with ``./build/numbasim <name>``::

    from numba import cfunc

    from numbasim_support import KERNEL_SIGNATURE, call_callback


    @cfunc(KERNEL_SIGNATURE, cache=True)
    def kernel(a, b, callback, ctx):
        if a % 2 == 0:
            call_callback(callback, ctx)
        return a * b

numba can't call a C function pointer it receives as an argument, so
``numbasim_support.call_callback`` generates that call directly in LLVM IR.

numba's cache only tracks changes to the kernel's own file. After editing
``numbasim_support.py``, delete ``numba_kernels/__pycache__``.
