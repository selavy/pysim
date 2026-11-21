pysim
=====

Generates two lists of random integers, loads a kernel written in Cython, runs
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

Requirements
------------

- CMake (>= 3.18)
- GCC 12 (``gcc-12`` / ``g++-12``)
- Python 3 with development headers (used to embed Python at runtime)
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

3. Build::

       cmake --build build

   This produces the ``build/pysim`` executable and the compiled kernel modules
   in ``build/kernels/`` (for example ``add.cpython-314-darwin.so`` and
   ``sub.cpython-314-darwin.so``).

After editing ``src/main.cpp`` or a ``.pyx`` kernel, rerun step 3. To start
over from scratch, delete ``build/`` and repeat steps 2 and 3.

Running
-------

::

    ./build/pysim [kernel] [count]

- ``kernel``: name of the kernel to run, ``add`` or ``sub`` (default ``add``).
  Any other compiled kernel module on the search path also works.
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

If the kernel can't be found, or its ``kernel`` function has the wrong
signature, ``pysim`` prints the error and the usage, and exits with status 1.

Writing a kernel
----------------

A kernel is any Cython module that exports a function named ``kernel`` with
this signature using ``cdef api``. The module's name is what you pass on the
command line::

    cdef api long long kernel(long long a, long long b) noexcept:
        return a + b

``pysim`` imports the module through embedded Python and fetches the raw C
function pointer from the module's ``__pyx_capi__`` table, so each call runs as
plain C with no Python overhead. A kernel with the wrong signature is rejected
at load time.

To add a kernel to the build, put ``kernels/<name>.pyx`` in place and add
``add_cython_kernel(<name>)`` to ``CMakeLists.txt``. Modules are found in
``build/kernels``, the current directory, and ``PYTHONPATH``, so a kernel built
elsewhere can be used without rebuilding ``pysim``.
