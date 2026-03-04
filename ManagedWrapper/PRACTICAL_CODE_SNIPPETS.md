# Practical Interop Code Snippets

This file contains ready-to-use code patterns for common C++/CLI interop scenarios.

## 1. Safe String Marshaling

### Bidirectional String Marshaling
```cpp
// C++/CLI
String^ MarshalNativeStringToManaged(const std::string& nativeStr) {
    return msclr::interop::marshal_as<String^>(nativeStr);
}

std::string MarshalManagedStringToNative(String^ managedStr) {
    return msclr::interop::marshal_as<std::string>(managedStr);
}
```

### Null/Empty Safe String Handling
```cpp
String^ SafeMarshalString(const std::string& nativeStr) {
    if (nativeStr.empty()) {
        return String::Empty;
    }
    return msclr::interop::marshal_as<String^>(nativeStr);
}
```

---

## 2. Array and Collection Marshaling

### Pinned Array Marshaling
```cpp
void ProcessManagedArray(cli::array<int>^ managedArray) {
    pin_ptr<int> pinned = &managedArray[0];
    int* nativeArray = pinned;
    
    // Use nativeArray safely while pinned
    NativeProcessArray(nativeArray, managedArray->Length);
    
    // Pinned reference goes out of scope, unpins automatically
}
```

### Vector to Managed Array
```cpp
cli::array<double>^ VectorToManagedArray(const std::vector<double>& vec) {
    cli::array<double>^ result = gcnew cli::array<double>(vec.size());
    for (int i = 0; i < vec.size(); i++) {
        result[i] = vec[i];
    }
    return result;
}
```

### Managed List to Vector
```cpp
std::vector<int> ListToVector(List<int>^ managedList) {
    std::vector<int> result;
    result.reserve(managedList->Count);
    
    for each (int item in managedList) {
        result.push_back(item);
    }
    
    return result;
}
```

### Dictionary to Map
```cpp
std::map<int, String^> DictionaryToMap(Dictionary<int, String^>^ dict) {
    std::map<int, String^> result;
    
    for each (auto kvp in dict) {
        result[kvp.Key] = kvp.Value;
    }
    
    return result;
}
```

---

## 3. Struct Marshaling

### Simple Struct with Primitives
```cpp
// C++/CLI header
public value struct ManagedPoint {
    int X;
    int Y;
};

// Marshaling function
Point MarshalManagedPoint(ManagedPoint managed) {
    Point native;
    native.x = managed.X;
    native.y = managed.Y;
    return native;
}
```

### Struct with Strings (Nested Types)
```cpp
public value struct ManagedEmployee {
    int ID;
    String^ Name;
    String^ Department;
};

void ProcessEmployee(ManagedEmployee managed) {
    msclr::interop::marshal_context context;
    
    Employee nativeEmp;
    nativeEmp.id = managed.ID;
    nativeEmp.name = context.marshal_as<const char*>(managed.Name);
    nativeEmp.department = context.marshal_as<const char*>(managed.Department);
    
    NativeProcessEmployee(nativeEmp);
    // context automatically cleans up marshal_as allocations
}
```

### Bidirectional Struct Marshaling
```cpp
// Pass by reference to modify
void ModifyPerson(ManagedPerson% person) {
    pin_ptr<ManagedPerson> pinned = &person;
    Person* nativePerson = (Person*)pinned;
    
    NativeModifyPerson(*nativePerson);
    
    // Changes are reflected in person
}
```

---

## 4. Callback and Delegate Marshaling

### Simple Callback
```cpp
public delegate void SimpleCallback(int value);

void InvokeCallback(SimpleCallback^ callback) {
    IntPtr ptr = Marshal::GetFunctionPointerForDelegate(callback);
    typedef void (*NativeCallback)(int);
    NativeCallback nativeCb = (NativeCallback)ptr.ToPointer();
    
    NativeCallbackInvoker(nativeCb);
}
```

### Multiple Callbacks
```cpp
public delegate void ProgressCallback(int percent);
public delegate void ErrorCallback(String^ error);

void ExecuteWithCallbacks(ProgressCallback^ progress, ErrorCallback^ error) {
    IntPtr progPtr = Marshal::GetFunctionPointerForDelegate(progress);
    IntPtr errPtr = Marshal::GetFunctionPointerForDelegate(error);
    
    typedef void (*ProgCb)(int);
    typedef void (*ErrCb)(const char*);
    
    ProgCb nativeProg = (ProgCb)progPtr.ToPointer();
    ErrCb nativeErr = (ErrCb)errPtr.ToPointer();
    
    NativeExecuteWithCallbacks(nativeProg, nativeErr);
}
```

