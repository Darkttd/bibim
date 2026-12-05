using System.IO;
using Bibim.IO;
using NUnit.Framework;

namespace Bibim.Tests.IO
{
    [TestFixture]
    public class PathUtilityTests
    {
        [TestCase(@"gen\titleUI_TEXTURE0", "gen/titleUI_TEXTURE0")]
        [TestCase(@"Asset\UI\gen/titleUI", "Asset/UI/gen/titleUI")]
        [TestCase(@"C:\Game\Asset\UI\titleUI.asset", "C:/Game/Asset/UI/titleUI.asset")]
        [TestCase("Asset/UI/titleUI", "Asset/UI/titleUI")]
        [TestCase("titleUI", "titleUI")]
        public void NormalizeReplacesBackslashesWithSlashes(string path, string expected)
        {
            Assert.That(PathUtility.Normalize(path), Is.EqualTo(expected));
        }

        [Test]
        public void NormalizeKeepsNullAndEmpty()
        {
            Assert.That(PathUtility.Normalize(null), Is.Null);
            Assert.That(PathUtility.Normalize(string.Empty), Is.Empty);
        }
        [Test]
        public void FindFileIgnoreCaseReturnsAnExactMatchAsIs()
        {
            using (var directory = new TemporaryDirectory())
            {
                string file = directory.Combine("Title.JPG");
                File.WriteAllText(file, "title");

                Assert.That(PathUtility.FindFileIgnoreCase(file), Is.EqualTo(file));
            }
        }

        [Test]
        public void FindFileIgnoreCaseFindsAFileNameInAnotherCase()
        {
            // Maple's "cg_renian_maple.JPG", looked up as "$(AssetName).jpg".
            using (var directory = new TemporaryDirectory())
            {
                string file = directory.Combine("Title.JPG");
                File.WriteAllText(file, "title");

                string result = PathUtility.FindFileIgnoreCase(directory.Combine("Title.jpg"));
                Assert.That(result, Is.Not.Null);
                Assert.That(File.ReadAllText(result), Is.EqualTo("title"));
                if (IsCaseSensitive(directory))
                    Assert.That(result, Is.EqualTo(file));
            }
        }

        [Test]
        public void FindFileIgnoreCaseFindsDirectoryNamesInAnotherCase()
        {
            using (var directory = new TemporaryDirectory())
            {
                Directory.CreateDirectory(directory.Combine("Sprites", "Gen"));
                string file = directory.Combine("Sprites", "Gen", "Red.png");
                File.WriteAllText(file, "red");

                string result = PathUtility.FindFileIgnoreCase(directory.Combine("sprites", "GEN", "red.PNG"));
                Assert.That(result, Is.Not.Null);
                Assert.That(File.ReadAllText(result), Is.EqualTo("red"));
                if (IsCaseSensitive(directory))
                    Assert.That(result, Is.EqualTo(file));
            }
        }

        [Test]
        public void FindFileIgnoreCaseReturnsNullForAMissingFile()
        {
            using (var directory = new TemporaryDirectory())
            {
                Directory.CreateDirectory(directory.Combine("Sprites"));
                File.WriteAllText(directory.Combine("Sprites", "Red.png"), "red");

                Assert.That(PathUtility.FindFileIgnoreCase(directory.Combine("Sprites", "Blue.png")), Is.Null);
                Assert.That(PathUtility.FindFileIgnoreCase(directory.Combine("Other", "Red.png")), Is.Null);
                Assert.That(PathUtility.FindFileIgnoreCase(directory.Combine("Sprites")), Is.Null,
                            "a directory is not a file");
                Assert.That(PathUtility.FindFileIgnoreCase(null), Is.Null);
                Assert.That(PathUtility.FindFileIgnoreCase(string.Empty), Is.Null);
            }
        }

        [Test]
        public void FindFileIgnoreCasePrefersAnExactMatchAndRejectsAmbiguousOnes()
        {
            using (var directory = new TemporaryDirectory())
            {
                Assume.That(IsCaseSensitive(directory), "needs a case-sensitive file system");
                File.WriteAllText(directory.Combine("Title.JPG"), "upper");
                File.WriteAllText(directory.Combine("Title.Jpg"), "mixed");

                Assert.That(PathUtility.FindFileIgnoreCase(directory.Combine("Title.Jpg")),
                            Is.EqualTo(directory.Combine("Title.Jpg")));
                Assert.That(PathUtility.FindFileIgnoreCase(directory.Combine("Title.jpg")), Is.Null);
            }
        }

        private static bool IsCaseSensitive(TemporaryDirectory directory)
        {
            string probe = directory.Combine("case-probe");
            File.WriteAllText(probe, string.Empty);
            try
            {
                return !File.Exists(directory.Combine("CASE-PROBE"));
            }
            finally
            {
                File.Delete(probe);
            }
        }
    }
}
