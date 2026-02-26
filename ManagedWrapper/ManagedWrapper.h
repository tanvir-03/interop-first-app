#pragma once
#include "NativeCore.h"
#include <msclr/marshal_cppstd.h>

using namespace System;

namespace ManagedWrapper {

    // Managed equivalent of NativeItem
    public value struct ManagedItem {
        int Id;
        double Value;
    };

    public ref class InteropBridge {
    private:
        NativeCore* m_nativeCore; // Pointer to unmanaged memory

    public:
        InteropBridge() {
            m_nativeCore = new NativeCore();
        }

        // Destructor (called by standard IDisposable/using block)
        ~InteropBridge() { this->!InteropBridge(); }

        // Finalizer (called by Garbage Collector)
        !InteropBridge() {
            delete m_nativeCore;
            m_nativeCore = nullptr;
        }

        // 1. String Marshaling
        String^ ReverseString(String^ input) {
            // Marshal managed System::String to native std::string
            std::string nativeStr = msclr::interop::marshal_as<std::string>(input);

            // Call native method
            std::string result = m_nativeCore->ReverseString(nativeStr);

            // Marshal native std::string back to managed System::String
            return msclr::interop::marshal_as<String^>(result);
        }

        // 2. Struct and Array Marshaling
        void ProcessItems(cli::array<ManagedItem>^ items, double multiplier) {
            // Pin the managed array so the GC doesn't move it
            pin_ptr<ManagedItem> pinned_items = &items[0];

            // Cast the pinned managed struct array to a native struct pointer
            // (Only works if the struct layout exactly matches)
            NativeItem* nativeArray = reinterpret_cast<NativeItem*>(pinned_items);

            // Create a std::vector spanning the pinned array
            std::vector<NativeItem> nativeVec(nativeArray, nativeArray + items->Length);

            // Process data in native code
            m_nativeCore->MultiplyItems(nativeVec, multiplier);

            // Copy results back to the managed array
            for (int i = 0; i < items->Length; i++) {
                items[i].Value = nativeVec[i].value;
            }
        }
    };
}