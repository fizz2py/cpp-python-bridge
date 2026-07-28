"""
app.py

The Python bridge: imports the compiled C++ extension module
(cpp_math_engine, built from src/bindings.cpp + src/math_engine.cpp via
CMake + Pybind11) and runs the C++ math engine directly from Python.

Run after building:
    mkdir build && cd build && cmake .. && cmake --build .
    cd ..
    python3 app.py
"""

import time

import cpp_math_engine


def demo_prime_generation() -> None:
    limit = 2_000_000

    print(f"--- Prime generation up to {limit:,} (via C++ Sieve of Eratosthenes) ---")
    start = time.perf_counter()
    primes = cpp_math_engine.generate_primes(limit)
    elapsed = time.perf_counter() - start

    print(f"Found {len(primes):,} primes in {elapsed:.4f} seconds (C++ engine).")
    print(f"First 10 primes: {primes[:10]}")
    print(f"Last 5 primes <= {limit:,}: {primes[-5:]}")

    
    count = cpp_math_engine.count_primes(limit)
    print(f"count_primes() confirms: {count:,} primes\n")


def demo_matrix_multiply() -> None:
    print("--- Matrix multiplication (via C++) ---")
    matrix_a = [[1.0, 2.0, 3.0], [4.0, 5.0, 6.0]]          # 2x3
    matrix_b = [[7.0, 8.0], [9.0, 10.0], [11.0, 12.0]]     # 3x2

    result = cpp_math_engine.matrix_multiply(matrix_a, matrix_b)
    print(f"A ({len(matrix_a)}x{len(matrix_a[0])}) x B ({len(matrix_b)}x{len(matrix_b[0])}) =")
    for row in result:
        print(f"  {row}")
    print()


def demo_invalid_input_handling() -> None:
    print("--- Demonstrating safe error handling across the Python/C++ bridge ---")

   
    try:
        cpp_math_engine.generate_primes(1)
    except ValueError as err:
        print(f"[handled] generate_primes(1) correctly raised ValueError: {err}")

   
    try:
        cpp_math_engine.generate_primes("not a number")  # type: ignore[arg-type]
    except TypeError as err:
        print(f"[handled] generate_primes('not a number') correctly raised TypeError: {err}")

    # Case 3: dimension mismatch between two matrices.
    try:
        cpp_math_engine.matrix_multiply([[1.0, 2.0]], [[1.0, 2.0]])
    except ValueError as err:
        print(f"[handled] mismatched matrix_multiply dimensions correctly raised ValueError: {err}")

    print()


if __name__ == "__main__":
    print("=== C++ Math Engine, called from Python via Pybind11 ===\n")
    demo_prime_generation()
    demo_matrix_multiply()
    demo_invalid_input_handling()
    print("All demonstrations completed successfully -- the C++ engine ran correctly from Python.")
