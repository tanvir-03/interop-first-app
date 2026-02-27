using System;
using ManagedWrapper;

namespace TestApp
{
    class Program
    {
        static void Main(string[] args)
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
                }
            }
            catch (Exception ex)
            {
                Console.WriteLine($"Fatal error: {ex}");
            }
        }
    }
}