### Delegate with Return Value
```cpp
public delegate int TransformCallback(int value);

void ProcessWithTransform(TransformCallback^ transform) {
    IntPtr ptr = Marshal::GetFunctionPointerForDelegate(transform);
    typedef int (*Transform)(int);
    Transform nativeTransform = (Transform)ptr.ToPointer();
    
    int result = NativeProcessWithTransform(nativeTransform);
}
```

---

## 5. Exception Handling

### Basic Exception Mapping
```cpp
void SafeNativeCall() {
    try {
        NativeFunction();
    }
    catch (const std::out_of_range& e) {
        throw gcnew IndexOutOfRangeException(
            gcnew String(e.what()));
    }
    catch (const std::invalid_argument& e) {
        throw gcnew ArgumentException(
            gcnew String(e.what()));
    }
    catch (const std::exception& e) {
        throw gcnew InvalidOperationException(
            gcnew String(e.what()));
    }
}
```

### Detailed Exception Information
```cpp
ref class InteropException : public Exception {
public:
    property int NativeErrorCode;
    property String^ NativeFunction;
    
    InteropException(int code, const char* func, const char* msg)
        : Exception(gcnew String(msg)) {
        NativeErrorCode = code;
        NativeFunction = gcnew String(func);
    }
};

void RobustNativeCall() {
    try {
        NativeFunction();
    }
    catch (const std::exception& e) {
        throw gcnew InteropException(999, 
            "NativeFunction", e.what());
    }
}
```

---

## 6. Memory Management Patterns

### RAII Wrapper Pattern
```cpp
ref class ManagedWrapper {
private:
    NativeObject* m_native;
    
public:
    ManagedWrapper() {
        m_native = new NativeObject();
    }
    
    ~ManagedWrapper() {
        this->!ManagedWrapper();
    }
    
    !ManagedWrapper() {
        delete m_native;
        m_native = nullptr;
    }
};
```

### Using Statement Safety
```csharp
using (var wrapper = new ManagedWrapper()) {
    wrapper.DoSomething();
} // Destructor automatically called
```

### Manual Resource Management
```cpp
void* handle = CreateNativeResource();
try {
    UseResource(handle);
}
finally {
    DestroyNativeResource(handle);
}
```

---

## 7. Performance-Critical Patterns

### Minimize Marshaling in Loops
```cpp
// BAD: Marshals on each iteration
for (int i = 0; i < 1000; i++) {
    String^ str = gcnew String("data");
    NativeFunction(str);  // Marshals each time
}

// GOOD: Marshal once
IntPtr ptr = Marshal::StringToHGlobalAnsi("data");
try {
    for (int i = 0; i < 1000; i++) {
        NativeFunction((char*)ptr.ToPointer());  // No marshaling
    }
} finally {
    Marshal::FreeHGlobal(ptr);
}
```

### Bulk Operation Pattern
```cpp
// Process large collections in native code
std::vector<NativeItem> ProcessBatch(cli::array<ManagedItem>^ items) {
    pin_ptr<ManagedItem> pinned = &items[0];
    NativeItem* native = (NativeItem*)pinned;
    
    std::vector<NativeItem> result(native, native + items->Length);
    NativeProcessBatch(result);
    
    return result;
}
```

### Batched Callbacks
```cpp
void ProcessInBatches(cli::array<ManagedItem>^ items, 
                      int batchSize, 
                      ProgressCallback^ callback) {
    for (int i = 0; i < items->Length; i += batchSize) {
        int batch = Math::Min(batchSize, items->Length - i);
        cli::array<ManagedItem>^ slice = 
            GetSlice(items, i, batch);
        
        ProcessBatch(slice);
        
        int percent = (i + batch) * 100 / items->Length;
        callback(percent);
    }
}
```

---

## 8. Interop Testing Patterns

### Mock Native Function
```cpp
// For testing, use conditional compilation
#ifdef UNIT_TEST
    typedef std::function<void(int)> MockCallback;
    MockCallback g_mockCallback;
    
    void SetMockCallback(MockCallback cb) {
        g_mockCallback = cb;
    }
#endif
```

### Test Harness
```csharp
[TestMethod]
public void TestMarshalingRoundTrip() {
    using (var bridge = new InteropBridge()) {
        var item = new ManagedItem { Id = 1, Value = 42.0 };
        bridge.ProcessItems(new[] { item }, 2.0);
        
        Assert.AreEqual(84.0, item.Value, 0.001);
    }
}
```

