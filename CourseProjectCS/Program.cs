using System;
using System.Text;

namespace Chess
{
    internal class Program
    {
        static void Main(string[] args)
        {
            Console.OutputEncoding = Encoding.UTF8;

            var game = new Game();
            game.Setup();
            game.Run();
        }
    }
}