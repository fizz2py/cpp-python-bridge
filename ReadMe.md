# C++ Python Bridge — Pybind11 Math Engine

## Project Objective

Move from single-file C++ scripts to an enterprise-style, multi-directory
C++ project built with CMake, and expose a computationally intensive C++
math engine to Python using [Pybind11](https://pybind11.readthedocs.io/) —
combining C++'s raw performance with Python's flexibility for the calling
application.

## Project Directory Structure

```
cpp_python_bridge/
├── CMakeLists.txt              # Root build configuration (FetchContent + Pybind11)
├── include/
│   ├── math_engine.hpp         # Day 16: free-function math engine declarations
│   └── data_processor.hpp      # Day 17: FastProcessor class declaration
├── src/
│   ├── math_engine.cpp         # Day 16: pure C++ implementation (no Python dependency)
│   ├── data_processor.cpp      # Day 17: FastProcessor class implementation
│   └── bindings.cpp            # Pybind11 wrapper — binds BOTH the Day 16 free
│                                #   functions (module.def) and the Day 17
│                                #   FastProcessor class (py::class_)
├── tests/
│   └── test_math_engine.py     # Day 16: Python unit tests for the free functions
├── app.py                      # Day 16: Python bridge script / demo entry point
├── server_test.py              # Day 17: instantiates FastProcessor natively in Python
├── .gitignore
└── README.md
```

`math_engine.hpp`/`.cpp` know nothing about Python — they're ordinary C++
that could be linked into any C++ program. `bindings.cpp` is the only file
that includes `<pybind11/pybind11.h>`; it's the bridge, isolated from the
math logic itself.

## Required Dependencies

- CMake >= 3.15
- A C++17-capable compiler (GCC, Clang, or MSVC)
- Python 3.8+ with development headers (`python3-dev` / `python3-devel`)
- NumPy (`pip install numpy`) — required at runtime by `server_test.py` (Day 18); not needed to compile the module
- Internet access at first configure time (for CMake FetchContent to pull Pybind11)

## Pybind11 Integration Method

This project uses **CMake `FetchContent`** rather than a pre-installed
system package or a manually managed git submodule:

```cmake
include(FetchContent)
FetchContent_Declare(
    pybind11
    GIT_REPOSITORY https://github.com/pybind/pybind11.git
    GIT_TAG        v3.0.0
)
FetchContent_MakeAvailable(pybind11)
```

This means a fresh clone of this repository builds correctly on any
machine with CMake, a C++17 compiler, and Python — no separate `pip
install pybind11` or `git submodule update` step required. `pybind11_add_module()`
(provided once Pybind11 is fetched) then handles producing the correct
platform-specific extension: a `.so` on Linux/macOS, a `.pyd` on Windows.

## Build Instructions

```
mkdir build
cd build
cmake ..
cmake --build .
```

(`make` also works instead of `cmake --build .` on systems where it's available.)

The compiled module (`cpp_math_engine.cpython-*.so` on Linux, or
`cpp_math_engine.pyd` on Windows) is configured to land in the project
root, next to `app.py`, so it can be imported immediately without manually
copying it out of `build/`.

## Running the Python Bridge

From the project root, after building:

```
python3 app.py
```

Run the test suite:

```
python3 tests/test_math_engine.py -v
```

Run the Day 17 OOP binding demo:

```
python3 server_test.py
```

## Sample Input / Output

```
$ python3 app.py
=== C++ Math Engine, called from Python via Pybind11 ===

--- Prime generation up to 2,000,000 (via C++ Sieve of Eratosthenes) ---
Found 148,933 primes in 0.0188 seconds (C++ engine).
First 10 primes: [2, 3, 5, 7, 11, 13, 17, 19, 23, 29]
Last 5 primes <= 2,000,000: [1999891, 1999957, 1999969, 1999979, 1999993]
count_primes() confirms: 148,933 primes

--- Matrix multiplication (via C++) ---
A (2x3) x B (3x2) =
  [58.0, 64.0]
  [139.0, 154.0]

--- Demonstrating safe error handling across the Python/C++ bridge ---
[handled] generate_primes(1) correctly raised ValueError: generate_primes: limit must be >= 2 (got 1)
[handled] generate_primes('not a number') correctly raised TypeError: generate_primes(): incompatible function arguments...
[handled] mismatched matrix_multiply dimensions correctly raised ValueError: matrix_multiply: dimension mismatch -- A is 1x2, B is 1x2 (A's columns must equal B's rows)

All demonstrations completed successfully -- the C++ engine ran correctly from Python.
```

## The C++ / Python Bridge, Explained

1. `math_engine.cpp` implements two CPU-bound operations in plain C++:
   a Sieve-of-Eratosthenes prime generator (`generate_primes` /
   `count_primes`) and a dense matrix multiplier (`matrix_multiply`).
2. `bindings.cpp` uses the `PYBIND11_MODULE` macro to declare a Python
   module named `cpp_math_engine`, and calls `module.def(...)` once per
   function to bind it under a clear Python-facing name with a docstring.
3. CMake's `pybind11_add_module()` compiles `bindings.cpp` and
   `math_engine.cpp` together into a single shared library that the
   Python interpreter can `import` directly like any other module.
4. `app.py` (and `tests/test_math_engine.py`) just do
   `import cpp_math_engine` and call its functions like ordinary Python
   functions — none of the calling code needs to know it's talking to
   compiled machine code underneath.

## Type Conversion (The "Data Contract")

| Python type | C++ type | Direction | Mechanism |
|---|---|---|---|
| `int` | `long long` | argument | Pybind11 built-in numeric conversion |
| `list[int]` | `std::vector<long long>` | return value | `<pybind11/stl.h>` container caster |
| `list[list[float \| int]]` | `std::vector<std::vector<double>>` | argument | `<pybind11/stl.h>` recursive container caster (nested lists ↔ nested vectors) |
| `list[list[float]]` | `std::vector<std::vector<double>>` | return value | same, in reverse |

Both sides of the bridge have to agree not just on the *type* but on the
*shape* and *valid range* of the data — that agreement is the "Data
Contract." For `matrix_multiply` specifically, the contract includes: both
matrices must be rectangular (every row the same width), and A's column
count must equal B's row count. The C++ implementation checks all of this
explicitly and throws `std::invalid_argument` if it's violated.

### Why Type Mismatches Are Dangerous, and How This Project Prevents Them

C++ is statically and strictly typed; Python is dynamically typed. If a
Python caller passes a string where a `std::vector<int>` is expected, and
nothing checks for that, the C++ code can end up reading memory it has no
business reading — undefined behavior, up to and including a segmentation
fault that takes down the entire Python process.

This project defends against that at two layers:

1. **Pybind11's own type-checking layer.** Every `module.def(...)` binding
   generates argument-conversion code that validates each Python argument
   against the expected C++ signature *before* the C++ function body ever
   runs. Passing `"not a number"` where an `int` is expected raises a
   Python `TypeError` immediately — the mismatched value never reaches the
   compiled C++ code, so it cannot crash it. See `demo_invalid_input_handling()`
   in `app.py`.
2. **Explicit C++-side validation for semantically invalid (but
   type-correct) input**, e.g. a negative prime-search limit, or two
   correctly-typed matrices with incompatible dimensions. These raise
   `std::invalid_argument`, which Pybind11 automatically translates into a
   Python `ValueError` with a descriptive message — again, never a crash.

Together, these two layers mean the compiled module can be handed
arbitrary, untrusted Python input and will always fail safely with a
catchable Python exception instead of a segfault.

## Day 17: Object-Oriented Bindings with `py::class_`

Day 16 exposed **standalone functions** to Python (`module.def(...)`). Day 17
adds a full **C++ class**, `FastProcessor` (`include/data_processor.hpp` /
`src/data_processor.cpp`), exposed as a genuine Python class via `py::class_`.

### How the C++ Class Is Exposed to Python

```cpp
py::class_<data_processor::FastProcessor>(module, "FastProcessor", "...")
    .def(py::init<>(), "...")
    .def("process_payload", &data_processor::FastProcessor::process_payload, ...)
    .def("get_total_batches_processed", &data_processor::FastProcessor::get_total_batches_processed, ...)
    .def("get_total_items_processed", &data_processor::FastProcessor::get_total_items_processed, ...);
```

`py::class_<T>` registers a new Python type backed by the C++ class `T`.
`.def(py::init<>())` binds the constructor, so
`cpp_math_engine.FastProcessor()` in Python actually heap-allocates a real
`FastProcessor` object on the C++ side and hands Python a handle to it —
Pybind11 manages that object's lifetime (destroying the C++ instance when
the Python object is garbage collected). Each subsequent `.def(...)` binds
one public method by pointer-to-member (`&FastProcessor::process_payload`),
so calling `processor.process_payload(data)` in Python directly invokes the
real C++ method on that specific object instance.

`FastProcessor`'s two `int` counters (`totalBatchesProcessed_`,
`totalItemsProcessed_`) are **private** — Python never gets a pointer to
them directly. They're only reachable through the read-only accessor
methods, matching the C++ Core Guidelines interface rule about not leaking
mutable internals across a binding boundary. `server_test.py`'s
"independent instances" demo confirms two `FastProcessor()` objects keep
fully separate state, exactly as two instances of any Python class would.

