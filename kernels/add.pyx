# cython: language_level=3
#
# A pysim kernel: kernels/<name>.pyx must define
#     cdef public long long kernel_<name>(long long a, long long b) noexcept nogil
# It is compiled into the pysim executable, so with link-time optimization the
# compiler can inline it into the summing loop.

cdef public long long kernel_add(long long a, long long b) noexcept nogil:
    return a + b
