
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>   // enables automatic std::vector <-> Python list conversion
// =============================================================================
// bindings.cpp
//
// Pybind11 wrapper: exposes the C++ math_engine functions to Python as the
// compiled module `cpp_math_engine`.
//
// This is the "bridge" -- the only file that knows anything about Python.
// math_engine.hpp/.cpp are pure, Python-agnostic C++ and could be compiled
// and used from any C++ program with zero changes.
// =============================================================================

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>   // enables automatic std::vector/std::unordered_map <-> Python list/dict conversion

#include "math_engine.hpp"
#include "data_processor.hpp"

namespace py = pybind11;

PYBIND11_MODULE(cpp_math_engine, module)
{
    module.doc() =
        "Computationally intensive math engine implemented in C++ and exposed "
        "to Python via Pybind11. Includes a Sieve-of-Eratosthenes prime "
        "generator and a dense matrix multiplier.";

    // -------------------------------------------------------------------
    // generate_primes(limit: int) -> list[int]
    //
    // Type conversion performed by Pybind11 here:
    //   Python int          -> C++ long long   (argument)
    //   C++ std::vector<long long> -> Python list[int]   (return value,
    //       enabled by including <pybind11/stl.h> above)
    //
    // If `limit` cannot be converted to a C++ integer at all (e.g. the
    // caller passes a string or a list), Pybind11 itself raises a Python
    // TypeError before our C++ code ever runs -- the type mismatch never
    // reaches the C++ layer, so it can never segfault.
    //
    // If `limit` IS a valid integer but semantically invalid (< 2), our
    // C++ code throws std::invalid_argument, which Pybind11 automatically
    // translates into a Python ValueError.
    // -------------------------------------------------------------------
    module.def(
        "generate_primes",
        &math_engine::generate_primes,
        py::arg("limit"),
        "Return a list of every prime number <= limit, computed via a "
        "Sieve of Eratosthenes. Raises ValueError if limit < 2.");

    // -------------------------------------------------------------------
    // count_primes(limit: int) -> int
    // -------------------------------------------------------------------
    module.def(
        "count_primes",
        &math_engine::count_primes,
        py::arg("limit"),
        "Return the COUNT of prime numbers <= limit, without returning the "
        "full list. Raises ValueError if limit < 2.");

    // -------------------------------------------------------------------
    // matrix_multiply(matrix_a: list[list[float]], matrix_b: list[list[float]])
    //     -> list[list[float]]
    //
    // Type conversion:
    //   Python list[list[float | int]] -> C++ std::vector<std::vector<double>>
    //   (Pybind11 recursively converts nested containers; Python ints are
    //   safely widened to C++ double)
    //
    // Data Contract enforcement: math_engine::matrix_multiply itself checks
    // for ragged rows and incompatible dimensions and throws
    // std::invalid_argument, which surfaces in Python as a ValueError with
    // a descriptive message -- never a crash.
    // -------------------------------------------------------------------
    module.def(
        "matrix_multiply",
        &math_engine::matrix_multiply,
        py::arg("matrix_a"),
        py::arg("matrix_b"),
        "Multiply two dense matrices (list of lists of numbers) and return "
        "the resulting matrix. Raises ValueError on ragged rows or "
        "incompatible dimensions.");

    // -------------------------------------------------------------------
    // FastProcessor -- Object-Oriented binding via py::class_.
    //
    // Unlike module.def() above (which binds standalone functions),
    // py::class_<T> exposes an entire C++ class as a Python class: Python
    // code can do `processor = cpp_math_engine.FastProcessor()` and get
    // back a real handle to a live C++ object, with its private state
    // living on the C++ side for the lifetime of the Python object.
    //
    // Type conversion for process_payload():
    //   Python list[str]              -> C++ std::vector<std::string>  (argument)
    //   C++ std::unordered_map<std::string, int> -> Python dict[str, int] (return)
    //   Both require <pybind11/stl.h>, included above.
    //
    // Type-mismatch protection: if a Python caller passes a list containing
    // non-string elements (e.g. a list of ints), Pybind11's std::vector<std::string>
    // caster fails to convert the offending element and raises a Python
    // TypeError -- the C++ method body never runs, so it can never
    // dereference garbage or segfault.
    // -------------------------------------------------------------------
    py::class_<data_processor::FastProcessor>(
        module, "FastProcessor",
        "A stateful record processor. Counts frequency of items across "
        "batches passed to process_payload(), and tracks cumulative "
        "totals across the object's lifetime.")
        .def(py::init<>(), "Construct a new FastProcessor with all counters at zero.")
        .def(
            "process_payload",
            &data_processor::FastProcessor::process_payload,
            py::arg("data"),
            "Given a list of strings, return a dict mapping each distinct "
            "string to how many times it appeared. Raises TypeError if any "
            "element of the input list is not a string.")
        .def(
            "get_total_batches_processed",
            &data_processor::FastProcessor::get_total_batches_processed,
            "Return how many times process_payload() has been called on this object.")
        .def(
            "get_total_items_processed",
            &data_processor::FastProcessor::get_total_items_processed,
            "Return the cumulative number of items across all process_payload() calls.");
}

