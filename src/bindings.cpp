
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>   // enables automatic std::vector <-> Python list conversion

#include "math_engine.hpp"

namespace py = pybind11;

PYBIND11_MODULE(cpp_math_engine, module)
{
    module.doc() =
        "Computationally intensive math engine implemented in C++ and exposed "
        "to Python via Pybind11. Includes a Sieve-of-Eratosthenes prime "
        "generator and a dense matrix multiplier.";

 module.def(
        "generate_primes",
        &math_engine::generate_primes,
        py::arg("limit"),
        "Return a list of every prime number <= limit, computed via a "
        "Sieve of Eratosthenes. Raises ValueError if limit < 2.");

   
    module.def(
        "count_primes",
        &math_engine::count_primes,
        py::arg("limit"),
        "Return the COUNT of prime numbers <= limit, without returning the "
        "full list. Raises ValueError if limit < 2.");

module.def(
        "matrix_multiply",
        &math_engine::matrix_multiply,
        py::arg("matrix_a"),
        py::arg("matrix_b"),
        "Multiply two dense matrices (list of lists of numbers) and return "
        "the resulting matrix. Raises ValueError on ragged rows or "
        "incompatible dimensions.");
}
