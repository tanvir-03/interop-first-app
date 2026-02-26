using System;
using ManagedWrapper;

namespace TestApp
{
    class Program
    {
        static void Main(string[] args)
        {
            // The using statement automatically calls the wrapper's destructor (~InteropBridge)
            using (var bridge = new InteropBridge())
            {
                // Test 1: Strings
                string original = "Hello World";
                string reversed = bridge.ReverseString(original);
                Console.WriteLine($"Original: {original}, Reversed: {reversed}");

                // Test 2: Arrays and Structs
                var items = new ManagedItem[]
                {
                    new ManagedItem { Id = 1, Value = 10.5 },
                    new ManagedItem { Id = 2, Value = 20.0 }
                };

                Console.WriteLine("Before Processing:");
                foreach (var item in items) Console.WriteLine($"ID: {item.Id}, Value: {item.Value}");

                // Call native method through the bridge
                bridge.ProcessItems(items, 2.0);

                Console.WriteLine("\nAfter Processing (Multiplied by 2):");
                foreach (var item in items) Console.WriteLine($"ID: {item.Id}, Value: {item.Value}");
            }
            Console.ReadLine();
        }
    }
}