### How STL Container Conversion Works Here

`process_payload(const std::vector<std::string>& data)` returns
`std::unordered_map<std::string, int>`. Both directions require
`#include <pybind11/stl.h>` in `bindings.cpp`:

- **Argument**: Python passes a `list[str]`. Pybind11's `stl.h` caster
  iterates the Python list and converts each element into a C++
  `std::string`, building a brand-new `std::vector<std::string>` — this is
  a full **deep copy**, not a view into the Python list's memory.
- **Return value**: the C++ method builds a `std::unordered_map<std::string, int>`
  on the heap; `stl.h` converts it into a brand-new Python `dict`, copying
  every key/value pair across the boundary in the other direction.

### The Deep-Copy Tax (why this matters for enterprise systems)

Every call to `process_payload()` pays an **O(N)** cost just moving data
across the language boundary, on top of the O(N) work the function itself
does: N string conversions building the input vector, plus however many
entries end up in the output dict. For a payload of a few thousand items
this is invisible. For a payload of tens of millions of items called at
high frequency, this copy — not the actual counting logic — becomes the
bottleneck, because every single element is being re-allocated and
re-copied by hand across two completely separate memory representations
(a Python `PyObject*`-backed list vs. a contiguous `std::string` buffer).

This is precisely why high-performance enterprise systems that need to
move large numeric buffers between Python and C++ frequently (as opposed
to occasional string batches like this project) move away from
`std::vector`/`stl.h` conversion and toward **memory-mapped, zero-copy
buffers** — most commonly NumPy arrays via Pybind11's `py::array_t<T>` (or
the raw buffer protocol). A NumPy array's underlying data is a single
contiguous C buffer; `py::array_t<T>` lets C++ read/write that buffer
*in place*, through a raw pointer, with no per-element conversion and no
duplicate allocation at all. The trade-off: zero-copy buffers require the
data to already be a flat, homogeneous, fixed-type array (ints, floats),
which is exactly why `std::vector<std::string>` — a container of
variable-length, heap-allocated objects — can't be passed zero-copy the
way a NumPy array of `double`s can.

