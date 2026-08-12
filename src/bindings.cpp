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
#include <pybind11/stl.h>     // enables automatic std::vector/std::unordered_map <-> Python list/dict conversion
#include <pybind11/numpy.h>   // enables py::array_t<T> zero-copy NumPy buffer access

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
    // Custom exception translator (Day 18).
    //
    // Pybind11 auto-translates a handful of standard exception types
    // (std::invalid_argument -> ValueError, std::runtime_error ->
    // RuntimeError, etc.) but has no idea what to do with our own
    // data_processor::DataProcessingError unless we tell it. This
    // translator runs for every C++ exception that escapes any bound
    // function/method in this module; it catches OUR type specifically
    // and converts it into a Python ValueError with the original message,
    // and re-raises anything else unchanged so other translators (and
    // Pybind11's built-in ones) still get a chance to handle it.
    //
    // Without this registration, a thrown DataProcessingError would be an
    // *unknown* C++ exception type escaping into the Python interpreter --
    // Pybind11's default behavior for that case is to convert it into a
    // generic Python RuntimeError, not crash, but the specific ValueError
    // semantics (and our detailed message) requires this explicit hook.
    // -------------------------------------------------------------------
    py::register_exception_translator([](std::exception_ptr p)
    {
        try
        {
            if (p)
            {
                std::rethrow_exception(p);
            }
        }
        catch (const data_processor::DataProcessingError& err)
        {
            PyErr_SetString(PyExc_ValueError, err.what());
        }
    });

    // -------------------------------------------------------------------
    // FastProcessor -- Object-Oriented binding via py::class_.
    //
    // py::class_<T> exposes an entire C++ class as a Python class: Python
    // code can do `processor = cpp_math_engine.FastProcessor()` and get
    // back a real handle to a live C++ object, with its private state
    // living on the C++ side for the lifetime of the Python object.
    // -------------------------------------------------------------------
    py::class_<data_processor::FastProcessor>(
        module, "FastProcessor",
        "A stateful record processor. process_payload() does zero-copy "
        "in-place statistics + normalization on a NumPy float64 array; "
        "process_text_payload() is the Day 17 string-frequency method, "
        "retained for comparison. Cumulative totals persist across calls "
        "on the same object.")
        .def(py::init<>(), "Construct a new FastProcessor with all counters at zero.")

        // ---------------------------------------------------------------
        // process_payload(data: numpy.ndarray[float64]) -> dict[str, float]
        //
        // Day 18: zero-copy path. Type conversion:
        //   NumPy float64 array (Python) <-> py::array_t<double> (C++)
        //   No element-by-element copy happens for this conversion --
        //   py::array_t wraps a *view* onto NumPy's existing buffer via
        //   the Python buffer protocol. The C++ method reads AND writes
        //   through that same memory (see data_processor.cpp), so the
        //   caller's original array comes back normalized after the call.
        //
        // Type-mismatch / safety protection, in two layers:
        //   1. Pybind11's own py::array_t<double> argument caster rejects
        //      anything that isn't convertible to a NumPy array of
        //      doubles (e.g. a Python list of strings) with a TypeError,
        //      before our C++ code runs at all.
        //   2. Our C++ code explicitly validates dimensionality,
        //      non-emptiness, and memory contiguity, throwing
        //      DataProcessingError (-> ValueError via the translator
        //      above) for anything that passes type-checking but is
        //      still unsafe to walk as a flat pointer (e.g. a strided
        //      slice like arr[::2]).
        // ---------------------------------------------------------------
        .def(
            "process_payload",
            &data_processor::FastProcessor::process_payload,
            py::arg("data"),
            "Compute count/mean/stddev/min/max over a 1-D NumPy float64 "
            "array and z-score normalize it IN PLACE via zero-copy raw "
            "memory access. Raises ValueError if the array is not 1-D, "
            "empty, or C-contiguous.")

        // ---------------------------------------------------------------
        // process_text_payload(data: list[str]) -> dict[str, int]
        // (Day 17 method, retained as a deep-copy comparison point.)
        // ---------------------------------------------------------------
        .def(
            "process_text_payload",
            &data_processor::FastProcessor::process_text_payload,
            py::arg("data"),
            "Given a list of strings, return a dict mapping each distinct "
            "string to how many times it appeared. Pays an O(N) deep copy "
            "converting the Python list into std::vector<std::string> -- "
            "kept for direct comparison against the zero-copy process_payload(). "
            "Raises TypeError if any element of the input list is not a string.")

        .def(
            "get_total_batches_processed",
            &data_processor::FastProcessor::get_total_batches_processed,
            "Return how many times process_payload()/process_text_payload() "
            "has been called on this object.")
        .def(
            "get_total_items_processed",
            &data_processor::FastProcessor::get_total_items_processed,
            "Return the cumulative number of string items across all "
            "process_text_payload() calls.")
        .def(
            "get_total_numeric_elements_processed",
            &data_processor::FastProcessor::get_total_numeric_elements_processed,
            "Return the cumulative number of numeric elements across all "
            "process_payload() calls.");
}
