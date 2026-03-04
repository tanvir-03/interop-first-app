#pragma once
#include "NativeCore.h"
#include <msclr/marshal_cppstd.h>
#include <msclr/gcroot.h>
#include <iostream>
#include <cstring>

using namespace System;
using namespace System::Runtime::InteropServices;
using namespace System::Collections::Generic;

namespace ManagedWrapper {

    // Managed equivalent of NativeItem (Value class / struct)
    public value struct ManagedItem {
        int Id;
        double Value;
    };

    // Advanced: Managed equivalent of Address struct
    public value struct ManagedAddress {
        String^ City;
        String^ Country;
        int ZipCode;
    };

    // Advanced: Managed equivalent of Person struct with nested type
    public value struct ManagedPerson {
        int Id;
        String^ Name;
        ManagedAddress Address;
        double Salary;
    };

    // Advanced: Managed equivalent of ProcessingStats
    public value struct ProcessingStats {
        int ItemsProcessed;
        double TotalValue;
        double AverageValue;
    };

    // Advanced: Delegate for Performance Monitoring
    public delegate void PerformanceDelegate(String^ operation, double milliseconds);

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

        // ========== ADVANCED SCENARIOS ==========

        // Advanced 1: Complex Struct Marshaling with Nested Types
        void ProcessPerson(ManagedPerson% person, double salaryBonus) {
            // Marshal managed Person to native Person
            Person nativePerson;
            nativePerson.id = person.Id;

            // Marshal nested strings to char arrays
            msclr::interop::marshal_context context;
            const char* namePtr = context.marshal_as<const char*>(person.Name);
            strcpy_s(nativePerson.name, sizeof(nativePerson.name), namePtr);

            const char* cityPtr = context.marshal_as<const char*>(person.Address.City);
            strcpy_s(nativePerson.address.city, sizeof(nativePerson.address.city), cityPtr);

            const char* countryPtr = context.marshal_as<const char*>(person.Address.Country);
            strcpy_s(nativePerson.address.country, sizeof(nativePerson.address.country), countryPtr);

            nativePerson.address.zipCode = person.Address.ZipCode;
            nativePerson.salary = person.Salary;

            // Call native method
            m_nativeCore->ProcessPerson(nativePerson, salaryBonus);

            // Marshal results back to managed
            person.Salary = nativePerson.salary;
        }

        // Advanced 2: Collection Marshaling - Filter items using std::vector
        cli::array<ManagedItem>^ FilterItemsByValue(cli::array<ManagedItem>^ items, double threshold) {
            // Convert managed array to native vector
            pin_ptr<ManagedItem> pinned = &items[0];
            NativeItem* nativeArray = reinterpret_cast<NativeItem*>(pinned);
            std::vector<NativeItem> nativeVec(nativeArray, nativeArray + items->Length);

            // Call native filter
            std::vector<NativeItem> resultVec;
            m_nativeCore->FilterItemsByValue(nativeVec, threshold, resultVec);

            // Convert result back to managed array
            cli::array<ManagedItem>^ resultArray = gcnew cli::array<ManagedItem>(resultVec.size());
            for (int i = 0; i < resultVec.size(); i++) {
                resultArray[i].Id = resultVec[i].id;
                resultArray[i].Value = resultVec[i].value;
            }

            return resultArray;
        }

        // Advanced 3: Collection Marshaling - Build Dictionary from std::map
        Dictionary<int, double>^ BuildItemIndex(cli::array<ManagedItem>^ items) {
            // Convert managed array to native vector
            pin_ptr<ManagedItem> pinned = &items[0];
            NativeItem* nativeArray = reinterpret_cast<NativeItem*>(pinned);
            std::vector<NativeItem> nativeVec(nativeArray, nativeArray + items->Length);

            // Call native method to build map
            std::map<int, double> nativeMap;
            m_nativeCore->BuildItemIndex(nativeVec, nativeMap);

            // Convert std::map to managed Dictionary
            Dictionary<int, double>^ managedDict = gcnew Dictionary<int, double>();
            for (const auto& pair : nativeMap) {
                managedDict[pair.first] = pair.second;
            }

            return managedDict;
        }

        // Advanced 4: Performance Measurement with Callback
        void MeasurePerformance(PerformanceDelegate^ perfDelegate) {
            // Marshal managed delegate to native function pointer
            IntPtr funcPtr = Marshal::GetFunctionPointerForDelegate(perfDelegate);
            PerformanceCallback nativeCallback = static_cast<PerformanceCallback>(funcPtr.ToPointer());

            m_nativeCore->MeasureOperation(nativeCallback);
        }