### Observations From Testing

- `server_test.py` confirms `FastProcessor()` instantiates and behaves
  like a native Python object — no special syntax needed beyond `import
  cpp_math_engine` and calling it like any class.
- Calling `process_payload()` twice on the *same* processor object
  correctly accumulates `get_total_batches_processed()` /
  `get_total_items_processed()` across calls (2 batches, 13 items total in
  the demo run), confirming private C++ state genuinely persists on the
  object between Python calls rather than resetting.
- Two separate `FastProcessor()` instances were confirmed to have fully
  independent counters (4 items vs. 1 item respectively) — no shared or
  static state leaking between instances.
- Passing `[1, 2, 3]` (a list of ints) into `process_text_payload()`, which
  expects `list[str]`, raises a Python `TypeError` from Pybind11's own
  argument-conversion layer — the C++ method body is never entered, so
  there is no path to a segfault. Passing a non-list value (`"not a
  list"`) is rejected the same way.

> **Note:** as of Day 18 below, the original Day 17 string-processing
> method was renamed from `process_payload` to `process_text_payload` to
> make room for the new zero-copy numeric `process_payload`. Its behavior
> and error handling are otherwise unchanged from what's described above.

## Day 18: Zero-Copy NumPy Buffers & Exception Translation

Day 17's `process_payload` took a Python `list[str]` and paid an O(N) deep
copy converting it into `std::vector<std::string>` on every call. Day 18
replaces that hot path with a **zero-copy** version operating on a NumPy
`float64` array, and adds a custom C++ → Python exception translator so
invalid input still fails safely instead of crashing.

### What Zero-Copy Architecture Is

"Zero-copy" means C++ never allocates a second buffer to hold a duplicate
of the data — it reads (and here, also writes) directly through a pointer
into memory NumPy already allocated. Compare the two paths now on
`FastProcessor`:

| | `process_text_payload` (Day 17) | `process_payload` (Day 18) |
|---|---|---|
| Input | `list[str]` | `numpy.ndarray[float64]` |
| C++ argument type | `const std::vector<std::string>&` | `py::array_t<double>` |
| What crosses the bridge | Every string is individually re-allocated and copied into a new `std::vector` | A pointer + shape/stride metadata only |
| Cost of the handoff itself | O(N) | O(1) |
| Cost of the actual work | O(N) either way | O(N) either way |

