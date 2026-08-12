// =============================================================================
// data_processor.cpp
//
// Implementation of data_processor::FastProcessor, declared in
// include/data_processor.hpp.
//
// Day 18: process_payload() reads and writes NumPy's own memory buffer
// directly via the raw pointer obtained from py::array_t::request() --
// no intermediate std::vector copy is ever created.
// =============================================================================

#include "data_processor.hpp"

#include <cmath>

namespace data_processor
{
    FastProcessor::FastProcessor()
        : totalBatchesProcessed_(0),
          totalItemsProcessed_(0),
          totalNumericElementsProcessed_(0)
    {
    }

    std::unordered_map<std::string, int> FastProcessor::process_text_payload(const std::vector<std::string>& data)
    {
        std::unordered_map<std::string, int> frequency;
        frequency.reserve(data.size());

        for (const std::string& item : data)
        {
            ++frequency[item];
        }

        ++totalBatchesProcessed_;
        totalItemsProcessed_ += static_cast<int>(data.size());

        return frequency;
    }

    std::unordered_map<std::string, double> FastProcessor::process_payload(py::array_t<double> input)
    {
        // request() asks NumPy for a description of its buffer (pointer,
        // shape, strides, itemsize) via the Python buffer protocol.
        // Crucially, this does NOT copy any of the underlying data -- it
        // is an O(1) metadata handshake, regardless of array size.
        py::buffer_info buf = input.request();

        // --- Validation layer 1: dimensionality ---
        if (buf.ndim != 1)
        {
            throw DataProcessingError(
                "process_payload: expected a 1-dimensional array, got " +
                std::to_string(buf.ndim) + " dimensions");
        }

        // --- Validation layer 2: non-empty ---
        if (buf.shape[0] == 0)
        {
            throw DataProcessingError("process_payload: array must not be empty");
        }

        // --- Validation layer 3: memory contiguity ---
        // For a 1-D array, "C-contiguous" means each element sits exactly
        // sizeof(double) bytes after the previous one in memory (stride ==
        // itemsize). A NumPy slice with a step, e.g. arr[::2], produces a
        // VIEW whose stride is 2 * sizeof(double) -- the raw pointer is
        // still valid, but walking it as though it were packed would read
        // the wrong elements (or walk past allocated memory on the last
        // stride). We refuse raw-pointer access unless the buffer is
        // fully packed, and tell the caller how to fix it.
        const auto elementStride = buf.strides[0];
        const auto expectedStride = static_cast<py::ssize_t>(sizeof(double));
        if (elementStride != expectedStride)
        {
            throw DataProcessingError(
                "process_payload: array is not contiguous (stride=" + std::to_string(elementStride) +
                " bytes, expected " + std::to_string(expectedStride) +
                " bytes for a packed float64 array). This usually happens with a "
                "strided slice like arr[::2]. Pass a contiguous array instead, e.g. "
                "np.ascontiguousarray(arr).");
        }

        // --- Zero-copy access: raw pointer straight into NumPy's buffer ---
        double* rawPtr = static_cast<double*>(buf.ptr);
        const py::ssize_t n = buf.shape[0];

        // Pass 1: sum / min / max in a single linear sweep.
        double sum = 0.0;
        double minVal = rawPtr[0];
        double maxVal = rawPtr[0];
        for (py::ssize_t i = 0; i < n; ++i)
        {
            const double value = rawPtr[i];
            sum += value;
            if (value < minVal) minVal = value;
            if (value > maxVal) maxVal = value;
        }
        const double mean = sum / static_cast<double>(n);

        // Pass 2: variance (needs the mean from pass 1 first).
        double squaredDiffSum = 0.0;
        for (py::ssize_t i = 0; i < n; ++i)
        {
            const double diff = rawPtr[i] - mean;
            squaredDiffSum += diff * diff;
        }
        const double variance = squaredDiffSum / static_cast<double>(n);
        const double stddev = std::sqrt(variance);

        // Pass 3: z-score normalize IN PLACE. This writes directly back
        // into the caller's own NumPy array -- proof that no copy was
        // ever made: the array the Python caller passed in comes back
        // mutated after this call returns.
        if (stddev > 0.0)
        {
            for (py::ssize_t i = 0; i < n; ++i)
            {
                rawPtr[i] = (rawPtr[i] - mean) / stddev;
            }
        }

        ++totalBatchesProcessed_;
        totalNumericElementsProcessed_ += static_cast<long long>(n);

        return {
            {"count", static_cast<double>(n)},
            {"mean", mean},
            {"stddev", stddev},
            {"min", minVal},
            {"max", maxVal},
        };
    }

    int FastProcessor::get_total_batches_processed() const
    {
        return totalBatchesProcessed_;
    }

    int FastProcessor::get_total_items_processed() const
    {
        return totalItemsProcessed_;
    }

    long long FastProcessor::get_total_numeric_elements_processed() const
    {
        return totalNumericElementsProcessed_;
    }

} // namespace data_processor
