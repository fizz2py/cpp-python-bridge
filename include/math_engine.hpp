// =============================================================================
// math_engine.hpp
//
// Declarations for the computationally intensive C++ math engine that gets
// exposed to Python via Pybind11 (see src/bindings.cpp).
//
// Kept separate from the implementation (math_engine.cpp) per the C++ Core
// Guidelines rule on separating interface (header) from implementation
// (source file) that Day 16 requires.
// =============================================================================

#ifndef MATH_ENGINE_HPP
#define MATH_ENGINE_HPP

#include <vector>
#include <cstdint>

namespace math_engine
{
    // -------------------------------------------------------------------
    // generate_primes
    //
    // Returns every prime number <= `limit` using a Sieve of Eratosthenes.
    // This is the "large prime number generator" heavy computation: for
    // large limits (e.g. 10,000,000+) this is genuinely CPU-bound and is
    // the kind of task worth offloading from a Python server into a
    // compiled C++ engine.
    //
    // Complexity: O(N log log N) time, O(N) space.
    //
    // Throws std::invalid_argument if limit < 2 (nothing to sieve).
    // Pybind11 auto-translates std::invalid_argument into a Python
    // ValueError -- see bindings.cpp.
    // -------------------------------------------------------------------
    std::vector<long long> generate_primes(long long limit);

    // -------------------------------------------------------------------
    // count_primes
    //
    // Convenience wrapper: returns just the COUNT of primes <= limit,
    // without paying the cost of materializing (and copying across the
    // Python/C++ bridge) the full vector. Useful for demonstrating that
    // not every C++ result needs to cross the bridge as a bulky container.
    // -------------------------------------------------------------------
    long long count_primes(long long limit);

    // -------------------------------------------------------------------
    // matrix_multiply
    //
    // Naive O(rows_a * cols_a * cols_b) dense matrix multiplication.
    // Demonstrates the "Data Contract" for a more complex type than a
    // primitive: a Python list-of-lists must arrive as a
    // std::vector<std::vector<double>> with consistent inner dimensions,
    // or the function throws std::invalid_argument (-> Python ValueError)
    // instead of reading out of bounds / segfaulting.
    // -------------------------------------------------------------------
    std::vector<std::vector<double>> matrix_multiply(
        const std::vector<std::vector<double>>& matrixA,
        const std::vector<std::vector<double>>& matrixB);

} // namespace math_engine

#endif // MATH_ENGINE_HPP
