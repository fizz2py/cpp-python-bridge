"""
server_test.py

Day 17: instantiate the C++ FastProcessor class directly from Python.
Day 18: benchmark the zero-copy NumPy path (process_payload) against the
Day 17 deep-copy string path (process_text_payload), and demonstrate safe
exception translation for invalid numeric input.

Run after building:
    mkdir build && cd build && cmake .. && cmake --build .
    cd ..
    python3 server_test.py
"""

import time

import numpy as np

import cpp_math_engine


def demo_zero_copy_benchmark() -> None:
    print("--- Day 18: Zero-copy 10-million-element NumPy benchmark ---")

    n = 10_000_000
    rng = np.random.default_rng(seed=42)
    data = rng.normal(loc=50.0, scale=12.0, size=n)  # C-contiguous float64 array

    processor = cpp_math_engine.FastProcessor()

    print(f"Array: {n:,} float64 elements, {data.nbytes / (1024 * 1024):.1f} MB, "
          f"contiguous={data.flags['C_CONTIGUOUS']}")

    start = time.perf_counter()
    stats = processor.process_payload(data)
    elapsed = time.perf_counter() - start

    print(f"process_payload() returned: {stats}")
    print(f"Elapsed time: {elapsed * 1000:.4f} ms for {n:,} elements "
          f"(zero-copy: no std::vector allocation, no per-element conversion)")

    # Proof of zero-copy: the function normalized the array IN PLACE.
    # The Python-side `data` array itself has been mutated -- its mean is
    # now ~0 and stddev ~1, even though we never reassigned `data`.
    print(f"Post-call: data.mean()={data.mean():.6f}, data.std()={data.std():.6f} "
          f"(confirms in-place mutation of the caller's own array)\n")


def demo_deep_copy_comparison() -> None:
    print("--- Comparison: Day 17 deep-copy string path, for scale ---")

    # A much smaller batch, since string payloads pay a real per-element
    # allocation/copy cost that would take a long time at 10 million items.
    words = ["login", "click", "purchase", "logout"] * 25_000  # 100,000 items
    processor = cpp_math_engine.FastProcessor()

    start = time.perf_counter()
    result = processor.process_text_payload(words)
    elapsed = time.perf_counter() - start

    print(f"process_text_payload() on {len(words):,} strings took {elapsed * 1000:.4f} ms")
    print(f"Result: {result}")
    print("(This path pays an O(N) deep copy building std::vector<std::string> -- "
          "unavoidable for variable-length string data, unlike the flat numeric buffer above.)\n")


def demo_exception_translation() -> None:
    print("--- Day 18: Exception translation (custom C++ exception -> Python ValueError) ---")
    processor = cpp_math_engine.FastProcessor()

    # Case 1: wrong Python type entirely. Rejected by Pybind11's own
    # py::array_t<double> argument caster -- TypeError, C++ never runs.
    try:
        processor.process_payload("not an array")  # type: ignore[arg-type]
    except TypeError as err:
        print(f"[handled] process_payload('not an array') raised TypeError: {err}")

    # Case 2: valid array type, but empty. Passes Pybind11's type check,
    # then our C++ validation throws DataProcessingError, which the
    # registered translator turns into a Python ValueError.
    try:
        processor.process_payload(np.array([], dtype=np.float64))
    except ValueError as err:
        print(f"[handled] process_payload(empty array) raised ValueError: {err}")

    # Case 3: valid, non-empty array, but NOT contiguous (a strided slice).
    # This is the "strides and memory contiguity" interrogation case:
    # arr[::2] is a real view into arr's memory with stride 2 * itemsize,
    # not a packed buffer -- unsafe to walk with a flat pointer loop.
    base = np.arange(20, dtype=np.float64)
    strided_view = base[::2]  # stride = 16 bytes, not 8 -- non-contiguous
    print(f"strided_view.flags['C_CONTIGUOUS'] = {strided_view.flags['C_CONTIGUOUS']}")
    try:
        processor.process_payload(strided_view)
    except ValueError as err:
        print(f"[handled] process_payload(non-contiguous slice) raised ValueError: {err}")

    # Fix: np.ascontiguousarray() copies the strided view into a fresh,
    # packed buffer -- now safe to process (at the cost of that one copy).
    fixed = np.ascontiguousarray(strided_view)
    stats = processor.process_payload(fixed)
    print(f"[recovered] process_payload(np.ascontiguousarray(strided_view)) succeeded: {stats}\n")

    # Case 4: 2-D array (wrong dimensionality).
    matrix = np.ones((3, 3), dtype=np.float64)
    try:
        processor.process_payload(matrix)
    except ValueError as err:
        print(f"[handled] process_payload(2-D array) raised ValueError: {err}")

    print()


if __name__ == "__main__":
    print("=== FastProcessor: Zero-Copy NumPy Bridge (Day 18) ===\n")
    demo_zero_copy_benchmark()
    demo_deep_copy_comparison()
    demo_exception_translation()
    print("All demonstrations completed successfully.")