---

## 9. Debugging Techniques

### Verify Marshaling
```cpp
// Log marshaling operations for debugging
template<typename T>
T DebugMarshal(T value, const char* name) {
    std::cout << "[Marshal] " << name << std::endl;
    return value;
}

String^ input = "test";
std::string native = DebugMarshal(
    msclr::interop::marshal_as<std::string>(input), 
    "String");
```

### Breakpoint Strategy
```cpp
// Place breakpoints at boundaries
String^ MarshalToNative(String^ input) {
    std::string native = msclr::interop::marshal_as<std::string>(input);
    // BREAKPOINT: Check native string value
    
    std::string result = NativeProcess(native);
    // BREAKPOINT: Check result
    
    return msclr::interop::marshal_as<String^>(result);
}
```

---

## 10. Common Pitfalls and Solutions

### Pitfall 1: GC Collecting Pinned Memory
```cpp
// WRONG: Unpin in separate scope
{
    pin_ptr<int> p = &arr[0];
    NativeFunction(p);
} // Unpins here, but GC might move memory

// RIGHT: Keep pin scope active
pin_ptr<int> p = &arr[0];
NativeFunction(p);
NativeFunction(p);  // Safe
```

### Pitfall 2: Delegate GC Collection
```cpp
// WRONG: Delegate can be GC'd
public delegate void Callback();

public void RegisterCallback(Callback cb) {
    IntPtr ptr = Marshal::GetFunctionPointerForDelegate(cb);
    // cb might be GC'd before use
}

// RIGHT: Keep strong reference
private Callback m_callback;

public void RegisterCallback(Callback cb) {
    m_callback = cb;  // Keep reference
    IntPtr ptr = Marshal::GetFunctionPointerForDelegate(m_callback);
}
```

### Pitfall 3: StringToHGlobalAnsi Memory Leak
```cpp
// WRONG: No cleanup
IntPtr ptr = Marshal::StringToHGlobalAnsi(str);
NativeFunction(ptr);
// Memory leaked!

// RIGHT: Free in finally
IntPtr ptr = Marshal::StringToHGlobalAnsi(str);
try {
    NativeFunction(ptr);
} finally {
    Marshal::FreeHGlobal(ptr);
}
```

### Pitfall 4: Nested String Marshaling
```cpp
// WRONG: Creating multiple allocations
foreach (var item in items) {
    String^ str = item.Name;
    ProcessString(str);  // Marshal each time
}

// RIGHT: Batch or cache
var context = new marshal_context();
foreach (var item in items) {
    const char* str = context.marshal_as<const char*>(item.Name);
    ProcessString(str);  // Use cached
}
```

---

## Quick Reference Table

| Scenario | Technique | Overhead | Best For |
|----------|-----------|----------|----------|
| Simple strings | `marshal_as` | Medium | Occasional conversions |
| String pointers | `StringToHGlobalAnsi` | Low | Repeated native calls |
| Small arrays | Pin and cast | Low | Small datasets |
| Large arrays | Bulk marshal | High | One-time operations |
| Callbacks | Delegate to pointer | Medium | Progress reporting |
| Complex structs | Context marshal | Medium | Nested structures |
| Large memory | Native allocation | Low | Long-term storage |

---

## Resource Cleanup Checklist

```cpp
// Before completing operation, verify:
☑ All StringToHGlobalAnsi allocations freed
☑ All pins released
☑ All delegate references still held
☑ All native allocations freed
☑ All exceptions properly mapped
☑ All callbacks removed or safe
```

---

## Performance Profiling Template

```csharp
var sw = Stopwatch.StartNew();

// Your interop call
bridge.ProcessItems(items, multiplier);

sw.Stop();
Console.WriteLine($"Marshaling + Processing: {sw.ElapsedMilliseconds}ms");

// Profile separately:
// 1. Time native operation
// 2. Time marshaling only
// 3. Calculate overhead
```

---

## Further Resources

- [C++/CLI Documentation](https://docs.microsoft.com/en-us/cpp/dotnet/dotnet-programming-with-cpp-cli)
- [Marshal Class Reference](https://docs.microsoft.com/en-us/dotnet/api/system.runtime.interopservices.marshal)
- [pin_ptr and interior_ptr](https://docs.microsoft.com/en-us/cpp/extensions/pin-ptr-cpp-cli)
- [gcroot Template](https://docs.microsoft.com/en-us/cpp/extensions/gcroot-cpp-cli)
