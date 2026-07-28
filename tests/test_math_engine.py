"""
tests/test_math_engine.py

Python test file for the compiled cpp_math_engine module.

Run after building (from the project root, so the compiled .so/.pyd next
to app.py is importable):

    python3 -m unittest tests.test_math_engine -v

or simply:

    python3 tests/test_math_engine.py
"""

import os
import sys
import unittest

# Make sure the project root (where the compiled .so/.pyd lives) is on the
# import path, regardless of which directory this test is invoked from.
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

import cpp_math_engine  # noqa: E402  (import must follow sys.path fix-up)


class TestGeneratePrimes(unittest.TestCase):
    def test_known_small_case(self):
        self.assertEqual(cpp_math_engine.generate_primes(10), [2, 3, 5, 7])

    def test_limit_exactly_two(self):
        self.assertEqual(cpp_math_engine.generate_primes(2), [2])

    def test_larger_case_count(self):
        # There are exactly 168 primes <= 1000 (a well-known reference value).
        primes = cpp_math_engine.generate_primes(1000)
        self.assertEqual(len(primes), 168)
        self.assertEqual(primes[0], 2)
        self.assertEqual(primes[-1], 997)

    def test_invalid_limit_raises_value_error(self):
        with self.assertRaises(ValueError):
            cpp_math_engine.generate_primes(1)

        with self.assertRaises(ValueError):
            cpp_math_engine.generate_primes(0)

        with self.assertRaises(ValueError):
            cpp_math_engine.generate_primes(-5)

    def test_wrong_type_raises_type_error(self):
        with self.assertRaises(TypeError):
            cpp_math_engine.generate_primes("100")  # type: ignore[arg-type]

        with self.assertRaises(TypeError):
            cpp_math_engine.generate_primes([1, 2, 3])  # type: ignore[arg-type]


class TestCountPrimes(unittest.TestCase):
    def test_count_matches_generate_length(self):
        limit = 5000
        self.assertEqual(
            cpp_math_engine.count_primes(limit),
            len(cpp_math_engine.generate_primes(limit)),
        )


class TestMatrixMultiply(unittest.TestCase):
    def test_identity_multiplication(self):
        identity = [[1.0, 0.0], [0.0, 1.0]]
        matrix = [[3.0, 4.0], [5.0, 6.0]]
        self.assertEqual(cpp_math_engine.matrix_multiply(matrix, identity), matrix)

    def test_known_result(self):
        matrix_a = [[1.0, 2.0], [3.0, 4.0]]
        matrix_b = [[5.0, 6.0], [7.0, 8.0]]
        # [[1*5+2*7, 1*6+2*8], [3*5+4*7, 3*6+4*8]] = [[19, 22], [43, 50]]
        expected = [[19.0, 22.0], [43.0, 50.0]]
        self.assertEqual(cpp_math_engine.matrix_multiply(matrix_a, matrix_b), expected)

    def test_dimension_mismatch_raises_value_error(self):
        matrix_a = [[1.0, 2.0, 3.0]]   # 1x3
        matrix_b = [[1.0, 2.0, 3.0]]   # 1x3 -- incompatible with A (needs 3xN)
        with self.assertRaises(ValueError):
            cpp_math_engine.matrix_multiply(matrix_a, matrix_b)

    def test_ragged_matrix_raises_value_error(self):
        ragged = [[1.0, 2.0], [3.0]]  # inconsistent row widths
        valid = [[1.0], [2.0]]
        with self.assertRaises(ValueError):
            cpp_math_engine.matrix_multiply(ragged, valid)


if __name__ == "__main__":
    unittest.main()
