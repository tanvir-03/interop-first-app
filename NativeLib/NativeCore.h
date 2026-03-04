#pragma once
#include <string>
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <iostream>
#include <map>
#include <chrono>
#include <cstring>

// Native struct
struct NativeItem {
    int id;
    double value;
};

// Advanced: Nested struct for complex marshaling scenarios
struct Address {
    char city[50];
    char country[50];
    int zipCode;
};

struct Person {
    int id;
    char name[100];
    Address address;
    double salary;
};

// Advanced: Struct with dynamic data
struct DataContainer {
    int size;
    double* data; // Pointer to dynamically allocated array
};

// Performance tracking callback
typedef void(*PerformanceCallback)(const char* operation, double milliseconds);

// Callback typedef
typedef void(*ProgressCallback)(int percentage);

class NativeCore {
public:
    // Native string utility
    std::string ReverseString(const std::string& input) {
        std::string reversed = input;
        std::reverse(reversed.begin(), reversed.end());
        return reversed;
    }

    // Native collection utility
    void MultiplyItems(std::vector<NativeItem>& items, double multiplier) {
        for (auto& item : items) {
            item.value *= multiplier;
        }
    }

    // Invokes a callback
    void DoWorkWithCallback(ProgressCallback callback) {
        if (callback) {
            std::cout << "[Native] Starting work..." << std::endl;
            for (int i = 0; i <= 100; i += 50) {
                callback(i);
            }
            std::cout << "[Native] Work completed." << std::endl;
        }
    }

    // Throws a native exception
    void ThrowNativeException() {
        throw std::runtime_error("This is an exception thrown from native C++ code.");
    }

    // ========== ADVANCED SCENARIOS ==========

    // Advanced 1: Complex nested struct marshaling
    void ProcessPerson(Person& person, double salaryBonus) {
        std::cout << "[Native] Processing person: " << person.name 
                  << " from " << person.address.city << std::endl;
        person.salary += salaryBonus;
    }

    // Advanced 2: Collection marshaling - std::vector operations
    void FilterItemsByValue(std::vector<NativeItem>& items, double threshold, std::vector<NativeItem>& result) {
        result.clear();
        for (const auto& item : items) {
            if (item.value > threshold) {
                result.push_back(item);
            }
        }
    }

    // Advanced 3: Collection marshaling - std::map operations
    void BuildItemIndex(const std::vector<NativeItem>& items, std::map<int, double>& index) {
        index.clear();
        for (const auto& item : items) {
            index[item.id] = item.value;
        }
    }

    // Advanced 4: Performance measurement with callback
    void MeasureOperation(PerformanceCallback perfCallback) {
        // Simulate work and report performance
        auto start = std::chrono::high_resolution_clock::now();

        std::vector<double> data(1000000);
        for (int i = 0; i < 1000000; i++) {
            data[i] = std::sqrt(i);
        }

        auto end = std::chrono::high_resolution_clock::now();
        double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

        if (perfCallback) {
            perfCallback("Vector processing", elapsed);
        }
    }

    // Advanced 5: Multiple callbacks for error handling and progress
    void ComplexWorkflow(ProgressCallback progressCb, PerformanceCallback perfCb) {
        auto start = std::chrono::high_resolution_clock::now();

        if (progressCb) progressCb(10);
        std::vector<int> data;
        for (int i = 0; i < 100000; i++) {
            data.push_back(i);
        }

        if (progressCb) progressCb(50);
        std::sort(data.begin(), data.end());

        if (progressCb) progressCb(100);

        auto end = std::chrono::high_resolution_clock::now();
        double elapsed = std::chrono::duration<double, std::milli>(end - start).count();

        if (perfCb) {
            perfCb("Complex workflow", elapsed);
        }
    }

    // Advanced 6: Dynamic memory management
    DataContainer* CreateDataContainer(int size) {
        DataContainer* container = new DataContainer();
        container->size = size;
        container->data = new double[size];

        // Initialize with sample data
        for (int i = 0; i < size; i++) {
            container->data[i] = i * 1.5;
        }

        return container;
    }

    void DestroyDataContainer(DataContainer* container) {
        if (container) {
            delete[] container->data;
            delete container;
        }
    }

    // Advanced 7: Aggregate native exception with details
    void PerformRiskyOperation(int operationId) {
        if (operationId < 0) {
            throw std::invalid_argument("Operation ID must be non-negative");
        }
        if (operationId == 0) {
            throw std::domain_error("Operation ID cannot be zero");
        }
        if (operationId > 1000) {
            throw std::out_of_range("Operation ID exceeds maximum allowed value");
        }
        std::cout << "[Native] Operation " << operationId << " completed successfully." << std::endl;
    }

    // Advanced 8: Batch processing with statistics
    struct ProcessingStats {
        int itemsProcessed;
        double totalValue;
        double averageValue;
    };

    ProcessingStats BatchProcessItems(const std::vector<NativeItem>& items) {
        ProcessingStats stats = {0, 0.0, 0.0};
        stats.itemsProcessed = items.size();

        for (const auto& item : items) {
            stats.totalValue += item.value;
        }

        if (stats.itemsProcessed > 0) {
            stats.averageValue = stats.totalValue / stats.itemsProcessed;
        }

        return stats;
    }

    // Advanced 9: String manipulation with error reporting
    std::string TransformString(const std::string& input, bool toUpper) {
        if (input.empty()) {
            throw std::runtime_error("Input string cannot be empty");
        }

        std::string result = input;
        for (auto& c : result) {
            if (toUpper) {
                c = std::toupper(c);
            } else {
                c = std::tolower(c);
            }
        }
        return result;
    }

    // Advanced 10: Memory-intensive operation with lifetime management
    void AnalyzeLargeDataset(const std::vector<NativeItem>& items, std::vector<double>& analysis) {
        analysis.clear();

        // Calculate various statistics
        if (items.empty()) {
            return;
        }

        double sum = 0.0;
        double minVal = items[0].value;
        double maxVal = items[0].value;

        for (const auto& item : items) {
            sum += item.value;
            if (item.value < minVal) minVal = item.value;
            if (item.value > maxVal) maxVal = item.value;
        }

        analysis.push_back(sum);
        analysis.push_back(minVal);
        analysis.push_back(maxVal);
        analysis.push_back(sum / items.size()); // average
    }
};