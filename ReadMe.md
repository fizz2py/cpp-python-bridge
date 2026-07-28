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
│   └── math_engine.hpp         # Public C++ function declarations
├── src/
│   ├── math_engine.cpp         # Pure C++ implementation (no Python dependency)
│   └── bindings.cpp            # Pybind11 wrapper — the only Python-aware file
├── tests/
│   └── test_math_engine.py     # Python unit tests for the compiled module
├── app.py                      # Python bridge script / demo entry point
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
