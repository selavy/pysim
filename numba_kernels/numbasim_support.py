"""Shared pieces for numbasim kernels.

A kernel module must define ``kernel``, a numba ``cfunc`` with the C signature
``long long kernel(long long a, long long b, void (*callback)(void*), void* ctx)``
that calls ``callback(ctx)`` whenever ``a`` is even. Use ``KERNEL_SIGNATURE``
and ``call_callback`` from this module to build one.
"""

from llvmlite import ir
from numba import types
from numba.extending import intrinsic

KERNEL_SIGNATURE = types.int64(types.int64, types.int64, types.voidptr, types.voidptr)


@intrinsic
def call_callback(typingctx, callback, ctx):
    """Calls the C function pointer ``callback`` as ``void (*)(void*)`` with ``ctx``.

    numba can't call a raw function pointer received as an argument, so this
    emits the indirect call directly in LLVM IR.
    """
    sig = types.void(types.voidptr, types.voidptr)

    def codegen(context, builder, signature, args):
        fnty = ir.FunctionType(ir.VoidType(), [ir.IntType(8).as_pointer()])
        fn = builder.bitcast(args[0], fnty.as_pointer())
        builder.call(fn, [args[1]])
        return context.get_dummy_value()

    return sig, codegen
