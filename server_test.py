"""
server_test.py

Day 17: instantiate the C++ FastProcessor class directly from Python
(exposed via py::class_ in src/bindings.cpp) and exercise its
process_payload() method, including invalid-input handling.

Run after building:
    mkdir build && cd build && cmake .. && cmake --build .
    cd ..
    python3 server_test.py
"""

import cpp_math_engine


def demo_basic_usage() -> None:
    print("--- Instantiating FastProcessor natively from Python ---")
    processor = cpp_math_engine.FastProcessor()
    print(f"Created: {processor}\n")

    payload = [
        "login", "click", "click", "purchase", "click",
        "logout", "login", "click", "purchase", "purchase",
    ]

    print(f"Sending payload ({len(payload)} items): {payload}")
    result = processor.process_payload(payload)
    print(f"Returned Python dict: {result}\n")

    # Send a second batch through the SAME object to prove private state
    # (totalBatchesProcessed_ / totalItemsProcessed_) persists on the C++
    # side across calls -- this is what makes it an object, not just a
    # wrapped function.
    second_payload = ["click", "click", "error"]
    print(f"Sending second payload: {second_payload}")
    processor.process_payload(second_payload)

    print(f"\nCumulative batches processed by this object: "
          f"{processor.get_total_batches_processed()}")
    print(f"Cumulative items processed by this object: "
          f"{processor.get_total_items_processed()}\n")


def demo_multiple_independent_instances() -> None:
    print("--- Two independent FastProcessor instances don't share state ---")
    processor_a = cpp_math_engine.FastProcessor()
    processor_b = cpp_math_engine.FastProcessor()

    processor_a.process_payload(["x", "y", "x"])
    processor_a.process_payload(["x"])

    processor_b.process_payload(["z"])

    print(f"processor_a total items: {processor_a.get_total_items_processed()}  "
          f"(expected 4)")
    print(f"processor_b total items: {processor_b.get_total_items_processed()}  "
          f"(expected 1)\n")


def demo_invalid_input_handling() -> None:
    print("--- Demonstrating safe handling of a mismatched Python type ---")
    processor = cpp_math_engine.FastProcessor()

    # process_payload expects list[str] (-> std::vector<std::string>).
    # Passing a list of ints instead means Pybind11's std::vector<std::string>
    # caster cannot convert element 0 (an int) into a C++ std::string.
    # Pybind11 catches this at the language boundary and raises a Python
    # TypeError -- the C++ method body never runs, so there is no chance
    # of a segfault or garbage read.
    bad_payload = [1, 2, 3]
    try:
        processor.process_payload(bad_payload)  # type: ignore[arg-type]
    except TypeError as err:
        print(f"[handled] process_payload({bad_payload}) correctly raised TypeError: {err}")

    # A completely wrong argument type (not even a list) is caught the
    # same way.
    try:
        processor.process_payload("not a list")  # type: ignore[arg-type]
    except TypeError as err:
        print(f"[handled] process_payload('not a list') correctly raised TypeError: {err}")

    print()


if __name__ == "__main__":
    print("=== FastProcessor: C++ class instantiated natively in Python ===\n")
    demo_basic_usage()
    demo_multiple_independent_instances()
    demo_invalid_input_handling()
    print("All demonstrations completed successfully.")
