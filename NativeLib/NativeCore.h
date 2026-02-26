#pragma once
#include <string>
#include <vector>
#include <algorithm>

// Native struct
struct NativeItem {
    int id;
    double value;
};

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
};