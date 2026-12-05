using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Text;

namespace Bibim.Asset.Pipeline.Recipes
{
    public sealed class CompileLuaScript : CookingNode<StreamingGameAsset>
    {
        private const string CompilerHint =
            "luac52 was not found. Run the tool from bin/; on Linux and other non-Windows systems, " +
            "build bin/Plugin/luac52 with tools/build-luac32.sh.";

        #region Properties
        public string Input
        {
            get;
            set;
        }
        #endregion

        #region Constructors
        public CompileLuaScript()
        {
        }

        public CompileLuaScript(string input)
        {
            this.Input = input ?? string.Empty;
        }
        #endregion

        public sealed override StreamingGameAsset Cook(CookingContext context)
        {
            string assetPath = Path.Combine(context.Directory, context.ExpandVariables(Input));
            string input = Path.Combine(context.BaseDirectory, assetPath);
            if (File.Exists(input) == false)
                throw new FileNotFoundException(string.Empty, input);

            context.AddDependency(input);

            string compiler = GetCompilerPath();
            if (File.Exists(compiler) == false)
                throw new FileNotFoundException(CompilerHint, Path.GetFullPath(compiler));

            string output = Path.GetTempFileName();
            byte[] byteCode;
            try
            {
                byteCode = Utility.ConvertUsingExternalTool(
                    path: compiler,
                    args: string.Format("-o \"{1}\" \"{0}\"", input, output),
                    output: output);
            }
            finally
            {
                File.Delete(output);
            }
            var textCode = Encoding.UTF8.GetBytes(File.ReadAllText(input) + "\n");
            for (int i = 0; i < textCode.Length; i++)
                textCode[i] ^= 0xA8;

            using (var stream = new MemoryStream(byteCode.Length + textCode.Length + 16))
            using (var writer = new BinaryWriter(stream))
            {
                writer.Write(byteCode.Length);
                writer.Write(textCode.Length);
                writer.Write(byteCode);
                writer.Write(textCode);

                var buffer = new byte[stream.Length];
                Buffer.BlockCopy(stream.GetBuffer(), 0, buffer, 0, buffer.Length);
                return new StreamingGameAsset(buffer);
            }
        }

        /// <summary>
        /// The Lua 5.2 compiler, relative to the working directory like the plugins: the prebuilt
        /// luac52.exe on Windows, and on other systems a 32-bit luac built by tools/build-luac32.sh.
        /// </summary>
        public static string GetCompilerPath()
        {
            bool windows = Environment.OSVersion.Platform != PlatformID.Unix &&
                           Environment.OSVersion.Platform != PlatformID.MacOSX;
            return Path.Combine("Plugin", windows ? "luac52.exe" : "luac52");
        }
    }
}
