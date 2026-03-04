using System;
using System.Collections.Generic;
using ManagedWrapper;

namespace TestApp
{
    class Program
    {
        // need unsafe to use AllocateDataContainer and ReadDataContainer in memory management
        static unsafe void Main(string[] args)
        {
            try
            {
                // The using statement automatically calls the wrapper's destructor (~InteropBridge)
                // Mixed-Mode Debugging Tip: You can step-into (F11) bridge methods from managed code 
                // directly into native C++ if Native Debugging is enabled in project properties!
                using (var bridge = new InteropBridge())
                {
                    Console.WriteLine("--- Topic: String Marshaling (marshal_as) ---");
                    string original = "Hello World";
                    string reversed = bridge.ReverseString(original);
                    Console.WriteLine($"Original: {original}, Reversed: {reversed}\n");

                    Console.WriteLine("--- Topic: Arrays and Structs (pin_ptr) ---");
                    var items = new ManagedItem[]
                    {
                        new ManagedItem { Id = 1, Value = 10.5 },
                        new ManagedItem { Id = 2, Value = 20.0 }
                    };

                    Console.WriteLine("Before Processing:");
                    foreach (var item in items) Console.WriteLine($"ID: {item.Id}, Value: {item.Value}");

                    bridge.ProcessItems(items, 2.0);

                    Console.WriteLine("\nAfter Processing (Multiplied by 2):");
                    foreach (var item in items) Console.WriteLine($"ID: {item.Id}, Value: {item.Value}\n");

                    Console.WriteLine("--- Topic: String Marshaling (StringToHGlobalAnsi) ---");
                    bridge.PrintStringWithHGlobal("Hello native world through char* HGlobal!");
                    Console.WriteLine();

                    Console.WriteLine("--- Topic: Callback Marshaling ---");
                    ProgressDelegate callback = (percentage) => 
                    {
                        Console.WriteLine($"[Managed callback handler] Progress updated: {percentage}%");
                    };
                    bridge.InvokeNativeWithCallback(callback);
                    Console.WriteLine();

                    Console.WriteLine("--- Topic: interior_ptr ---");
                    bridge.IncrementItems(items);
                    Console.WriteLine("After interior_ptr Increment (Added 1.0):");
                    foreach (var item in items) Console.WriteLine($"ID: {item.Id}, Value: {item.Value}\n");

                    Console.WriteLine("--- Topic: gcroot in Unmanaged memory ---");
                    ProgressDelegate gcRootCallback = (val) => Console.WriteLine($"[Managed callback handler] Received from gcroot UnmanagedObserver: {val}");
                    bridge.DemonstrateGcRoot(gcRootCallback);
                    Console.WriteLine();

                    Console.WriteLine("--- Topic: Exception Boundaries ---");
                    try 
                    {
                        bridge.TriggerException();
                    }
                    catch (InvalidOperationException ex)
                    {
                        Console.WriteLine($"[Managed catch block] Caught mapped exception safely: {ex.Message}");
                    }

                    // ========== ADVANCED SCENARIOS DEMONSTRATIONS ==========

                    Console.WriteLine("\n=============== ADVANCED SCENARIOS ===============\n");

                    // Advanced 1: Complex Struct Marshaling with Nested Types
                    Console.WriteLine("--- Advanced 1: Complex Nested Struct Marshaling ---");
                    var person = new ManagedPerson
                    {
                        Id = 101,
                        Name = "John Doe",
                        Address = new ManagedAddress
                        {
                            City = "New York",
                            Country = "USA",
                            ZipCode = 10001
                        },
                        Salary = 75000.0
                    };
                    Console.WriteLine($"Before: {person.Name}, Salary: ${person.Salary:F2}, City: {person.Address.City}");
                    bridge.ProcessPerson(ref person, 5000.0);
                    Console.WriteLine($"After bonus: {person.Name}, New Salary: ${person.Salary:F2}\n");

                    // Advanced 2: Collection Marshaling - Filter items
                    Console.WriteLine("--- Advanced 2: Collection Filtering (Vector Marshaling) ---");
                    var manyItems = new ManagedItem[]
                    {
                        new ManagedItem { Id = 1, Value = 5.0 },
                        new ManagedItem { Id = 2, Value = 15.0 },
                        new ManagedItem { Id = 3, Value = 25.0 },
                        new ManagedItem { Id = 4, Value = 8.0 },
                        new ManagedItem { Id = 5, Value = 30.0 }
                    };
                    Console.WriteLine("Original Items:");
                    foreach (var item in manyItems) Console.WriteLine($"  ID: {item.Id}, Value: {item.Value}");

                    var filtered = bridge.FilterItemsByValue(manyItems, 10.0);
                    Console.WriteLine("Filtered Items (Value > 10.0):");
                    foreach (var item in filtered) Console.WriteLine($"  ID: {item.Id}, Value: {item.Value}");
                    Console.WriteLine();

                    // Advanced 3: Collection Marshaling - Dictionary from map
                    Console.WriteLine("--- Advanced 3: Dictionary Creation (std::map Marshaling) ---");
                    var index = bridge.BuildItemIndex(manyItems);
                    Console.WriteLine("Item Index Dictionary:");
                    foreach (var kvp in index)
                    {
                        Console.WriteLine($"  ID: {kvp.Key}, Value: {kvp.Value}");
                    }
                    Console.WriteLine();

                    // Advanced 4: Performance Measurement
                    Console.WriteLine("--- Advanced 4: Performance Measurement with Callback ---");
                    PerformanceDelegate perfCallback = (operation, milliseconds) =>
                    {
                        Console.WriteLine($"[Performance] {operation}: {milliseconds:F2}ms");
                    };
                    bridge.MeasurePerformance(perfCallback);
                    Console.WriteLine();

                    // Advanced 5: Complex Workflow with Multiple Callbacks
                    Console.WriteLine("--- Advanced 5: Complex Workflow (Multiple Callbacks) ---");
                    ProgressDelegate workflowProgress = (percent) => 
                        Console.WriteLine($"  Workflow Progress: {percent}%");
                    PerformanceDelegate workflowPerf = (op, ms) => 
                        Console.WriteLine($"  {op} completed in {ms:F2}ms");
                    bridge.ExecuteComplexWorkflow(workflowProgress, workflowPerf);
                    Console.WriteLine();

                    // Advanced 6: Exception Handling - Multiple exception types
                    Console.WriteLine("--- Advanced 6: Exception Handling (Multiple Exception Types) ---");
                    int[] testIds = { 1, -1, 0, 1001 };
                    foreach (int id in testIds)
                    {
                        try
                        {
                            bridge.PerformRiskyOperation(id);
                            Console.WriteLine($"  Operation {id}: Success");
                        }
                        catch (ArgumentException ex)
                        {
                            Console.WriteLine($"  Operation {id}: Caught ArgumentException - {ex.Message}");
                        }
                        catch (OverflowException ex)
                        {
                            Console.WriteLine($"  Operation {id}: Caught OverflowException - {ex.Message}");
                        }
                    }
                    Console.WriteLine();

                    // Advanced 7: Batch Processing Statistics
                    Console.WriteLine("--- Advanced 7: Batch Processing Statistics ---");
                    var stats = bridge.GetProcessingStats(manyItems);
                    Console.WriteLine($"Processing Statistics:");
                    Console.WriteLine($"  Items Processed: {stats.ItemsProcessed}");
                    Console.WriteLine($"  Total Value: {stats.TotalValue:F2}");
                    Console.WriteLine($"  Average Value: {stats.AverageValue:F2}\n");

                    // Advanced 8: String Transformation
                    Console.WriteLine("--- Advanced 8: String Transformation with Error Handling ---");
                    string testStr = "Hello Interop World";
                    string upper = bridge.TransformString(testStr, true);
                    string lower = bridge.TransformString(testStr, false);
                    Console.WriteLine($"Original: {testStr}");
                    Console.WriteLine($"Uppercase: {upper}");
                    Console.WriteLine($"Lowercase: {lower}\n");

                    // Advanced 9: Large Dataset Analysis
                    Console.WriteLine("--- Advanced 9: Large Dataset Analysis ---");
                    var analysis = bridge.AnalyzeLargeDataset(manyItems);
                    Console.WriteLine("Dataset Analysis (Sum, Min, Max, Average):");
                    Console.WriteLine($"  Sum: {analysis[0]:F2}");
                    Console.WriteLine($"  Min: {analysis[1]:F2}");
                    Console.WriteLine($"  Max: {analysis[2]:F2}");
                    Console.WriteLine($"  Average: {analysis[3]:F2}\n");

                    // Advanced 10: Memory Lifetime Management
                    Console.WriteLine("--- Advanced 10: Memory Lifetime Management (Dynamic Allocation) ---");
                    Console.WriteLine("Allocating native data container...");
                    IntPtr container = (IntPtr)bridge.AllocateDataContainer(5);

                    var data = bridge.ReadDataContainer((void*)container);
                    Console.WriteLine("Data from native container:");
                    for (int i = 0; i < data.Length; i++)
                    {
                        Console.WriteLine($"  data[{i}] = {data[i]:F2}");
                    }

                    bridge.DeallocateDataContainer((void*)container);
                    Console.WriteLine("Native container deallocated.\n");

                    Console.WriteLine("=============== END ADVANCED SCENARIOS ===============");
                }
            }
            catch (Exception ex)
            {
                Console.WriteLine($"Fatal error: {ex}");
            }
        }
    }
}