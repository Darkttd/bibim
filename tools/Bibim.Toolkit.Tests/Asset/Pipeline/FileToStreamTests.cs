using System.IO;
using System.Linq;
using Bibim.Asset;
using Bibim.Asset.Pipeline;
using Bibim.Asset.Pipeline.Recipes;
using NUnit.Framework;

namespace Bibim.Tests.Asset.Pipeline
{
    /// <summary>
    /// FileToStream finds its input files ignoring case, as Windows does. Before this, Linux failed to
    /// cook Maple's "cg_renian_maple.JPG", which the built-in recipes look up as "$(AssetName).jpg".
    /// </summary>
    [TestFixture]
    public class FileToStreamTests
    {
        [Test]
        public void FindsAnInputInAnotherCase()
        {
            using (var directory = new TemporaryDirectory())
            {
                Directory.CreateDirectory(directory.Combine("Asset"));
                string file = directory.Combine("Asset", "Title.JPG");
                File.WriteAllText(file, "title");

                CookingContext context = CreateContext(directory);
                using (Stream stream = new FileToStream("$(AssetName).png", "$(AssetName).jpg").Cook(context))
                {
                    Assert.That(stream, Is.Not.Null);
                    Assert.That(new StreamReader(stream).ReadToEnd(), Is.EqualTo("title"));
                }

                // The dependency is the real file, so that hot reload watches the right name on Linux.
                Assert.That(context.Dependencies, Has.Count.EqualTo(1));
                Assert.That(File.ReadAllText(context.Dependencies.First()), Is.EqualTo("title"));
            }
        }

        [Test]
        public void TriesTheInputsInOrder()
        {
            using (var directory = new TemporaryDirectory())
            {
                Directory.CreateDirectory(directory.Combine("Asset"));
                File.WriteAllText(directory.Combine("Asset", "Title.PNG"), "png");
                File.WriteAllText(directory.Combine("Asset", "Title.jpg"), "jpg");

                using (Stream stream = new FileToStream("$(AssetName).png", "$(AssetName).jpg").Cook(CreateContext(directory)))
                    Assert.That(new StreamReader(stream).ReadToEnd(), Is.EqualTo("png"));
            }
        }

        [Test]
        public void ReturnsNullWithoutAnInput()
        {
            using (var directory = new TemporaryDirectory())
            {
                Directory.CreateDirectory(directory.Combine("Asset"));

                Assert.That(new FileToStream("$(AssetName).png").Cook(CreateContext(directory)), Is.Null);
            }
        }

        private static CookingContext CreateContext(TemporaryDirectory directory)
        {
            var kitchen = new GameAssetKitchen(new GameAssetStorage());
            var context = new CookingContext(kitchen, directory.Path, "Asset/Title.asset", null);
            context.SetVariable("AssetName", "Title");
            return context;
        }
    }
}
