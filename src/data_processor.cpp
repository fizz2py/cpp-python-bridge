// =============================================================================
// data_processor.cpp
//
// Implementation of data_processor::FastProcessor, declared in
// include/data_processor.hpp.
// =============================================================================

#include "data_processor.hpp"

namespace data_processor
{
    FastProcessor::FastProcessor()
        : totalBatchesProcessed_(0),
          totalItemsProcessed_(0)
    {
    }

    std::unordered_map<std::string, int> FastProcessor::process_payload(const std::vector<std::string>& data)
    {
        std::unordered_map<std::string, int> frequency;
        frequency.reserve(data.size()); // avoid repeated rehashing on large payloads

        for (const std::string& item : data)
        {
            // operator[] default-constructs the int (0) on first sight of a
            // given key, then we increment it -- a single hash lookup per
            // item, O(1) average case, O(N) total for the whole payload.
            ++frequency[item];
        }

        ++totalBatchesProcessed_;
        totalItemsProcessed_ += static_cast<int>(data.size());

        return frequency;
    }

    int FastProcessor::get_total_batches_processed() const
    {
        return totalBatchesProcessed_;
    }

    int FastProcessor::get_total_items_processed() const
    {
        return totalItemsProcessed_;
    }

} // namespace data_processor
