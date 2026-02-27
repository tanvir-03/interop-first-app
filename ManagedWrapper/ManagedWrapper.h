#pragma once
#include "NativeCore.h"
#include <msclr/marshal_cppstd.h>
#include <msclr/gcroot.h>
#include <iostream>

using namespace System;
using namespace System::Runtime::InteropServices;

namespace ManagedWrapper {

    // Managed equivalent of NativeItem (Value class / struct)
    public value struct ManagedItem {
        int Id;
        double Value;
    };

    // Delegate for Callback Marshaling
    public delegate void ProgressDelegate(int percentage);

    // Unmanaged class demonstrating gcroot
    // Holds a managed reference (ProgressDelegate^) in native C++ memory
    class UnmanagedObserver {
    private:
        msclr::gcroot<ProgressDelegate^> m_managedDelegate;
    public:
        UnmanagedObserver(ProgressDelegate^ del) {
            m_managedDelegate = del;
        }
        void Notify(int value) {
            if (m_managedDelegate) {
                m_managedDelegate->Invoke(value);
            }
        }
    };

    // Ref class: Managed Reference Type for Interop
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

        // 1. String Marshaling (marshal_as)
        // Managed type vs Native type (System::String^ vs std::string)
        String^ ReverseString(String^ input) {
            // Marshal managed System::String to native std::string
            std::string nativeStr = msclr::interop::marshal_as<std::string>(input);

            // Call native method
            std::string result = m_nativeCore->ReverseString(nativeStr);

            // Marshal native std::string back to managed System::String
            return msclr::interop::marshal_as<String^>(result);
        }

        // 2. Struct and Array Marshaling (pin_ptr)
        void ProcessItems(cli::array<ManagedItem>^ items, double multiplier) {
            // Pin the managed array so the GC doesn't move it
            pin_ptr<ManagedItem> pinned_items = &items[0];

            // Cast the pinned managed struct array to a native struct pointer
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

        // 3. String Marshaling using StringToHGlobalAnsi (char*)
        void PrintStringWithHGlobal(String^ input) {
            IntPtr ptr = Marshal::StringToHGlobalAnsi(input);
            try {
                char* nativeChars = static_cast<char*>(ptr.ToPointer());
                std::cout << "[Native] Received via char* HGlobal: " << nativeChars << std::endl;
            }
            finally {
                Marshal::FreeHGlobal(ptr);
            }
        }

        // 4. Callback Marshaling
        void InvokeNativeWithCallback(ProgressDelegate^ progressDelegate) {
            // Get unmanaged function pointer to the managed delegate
            IntPtr funcPtr = Marshal::GetFunctionPointerForDelegate(progressDelegate);
            ProgressCallback nativeCallback = static_cast<ProgressCallback>(funcPtr.ToPointer());
            
            // Pass to native core
            // Note: If crossing native -> managed is done here, consider Mixed-Mode Debugging 
            // to follow the callstack seamlessly through the boundaries!
            m_nativeCore->DoWorkWithCallback(nativeCallback);
        }

        // 5. Exception handling across boundaries
        void TriggerException() {
            try {
                m_nativeCore->ThrowNativeException();
            }
            catch (const std::exception& e) {
                // Catch standard C++ exception and wrap it in a .NET exception
                String^ managedMsg = gcnew String(e.what());
                throw gcnew InvalidOperationException("Wrapped Native Exception: " + managedMsg);
            }
            catch (...) {
                throw gcnew ApplicationException("An unknown native exception occurred.");
            }
        }

        // 6. interior_ptr example (modifying managed objects directly)
        void IncrementItems(cli::array<ManagedItem>^ items) {
            // using interior_ptr to iterate and modify a managed array directly without pinning
            for (int i = 0; i < items->Length; i++) {
                interior_ptr<ManagedItem> pItem = &items[i];
                pItem->Value += 1.0;
            }
        }

        // 7. gcroot example action
        void DemonstrateGcRoot(ProgressDelegate^ del) {
            // Pass a managed delegate to a newly created native C++ object
            // The native object uses gcroot to hold the managed reference safely
            UnmanagedObserver* observer = new UnmanagedObserver(del);
            observer->Notify(42); 
            delete observer;
        }
    };
}