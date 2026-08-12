
#ifndef DATA_PROCESSOR_HPP
#define DATA_PROCESSOR_HPP

#include <string>
#include <vector>
#include <unordered_map>
#include <stdexcept>

#include <pybind11/pybind11.h>
#include <pybind11/numpy.h>

namespace py = pybind11;

namespace data_processor
{
     
   
    class DataProcessingError : public std::exception
    {
    public:
        explicit DataProcessingError(std::string message) : message_(std::move(message)) {}
        const char* what() const noexcept override { return message_.c_str(); }

    private:
        std::string message_;
    };

    
    // FastProcessor
    //
    // A stateful "record processor" object exposed to Python via
    // py::class_. Encapsulated (private) state persists across calls,
    // matching how a real backend service object would behave.
    
    class FastProcessor
    {
    public:
        FastProcessor();

        
   
        std::unordered_map<std::string, int> process_text_payload(const std::vector<std::string>& data);

        
        std::unordered_map<std::string, double> process_payload(py::array_t<double> input);

        int get_total_batches_processed() const;
        int get_total_items_processed() const;
        long long get_total_numeric_elements_processed() const;

    private:
        int totalBatchesProcessed_;
        int totalItemsProcessed_;
        long long totalNumericElementsProcessed_;
    };

} 

#endif 
