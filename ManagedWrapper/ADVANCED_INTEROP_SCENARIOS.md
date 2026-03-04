# Advanced C++/CLI Interop Scenarios Guide

This document covers the new advanced interop examples added to demonstrate real-world C++/CLI patterns and best practices.

## Overview

The enhanced `ManagedWrapper` project now includes 10 advanced interop scenarios that build upon the foundational examples:

### **Advanced Scenario 1: Complex Nested Struct Marshaling**
**File**: `ManagedWrapper.h` - `ProcessPerson` method

**Pattern**: Marshaling managed value types with nested structures to native C++ structs

**Key Concepts**:
- Nested value struct marshaling (`ManagedPerson` → `Person`)
- String marshaling within nested structs (System::String^ → char[])
- Using `msclr::interop::marshal_context` for scope-based marshaling
- Bi-directional data flow (managed ↔ native ↔ managed)

**Use Cases**:
- Data models with hierarchical structures
- Configuration objects with nested settings
- Entity mappings between managed and native domains

**Example**:
```csharp
var person = new ManagedPerson 
{ 
    Name = "John Doe", 
    Address = new ManagedAddress { City = "NYC", Country = "USA" },
    Salary = 75000.0 
};
bridge.ProcessPerson(ref person, 5000.0);
```

---

### **Advanced Scenario 2: Collection Filtering (Vector Marshaling)**
**File**: `ManagedWrapper.h` - `FilterItemsByValue` method

**Pattern**: Marshaling managed arrays to native vectors, processing, and returning filtered results

**Key Concepts**:
- Managed array → native `std::vector` conversion
- Using `pin_ptr` for safe pinning during conversion
- Filtering logic in native code
- Result conversion back to managed array

**Use Cases**:
- Data filtering operations
- Query-like operations on collections
- Bulk data processing in native code

**Example**:
```csharp
var filtered = bridge.FilterItemsByValue(items, 10.0); // items with value > 10
```

**Performance Consideration**: Marshaling involves copying data; for large datasets, consider:
- Keeping data on native side when possible
- Batching operations to reduce marshaling overhead
- Using pass-by-reference for in-place modifications

---

### **Advanced Scenario 3: Dictionary/Map Marshaling**
**File**: `ManagedWrapper.h` - `BuildItemIndex` method

**Pattern**: Converting native `std::map` to managed `Dictionary<K,V>`

**Key Concepts**:
- Native container type conversion
- Creating managed collections from native iterators
- Type compatibility mapping

**Use Cases**:
- Efficient lookups by ID
- Indexing operations from native code
- Cache-like structures

**Example**:
```csharp
var index = bridge.BuildItemIndex(items);
double value = index[itemId];
```

---

### **Advanced Scenario 4: Performance Measurement with Callbacks**
**File**: `ManagedWrapper.h` - `MeasurePerformance` method

**Pattern**: Using delegates to measure native code performance

**Key Concepts**:
- `PerformanceDelegate` for performance reporting
- Function pointer marshaling for performance callbacks
- Timing operations in native code

**Use Cases**:
- Performance profiling of native operations
- Identifying bottlenecks
- Performance monitoring in production

**Example**:
```csharp
bridge.MeasurePerformance((operation, ms) => 
    Console.WriteLine($"{operation}: {ms}ms"));
```

---

### **Advanced Scenario 5: Complex Workflow with Multiple Callbacks**
**File**: `ManagedWrapper.h` - `ExecuteComplexWorkflow` method

**Pattern**: Coordinating multiple callback delegates for progress and performance monitoring

**Key Concepts**:
- Multiple function pointer conversions in single method
- Interleaved progress and performance reporting
- Complex native operations with dual feedback channels

**Use Cases**:
- Long-running operations with progress indication
- Concurrent performance monitoring
- Workflow orchestration with feedback

**Example**:
```csharp
bridge.ExecuteComplexWorkflow(
    progressCb: (percent) => Console.WriteLine($"Progress: {percent}%"),
    perfCb: (op, ms) => Console.WriteLine($"{op}: {ms}ms")
);
```

---

### **Advanced Scenario 6: Exception Handling Across Boundaries**
**File**: `ManagedWrapper.h` - `PerformRiskyOperation` method

**Pattern**: Catching different native exception types and mapping to appropriate managed exceptions

**Key Concepts**:
- Multiple `catch` blocks for different exception types
- `std::invalid_argument` → `ArgumentException`
- `std::domain_error` → `ArgumentException`
- `std::out_of_range` → `OverflowException`
- Generic exception fallback

**Use Cases**:
- Preserving exception semantics across boundaries
- Providing meaningful error information to managed code
- Graceful error handling in interop scenarios

**Example**:
```csharp
try 
{
    bridge.PerformRiskyOperation(operationId);
}
catch (ArgumentException ex) { /* handle validation errors */ }
catch (OverflowException ex) { /* handle range errors */ }
```

**Best Practice**: 
- Always provide a generic `std::exception` catch as fallback
- Map native exception types to semantically similar managed types
- Preserve exception messages for debugging

---

### **Advanced Scenario 7: Batch Processing Statistics**
**File**: `ManagedWrapper.h` - `GetProcessingStats` method

**Pattern**: Aggregating statistics from collection processing

**Key Concepts**:
- Struct return value marshaling
- Array marshaling for input
- Calculating aggregates in native code

**Use Cases**:
- Data analysis operations
- Statistical reporting
- Validation checks