        // Advanced 5: Multiple Callbacks for Complex Workflow
        void ExecuteComplexWorkflow(ProgressDelegate^ progressDelegate, PerformanceDelegate^ perfDelegate) {
            IntPtr progPtr = Marshal::GetFunctionPointerForDelegate(progressDelegate);
            ProgressCallback nativeProgCallback = static_cast<ProgressCallback>(progPtr.ToPointer());

            IntPtr perfPtr = Marshal::GetFunctionPointerForDelegate(perfDelegate);
            PerformanceCallback nativePerfCallback = static_cast<PerformanceCallback>(perfPtr.ToPointer());

            m_nativeCore->ComplexWorkflow(nativeProgCallback, nativePerfCallback);
        }

        // Advanced 6: Exception Handling - Multiple exception types
        void PerformRiskyOperation(int operationId) {
            try {
                m_nativeCore->PerformRiskyOperation(operationId);
            }
            catch (const std::invalid_argument& e) {
                String^ msg = gcnew String(e.what());
                throw gcnew ArgumentException("Invalid argument from native: " + msg);
            }
            catch (const std::domain_error& e) {
                String^ msg = gcnew String(e.what());
                throw gcnew ArgumentException("Domain error from native: " + msg);
            }
            catch (const std::out_of_range& e) {
                String^ msg = gcnew String(e.what());
                throw gcnew OverflowException("Out of range from native: " + msg);
            }
            catch (const std::exception& e) {
                String^ msg = gcnew String(e.what());
                throw gcnew InvalidOperationException("Native exception: " + msg);
            }
        }

        // Advanced 7: Batch Processing with Statistics
        ProcessingStats GetProcessingStats(cli::array<ManagedItem>^ items) {
            // Convert managed array to native vector
            pin_ptr<ManagedItem> pinned = &items[0];
            NativeItem* nativeArray = reinterpret_cast<NativeItem*>(pinned);
            std::vector<NativeItem> nativeVec(nativeArray, nativeArray + items->Length);

            // Call native batch processor
            NativeCore::ProcessingStats nativeStats = m_nativeCore->BatchProcessItems(nativeVec);

            // Convert to managed struct
            ProcessingStats stats;
            stats.ItemsProcessed = nativeStats.itemsProcessed;
            stats.TotalValue = nativeStats.totalValue;
            stats.AverageValue = nativeStats.averageValue;

            return stats;
        }

        // Advanced 8: String Transformation with Error Handling
        String^ TransformString(String^ input, bool toUpper) {
            try {
                std::string nativeStr = msclr::interop::marshal_as<std::string>(input);
                std::string result = m_nativeCore->TransformString(nativeStr, toUpper);
                return msclr::interop::marshal_as<String^>(result);
            }
            catch (const std::exception& e) {
                String^ msg = gcnew String(e.what());
                throw gcnew ArgumentException("String transformation failed: " + msg);
            }
        }

        // Advanced 9: Large Dataset Analysis
        cli::array<double>^ AnalyzeLargeDataset(cli::array<ManagedItem>^ items) {
            // Convert managed array to native vector
            pin_ptr<ManagedItem> pinned = &items[0];
            NativeItem* nativeArray = reinterpret_cast<NativeItem*>(pinned);
            std::vector<NativeItem> nativeVec(nativeArray, nativeArray + items->Length);

            // Call native analysis
            std::vector<double> analysisVec;
            m_nativeCore->AnalyzeLargeDataset(nativeVec, analysisVec);

            // Convert to managed array
            cli::array<double>^ resultArray = gcnew cli::array<double>(analysisVec.size());
            for (int i = 0; i < analysisVec.size(); i++) {
                resultArray[i] = analysisVec[i];
            }

            return resultArray;
        }

        // Advanced 10: Memory Lifetime Management - Dynamic allocation from native
        void* AllocateDataContainer(int size) {
            return static_cast<void*>(m_nativeCore->CreateDataContainer(size));
        }

        cli::array<double>^ ReadDataContainer(void* containerPtr) {
            DataContainer* container = static_cast<DataContainer*>(containerPtr);
            if (!container) {
                throw gcnew NullReferenceException("Invalid container pointer");
            }

            cli::array<double>^ resultArray = gcnew cli::array<double>(container->size);
            for (int i = 0; i < container->size; i++) {
                resultArray[i] = container->data[i];
            }

            return resultArray;
        }

        void DeallocateDataContainer(void* containerPtr) {
            DataContainer* container = static_cast<DataContainer*>(containerPtr);
            m_nativeCore->DestroyDataContainer(container);
        }
    };
}