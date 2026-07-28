// =============================================================================
// data_processor.hpp
//
// Declares FastProcessor: a stateful C++ class exposed to Python via
// Pybind11's py::class_ (Object-Oriented Bindings). See src/bindings.cpp
// for the binding code and src/data_processor.cpp for the implementation.
// =============================================================================

#ifndef DATA_PROCESSOR_HPP
#define DATA_PROCESSOR_HPP

#include <string>
#include <vector>
#include <unordered_map>

namespace data_processor
{
    // -------------------------------------------------------------------
    // FastProcessor
    //
    // A small, stateful "record processor" -- the kind of object an
    // enterprise backend might keep alive across many requests rather
    // than a one-shot free function. Encapsulated (private) state persists
    // across calls to process_payload(), which is exactly the OOP
    // behavior py::class_ is built to expose: Python holds a real handle
    // to a live C++ object, not just a wrapper around a single function
    // call.
    // -------------------------------------------------------------------
    class FastProcessor
    {
    public:
        // Constructor: bound to Python via .def(py::init<>()).
        // Initializes all private state to a clean slate.
        FastProcessor();

        // ---------------------------------------------------------------
        // process_payload
        //
        // Accepts a batch of strings (e.g. log lines, event names, tags --
        // whatever a Python caller collected) and returns a frequency
        // count of each distinct string.
        //
        // Data Contract:
        //   Input:  std::vector<std::string>  <-  Python list[str]
        //   Output: std::unordered_map<std::string, int>  ->  Python dict[str, int]
        //   Both conversions require <pybind11/stl.h> to be included in
        //   bindings.cpp; without it, Pybind11 has no caster for either
        //   container type and the module simply fails to compile.
        //
        // Side effect: increments the object's internal totalBatchesProcessed_
        // and totalItemsProcessed_ counters, which is why get_total_batches()
        // and get_total_items() report accumulating totals across multiple
        // calls from Python -- demonstrating that this is a real stateful
        // object, not a stateless function wrapper.
        // -------------------------------------------------------------------
        std::unordered_map<std::string, int> process_payload(const std::vector<std::string>& data);

        // Public accessors exposing (read-only) private state -- bound as
        // ordinary methods in bindings.cpp. Deliberately no setter is
        // exposed: Python can observe this state but cannot corrupt it,
        // per the "don't leak mutable internals" guidance in the C++ Core
        // Guidelines interface rules.
        int get_total_batches_processed() const;
        int get_total_items_processed() const;

    private:
        int totalBatchesProcessed_;
        int totalItemsProcessed_;
    };

} // namespace data_processor

#endif // DATA_PROCESSOR_HPP
