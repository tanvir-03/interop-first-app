#pragma once
#include <string>
#include <vector>
#include <algorithm>
#include <stdexcept>
#include <iostream>

// Native struct
struct NativeItem {
    int id;
    double value;
};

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
};