The handoff (getting C++ access to the data at all) drops from O(N) to
O(1); the *processing itself* (computing statistics, normalizing) is
still O(N) either way — there's no way to touch 10 million numbers in
less than 10 million operations. Zero-copy eliminates the redundant
*extra* O(N) copy that buys nothing, not the inherent O(N) work.

### How `py::array_t` Works

```cpp
std::unordered_map<std::string, double> FastProcessor::process_payload(py::array_t<double> input)
{
    py::buffer_info buf = input.request();   // O(1): just metadata, no copy
    ...
    double* rawPtr = static_cast<double*>(buf.ptr);   // raw pointer into NumPy's own buffer
    ...
    rawPtr[i] = (rawPtr[i] - mean) / stddev;           // writes land directly in NumPy's memory
}
```

`input.request()` asks NumPy, via the Python **buffer protocol**, for a
`py::buffer_info` describing the array: `ptr` (raw `void*` to the first
element), `shape`, `strides`, `itemsize`, `ndim`. Getting this description
costs nothing proportional to the array's size — it's just reading a few
fields off NumPy's existing `ndarray` object. `data_processor.cpp` then
reads `rawPtr[i]` for every element to compute `count`/`mean`/`stddev`/
`min`/`max`, and in a third pass **writes** `rawPtr[i] = ...` to z-score
normalize the array *in place*. Because `rawPtr` points at NumPy's actual
backing memory (not a copy), that write is visible to Python immediately
after the call returns — `server_test.py`'s benchmark demo confirms this
by printing `data.mean()` and `data.std()` on the original array *after*
calling `process_payload(data)`, without ever reassigning `data`.

### Memory Strides & Contiguity (the interrogation topic)

A NumPy array's **stride** is how many bytes to step forward in memory to
reach the next element along an axis. For a freshly created, packed
`float64` array, the stride is exactly `8` bytes (`sizeof(double)`) — element
`i+1` sits immediately after element `i`. That's what "C-contiguous" means
for a 1-D array: `stride == itemsize`, no gaps.

Slicing with a step breaks that. `arr[::2]` is a real **view** into `arr`'s
existing memory — no data is copied — but it selects every other element,
so its stride is `16` bytes, not `8`. The raw pointer `buf.ptr` is still
valid and still points into real memory, but walking it with a simple
`rawPtr[i]` loop (which assumes 8-byte steps) would read the *wrong*
elements for a strided view, or run past the buffer's actual allocated
extent for more exotic strides — silent data corruption at best, an
out-of-bounds read at worst.

`process_payload` guards against this explicitly, **before** touching the
pointer:

```cpp
if (buf.strides[0] != static_cast<py::ssize_t>(sizeof(double)))
{
    throw DataProcessingError("... array is not contiguous ...");
}
```

`server_test.py` demonstrates exactly this: it builds `strided_view =
base[::2]`, confirms `strided_view.flags['C_CONTIGUOUS']` is `False`, shows
`process_payload` correctly rejecting it with a `ValueError`, and then
shows the fix — `np.ascontiguousarray(strided_view)`, which *does* pay a
one-time O(N) copy to produce a freshly packed array, after which
`process_payload` succeeds. That's the honest trade-off: zero-copy access
requires contiguous memory; if you don't have it, the only safe options
are (a) reject the input, or (b) pay for one copy to fix it — never guess.

### How Exception Translation Works

Pybind11 auto-translates a handful of standard C++ exception types
(`std::invalid_argument` → `ValueError`, `std::runtime_error` →
`RuntimeError`, etc.) automatically. `DataProcessingError`
(`include/data_processor.hpp`) is a **custom** type that derives directly
from `std::exception`, not from any of those built-ins, so Pybind11 has no
idea what Python exception it should become — unless told. `bindings.cpp`
registers that mapping explicitly:

```cpp
py::register_exception_translator([](std::exception_ptr p)
{
    try { if (p) std::rethrow_exception(p); }
    catch (const data_processor::DataProcessingError& err)
    {
        PyErr_SetString(PyExc_ValueError, err.what());
    }
});
```

This function is installed once, at module-init time, and Pybind11 calls
it for every C++ exception that escapes any bound function/method. It
re-throws the active exception and catches specifically
`DataProcessingError`, converting it into a Python `ValueError` with the
original message via the raw CPython API `PyErr_SetString`. Anything that
isn't a `DataProcessingError` simply isn't caught here, so it falls
through to Pybind11's other (built-in) translators unaffected.

