

#include "math_engine.hpp"

#include <stdexcept>
#include <cmath>

namespace math_engine
{
    std::vector<long long> generate_primes(long long limit)
    {
        if (limit < 2)
        {
            throw std::invalid_argument(
                "generate_primes: limit must be >= 2 (got " + std::to_string(limit) + ")");
        }

        // Sieve of Eratosthenes.
        // isComposite[i] == true means i has a known factor and is NOT prime.
        std::vector<bool> isComposite(static_cast<size_t>(limit) + 1, false);
        isComposite[0] = true;
        if (limit >= 1)
        {
            isComposite[1] = true;
        }

        for (long long candidate = 2; candidate * candidate <= limit; ++candidate)
        {
            if (!isComposite[static_cast<size_t>(candidate)])
            {
                // Mark every multiple of `candidate` (starting at candidate^2,
                // since smaller multiples were already marked by smaller factors)
                // as composite.
                for (long long multiple = candidate * candidate; multiple <= limit; multiple += candidate)
                {
                    isComposite[static_cast<size_t>(multiple)] = true;
                }
            }
        }

        std::vector<long long> primes;
        // Rough upper-bound reserve using the prime counting approximation
        // N / ln(N), so the output vector doesn't repeatedly reallocate
        // while we fill it (same "Reallocation Penalty" lesson from Week 3).
        if (limit > 2)
        {
            primes.reserve(static_cast<size_t>(limit / std::log(static_cast<double>(limit))));
        }

        for (long long candidate = 2; candidate <= limit; ++candidate)
        {
            if (!isComposite[static_cast<size_t>(candidate)])
            {
                primes.push_back(candidate);
            }
        }

        return primes;
    }

    long long count_primes(long long limit)
    {
        
        return static_cast<long long>(generate_primes(limit).size());
    }

    std::vector<std::vector<double>> matrix_multiply(
        const std::vector<std::vector<double>>& matrixA,
        const std::vector<std::vector<double>>& matrixB)
    {
        if (matrixA.empty() || matrixB.empty())
        {
            throw std::invalid_argument("matrix_multiply: input matrices must not be empty");
        }

        const size_t rowsA = matrixA.size();
        const size_t colsA = matrixA.front().size();
        const size_t rowsB = matrixB.size();
        const size_t colsB = matrixB.front().size();

        
        for (const auto& row : matrixA)
        {
            if (row.size() != colsA)
            {
                throw std::invalid_argument("matrix_multiply: matrix A has ragged (inconsistent) row widths");
            }
        }
        for (const auto& row : matrixB)
        {
            if (row.size() != colsB)
            {
                throw std::invalid_argument("matrix_multiply: matrix B has ragged (inconsistent) row widths");
            }
        }

        // Standard matrix-multiplication dimension rule: A's column count
        // must match B's row count.
        if (colsA != rowsB)
        {
            throw std::invalid_argument(
                "matrix_multiply: dimension mismatch -- A is " + std::to_string(rowsA) + "x" +
                std::to_string(colsA) + ", B is " + std::to_string(rowsB) + "x" + std::to_string(colsB) +
                " (A's columns must equal B's rows)");
        }

        std::vector<std::vector<double>> result(rowsA, std::vector<double>(colsB, 0.0));

        for (size_t i = 0; i < rowsA; ++i)
        {
            for (size_t k = 0; k < colsA; ++k)
            {
                const double valueA = matrixA[i][k];
                for (size_t j = 0; j < colsB; ++j)
                {
                    result[i][j] += valueA * matrixB[k][j];
                }
            }
        }

        return result;
    }

} // namespace math_engine
