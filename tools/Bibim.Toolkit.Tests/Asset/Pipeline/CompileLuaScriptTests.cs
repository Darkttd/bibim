using System;
using System.IO;
using System.Linq;
using System.Text;
using Bibim.Asset;
using Bibim.Asset.Pipeline;
using Bibim.Asset.Pipeline.Recipes;
using NUnit.Framework;

namespace Bibim.Tests.Asset.Pipeline
{
    /// <summary>
    /// A cooked script is [bytecode size][text size][32-bit Lua 5.2 bytecode][text XOR 0xA8].
    /// Windows runs the prebuilt Plugin\luac52.exe; other systems run Plugin/luac52, built by
    /// tools/build-luac32.sh. The tests change the working directory to bin/, so they must not run in
    /// parallel with other tests.
    /// </summary>
    [TestFixture]
    [NonParallelizable]
    public class CompileLuaScriptTests
    {
        // Lua 5.2 header: signature, version 5.2, official format, little endian, then the sizes of
        // int, size_t, Instruction and lua_Number, and 0 for a floating-point lua_Number.
        private static readonly byte[] Header32 = { 0x1B, 0x4C, 0x75, 0x61, 0x52, 0x00, 0x01, 0x04, 0x04, 0x04, 0x08, 0x00 };

        [Test]
        public void CompilesTo32BitBytecodeAndKeepsTheText()
        {
            // Ends with "end" and no newline, like Maple's Animation.lua.
            const string source = "local x = 1\nif x then x = 2 end";

            using (var directory = new TemporaryDirectory())
            using (new WorkingDirectory(FindBinDirectory()))
            {
                RequireCompiler();
                Directory.CreateDirectory(directory.Combine("Asset"));
                File.WriteAllText(directory.Combine("Asset", "Game.lua"), source);

                var kitchen = new GameAssetKitchen(new GameAssetStorage());
                var context = new CookingContext(kitchen, directory.Path, "Asset/Game.asset", null);
                StreamingGameAsset asset = new CompileLuaScript("Game.lua").Cook(context);

                using (var reader = new BinaryReader(new MemoryStream(asset.Data)))
                {
                    int byteCodeSize = reader.ReadInt32();
                    int textSize = reader.ReadInt32();
                    byte[] byteCode = reader.ReadBytes(byteCodeSize);
                    byte[] text = reader.ReadBytes(textSize).Select(b => (byte)(b ^ 0xA8)).ToArray();

                    Assert.That(byteCode.Take(Header32.Length), Is.EqualTo(Header32), "not 32-bit Lua 5.2 bytecode");
                    Assert.That(Encoding.UTF8.GetString(text), Is.EqualTo(source + "\n"));
                    Assert.That(reader.BaseStream.Position, Is.EqualTo(asset.Data.Length));
                }
            }
        }

        [Test]
        public void ReportsASyntaxError()
        {
            using (var directory = new TemporaryDirectory())
            using (new WorkingDirectory(FindBinDirectory()))
            {
                RequireCompiler();
                Directory.CreateDirectory(directory.Combine("Asset"));
                File.WriteAllText(directory.Combine("Asset", "Broken.lua"), "if then");

                var kitchen = new GameAssetKitchen(new GameAssetStorage());
                var context = new CookingContext(kitchen, directory.Path, "Asset/Broken.asset", null);

                Assert.Throws<InvalidDataException>(() => new CompileLuaScript("Broken.lua").Cook(context));
            }
        }

        private static void RequireCompiler()
        {
            if (File.Exists(CompileLuaScript.GetCompilerPath()))
                return;

            const string message = "bin/Plugin/luac52 is missing; build it with tools/build-luac32.sh";
            if (Environment.GetEnvironmentVariable("CI") == "true")
                Assert.Fail(message);
            else
                Assert.Ignore(message);
        }

        // The tools run from bin/ (see README.md), and the test assembly is in
        // tools/Bibim.Toolkit.Tests/bin/<platform>/<configuration>/.
        private static string FindBinDirectory()
        {
            string root = Path.GetFullPath(Path.Combine(TestContext.CurrentContext.TestDirectory, "..", "..", "..", "..", ".."));
            return Path.Combine(root, "bin");
        }

        private sealed class WorkingDirectory : IDisposable
        {
            private readonly string previous;

            public WorkingDirectory(string path)
            {
                previous = Environment.CurrentDirectory;
                Environment.CurrentDirectory = path;
            }

            public void Dispose()
            {
                Environment.CurrentDirectory = previous;
            }
        }
    }
}