Combined with Pybind11's own `py::array_t<double>` argument-type checking,
this gives `process_payload` two independent safety layers:

1. **Wrong Python type entirely** (e.g. a string, a list of strings) →
   rejected by Pybind11's own argument caster → `TypeError`, C++ method
   body never runs.
2. **Right type, but semantically unsafe** (empty array, wrong
   dimensionality, non-contiguous strides) → C++ validates explicitly and
   throws `DataProcessingError` → the registered translator turns it into
   a `ValueError` with a specific, actionable message.

Neither path can reach the raw-pointer arithmetic with bad data, so
neither path can segfault.

### Benchmark Results & Observations

Run via `server_test.py`, generating a 10,000,000-element `float64` NumPy
array (~76 MB) with `numpy.random.default_rng`:

```
Array: 10,000,000 float64 elements, 76.3 MB, contiguous=True
process_payload() returned: {'max': 113.74, 'min': -12.65, 'stddev': 12.00, 'mean': 50.00, 'count': 10000000.0}
Elapsed time: 51.2793 ms for 10,000,000 elements
Post-call: data.mean()=0.000000, data.std()=1.000000
```

Observations:

- ~51 ms end-to-end for 10 million elements includes **three full linear
  passes** over the data (sum/min/max, variance, normalize) — genuine
  O(N) numerical work, not just the handoff. The buffer handoff itself
  (`input.request()`) is O(1) and immeasurably fast regardless of array
  size; it's the actual arithmetic, unavoidable in either architecture,
  that dominates the 51 ms.
- The Day 17 string path (`process_text_payload`) processed 100,000
  strings in ~6.3 ms in the same run — proportionally, per-element, the
  string path is far more expensive, because every element requires a
  heap-allocated `std::string` construction/copy, versus a single
  contiguous `memcpy`-free read of a primitive `double`.
- The in-place normalization was confirmed by reading `data.mean()` /
  `data.std()` on the *original* Python-side array after the call, with no
  reassignment — proof the C++ side genuinely wrote into NumPy's own
  memory rather than returning a new array.
- The non-contiguous-slice rejection and recovery via
  `np.ascontiguousarray()` both worked exactly as designed, and the 2-D
  array / empty-array / wrong-type cases were all rejected with the
  correct exception types (`ValueError` vs. `TypeError`).
- Valgrind (`valgrind --leak-check=full` against a Python process running
  this module) was checked specifically for any leak trace that
  originates from `cpp_math_engine`'s own code calling the allocator
  directly — none were found. (Running Valgrind against any CPython
  process reports thousands of "possibly lost" / "still reachable" blocks
  from CPython's own interpreter internals — import machinery, string
  interning, object caching — regardless of whether a C extension is
  loaded at all; those are expected noise, not leaks in this project's
  code.)

## Assumptions & Challenges

- `generate_primes`/`count_primes` operate on `long long` to comfortably
  support limits well beyond 32-bit `int` range (e.g. tens of millions)
  without overflow.
- `matrix_multiply` uses the naive O(rows_a × cols_a × cols_b) algorithm
  rather than a cache-blocked or Strassen-style implementation — it's
  intentionally simple so the Data Contract and error-handling story stays
  the focus of this deliverable, not algorithmic sophistication.
- The main challenge was making sure invalid input is rejected at the
  *earliest possible* boundary (Pybind11's automatic type checking for
  wrong Python types, explicit C++ validation for wrong-but-typed values)
  so that no combination of bad input can reach raw memory access
  unchecked.
- `LIBRARY_OUTPUT_DIRECTORY`/`RUNTIME_OUTPUT_DIRECTORY` are set to the
  project root in `CMakeLists.txt` purely for developer convenience (so
  `app.py` can `import cpp_math_engine` right after building without
  manually moving the compiled module out of `build/`); the `.gitignore`
  still excludes the compiled `.so`/`.pyd` regardless of where it lands.
- (Day 18) `<pybind11/numpy.h>` needs no extra CMake configuration or
  system NumPy C headers at compile time — `py::array_t` is implemented
  entirely on top of the generic Python buffer protocol, so `CMakeLists.txt`
  is unchanged from Day 17 despite the new NumPy integration. NumPy itself
  is only needed at *runtime*, by the Python interpreter running
  `server_test.py` (`pip install numpy`).
- (Day 18) The original `process_payload(list[str])` from Day 17 was
  renamed to `process_text_payload` to free up the `process_payload` name
  for the new zero-copy `py::array_t<double>` signature, per the literal
  Daily Drop requirement that `process_payload()` itself accept
  `py::array_t<double>`. Both methods remain available on `FastProcessor`.
