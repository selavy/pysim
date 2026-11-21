#define PY_SSIZE_T_CLEAN
#include <Python.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

namespace {

using KernelFn = long long (*)(long long, long long);

constexpr const char* kKernelSymbol = "kernel";
// Cython names the capsule after the C signature, spelling long long as PY_LONG_LONG.
constexpr const char* kKernelSignatures[] = {
    "PY_LONG_LONG (PY_LONG_LONG, PY_LONG_LONG)",
    "long long (long long, long long)",
};

bool signature_matches(const char* sig) {
    if (!sig) return false;
    for (const char* s : kKernelSignatures)
        if (std::strcmp(sig, s) == 0) return true;
    return false;
}

std::vector<long long> random_list(std::mt19937_64& rng, std::size_t n) {
    std::uniform_int_distribution<long long> dist(0, 99);
    std::vector<long long> out(n);
    for (auto& v : out) v = dist(rng);
    return out;
}

void print_list(const char* name, const std::vector<long long>& v) {
    printf("%s = [", name);
    for (std::size_t i = 0; i < v.size(); ++i) printf(i ? ", %lld" : "%lld", v[i]);
    printf("]\n");
}

// Imports the Cython module and returns the C function pointer it exports via
// `cdef api`. The module object is kept alive (leaked) so the pointer stays valid.
KernelFn load_kernel(const char* module_name) {
    PyObject* module = PyImport_ImportModule(module_name);
    if (!module) return nullptr;

    PyObject* capi = PyObject_GetAttrString(module, "__pyx_capi__");
    if (!capi) {
        PyErr_Format(PyExc_ImportError, "module '%s' exports no cdef api functions", module_name);
        return nullptr;
    }

    PyObject* capsule = PyDict_GetItemString(capi, kKernelSymbol);  // borrowed
    if (!capsule) {
        Py_DECREF(capi);
        PyErr_Format(PyExc_ImportError, "module '%s' has no cdef api function '%s'",
                     module_name, kKernelSymbol);
        return nullptr;
    }

    const char* sig = PyCapsule_GetName(capsule);
    if (!signature_matches(sig)) {
        Py_DECREF(capi);
        PyErr_Format(PyExc_TypeError, "'%s.%s' has signature '%s', expected '%s'", module_name,
                     kKernelSymbol, sig ? sig : "?", kKernelSignatures[1]);
        return nullptr;
    }

    auto fn = reinterpret_cast<KernelFn>(PyCapsule_GetPointer(capsule, sig));
    Py_DECREF(capi);
    return fn;
}

void print_usage(const char* prog) {
    fprintf(stderr,
            "usage: %s [kernel] [count]\n"
            "  kernel  Cython kernel module to run on each (a, b) pair (default: add)\n"
            "          built-in kernels: add (a + b), sub (a - b)\n"
            "  count   number of elements in each random list (default: 10)\n",
            prog);
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && (std::strcmp(argv[1], "-h") == 0 || std::strcmp(argv[1], "--help") == 0)) {
        print_usage(argv[0]);
        return 0;
    }
    const char* module_name = argc > 1 ? argv[1] : "add";
    const std::size_t count = argc > 2 ? std::strtoull(argv[2], nullptr, 10) : 10;

    Py_Initialize();

    // Let the kernel module be found next to the executable's build output as
    // well as in the current directory and anywhere on PYTHONPATH.
    PyObject* sys_path = PySys_GetObject("path");  // borrowed
    for (const char* dir : {PYSIM_KERNEL_DIR, "."}) {
        PyObject* p = PyUnicode_FromString(dir);
        PyList_Insert(sys_path, 0, p);
        Py_DECREF(p);
    }

    KernelFn kernel = load_kernel(module_name);
    if (!kernel) {
        PyErr_Print();
        print_usage(argv[0]);
        Py_Finalize();
        return 1;
    }

    std::mt19937_64 rng{std::random_device{}()};
    const auto a = random_list(rng, count);
    const auto b = random_list(rng, count);
    print_list("a", a);
    print_list("b", b);

    long long result = 0;
    for (std::size_t i = 0; i < count; ++i) result += kernel(a[i], b[i]);

    printf("result = %lld\n", result);

    Py_Finalize();
    return 0;
}