**Example**:
```csharp
var stats = bridge.GetProcessingStats(items);
Console.WriteLine($"Average: {stats.AverageValue}, Total: {stats.TotalValue}");
```

---

### **Advanced Scenario 8: String Transformation with Error Handling**
**File**: `ManagedWrapper.h` - `TransformString` method

**Pattern**: String manipulation with native error handling

**Key Concepts**:
- Bidirectional string marshaling
- Exception handling during transformation
- Input validation in native code

**Use Cases**:
- Text processing
- Data normalization
- Format conversions

**Example**:
```csharp
string upper = bridge.TransformString("hello", toUpper: true);  // "HELLO"
```

---

### **Advanced Scenario 9: Large Dataset Analysis**
**File**: `ManagedWrapper.h` - `AnalyzeLargeDataset` method

**Pattern**: Processing large data collections and returning analysis results

**Key Concepts**:
- Efficient batch marshaling
- Multi-statistic calculation
- Vector return value conversion

**Use Cases**:
- Data analytics
- Statistical computation
- Summary report generation

**Example**:
```csharp
var analysis = bridge.AnalyzeLargeDataset(items);
// analysis[0] = sum, analysis[1] = min, analysis[2] = max, analysis[3] = average
```

---

### **Advanced Scenario 10: Memory Lifetime Management**
**File**: `ManagedWrapper.h` - `AllocateDataContainer`, `ReadDataContainer`, `DeallocateDataContainer`

**Pattern**: Managing native memory allocation from managed code

**Key Concepts**:
- Native memory allocation in native code
- Passing opaque pointer handles through managed layer
- Manual memory management responsibility
- Safe deallocation from managed code

**Use Cases**:
- Large buffer management
- Complex native object lifecycle
- Avoiding GC pressure for large allocations

**Example**:
```csharp
IntPtr container = (IntPtr)bridge.AllocateDataContainer(size);
var data = bridge.ReadDataContainer((void*)container);
bridge.DeallocateDataContainer((void*)container);
```

**Important**: 
- Ensure proper cleanup to prevent memory leaks
- Use try-finally or using patterns for safety
- Document ownership and lifecycle requirements

---

## Performance Considerations

### Marshaling Costs
1. **String Marshaling**: O(n) where n = string length
   - Use `marshal_as` for small strings
   - Consider `StringToHGlobalAnsi` for repeated use

2. **Array/Vector Marshaling**: O(n) where n = array size
   - Pinning doesn't copy but prevents GC movement
   - Consider keeping data in native if frequently accessed

3. **Collection Marshaling**: O(n) iteration + conversion
   - Batch operations to amortize marshaling cost
   - Cache results when possible

### Pinning Implications
- `pin_ptr` prevents garbage collection of the pinned memory
- Keep pinning duration minimal
- Don't hold pins across long-running operations

### Memory Management Best Practices
- Use RAII principles in C++ for automatic cleanup
- Explicitly manage ownership (who owns what?)
- Document memory transfer across boundaries
- Use smart pointers when possible in C++

---

## Real-World Patterns

### Pattern 1: Lazy Evaluation
```cpp
// Keep data on native side, only query/extract when needed
std::vector<NativeItem> m_nativeData;

// Managed code calls FilterItemsByValue instead of copying all data
```

### Pattern 2: Callback-Based Monitoring
```csharp
// Monitor multiple aspects of operation
bridge.ExecuteComplexWorkflow(
    progressCb, perfCb  // Parallel reporting
);
```

### Pattern 3: Exception Aggregation
```csharp
// Map specific exceptions for proper error handling
try { bridge.PerformRiskyOperation(id); }
catch (ArgumentException) { /* validation */ }
catch (OverflowException) { /* range */ }
```

### Pattern 4: Chunked Processing
```csharp
// Process large datasets in chunks to minimize marshaling impact
for (int i = 0; i < data.Length; i += chunkSize)
{
    var chunk = ExtractChunk(data, i, chunkSize);
    bridge.ProcessItems(chunk, multiplier);
}
```

---

## Debugging Mixed-Mode Code

1. **Enable Native Debugging**: 
   - Project Properties → Debugging → Enable Native Code Debugging

2. **Step Through Boundaries**:
   - Use F11 (Step Into) to trace calls between managed and native code

3. **Mixed-Mode Breakpoints**:
   - Set breakpoints in both C++ and C# code
   - Inspect managed and native variables in debugger

4. **Performance Profiling**:
   - Use VS Performance Profiler for both layers
   - Monitor marshaling and GC impact

---

## Checklist for Safe Interop

- [ ] String marshaling: Check for null/empty strings
- [ ] Array marshaling: Verify array bounds and lengths
- [ ] Exception handling: Catch all relevant exception types
- [ ] Memory management: Ensure proper allocation/deallocation
- [ ] Pinning: Minimize duration, avoid nested pins
- [ ] Callbacks: Keep delegate references alive (prevent GC)
- [ ] Performance: Measure actual impact before optimization
- [ ] Documentation: Record ownership and lifecycle requirements

---

## Summary

These advanced scenarios demonstrate production-ready patterns for:
- Complex data structure marshaling
- Efficient collection processing
- Performance monitoring and optimization
- Robust exception handling
- Memory management across boundaries
- Real-world interop challenges

For production systems, always:
1. Measure actual performance impact
2. Document ownership semantics
3. Implement comprehensive error handling
4. Profile both layers of your application
5. Review marshaling overhead for hot paths
