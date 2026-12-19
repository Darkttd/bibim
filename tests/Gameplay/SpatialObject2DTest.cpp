// Tests for SpatialObject2D.
//
// Test cases state the intended behavior. A case marked doctest::should_fail
// documents a known bug: it is expected to fail until the bug is fixed, and then
// the marker must be removed (doctest reports a should_fail case that passes).
#include <Bibim/Config.h>
#include <Bibim/BinaryWriter.h>
#include <Bibim/ComponentStreamReader.h>
#include <Bibim/MemoryStream.h>
#include <Bibim/SpatialObject2D.h>
#include <doctest.h>

using namespace Bibim;

namespace
{
    class TestSpatialObject : public SpatialObject2D
    {
        public:
            TestSpatialObject()
                : positionSets(0)
            {
            }

            using SpatialObject2D::OnRead;

            virtual void SetPosition(Vector2 value)
            {
                positionSets++;
                SpatialObject2D::SetPosition(value);
            }

            int GetPositionSets() const
            {
                return positionSets;
            }

        private:
            int positionSets;
    };
}

TEST_CASE("SpatialObject2D starts at the origin, unrotated, unscaled and facing +Y")
{
    SpatialObject2DPtr o = new SpatialObject2D();
    CHECK(o->GetPosition() == Vector2::Zero);
    CHECK(o->GetRotation() == 0.0f);
    CHECK(o->GetScale() == 1.0f);
    CHECK(o->GetDirection() == Vector2::UnitY);
}

TEST_CASE("SpatialObject2D stores position, rotation and scale")
{
    SpatialObject2DPtr o = new SpatialObject2D();
    o->SetPosition(Vector2(3.0f, -4.0f));
    o->SetRotation(1.5f);
    o->SetScale(2.0f);
    CHECK(o->GetPosition() == Vector2(3.0f, -4.0f));
    CHECK(o->GetRotation() == 1.5f);
    CHECK(o->GetScale() == 2.0f);
}

TEST_CASE("SpatialObject2D::SetPositionXY goes through the virtual SetPosition")
{
    SharedPointer<TestSpatialObject> o = new TestSpatialObject();
    o->SetPositionXY(5.0f, 6.0f);
    CHECK(o->GetPositionSets() == 1);
    CHECK(o->GetPosition() == Vector2(5.0f, 6.0f));
}

TEST_CASE("SpatialObject2D::SetDirection keeps a unit vector")
{
    SpatialObject2DPtr o = new SpatialObject2D();

    o->SetDirection(Vector2::UnitX);
    CHECK(o->GetDirection() == Vector2::UnitX);

    o->SetDirection(Vector2(3.0f, -4.0f));
    CHECK(o->GetDirection().X == doctest::Approx(0.6f));
    CHECK(o->GetDirection().Y == doctest::Approx(-0.8f));

    o->SetDirection(Vector2::Zero);
    CHECK(o->GetDirection() == Vector2::UnitY);
}

TEST_CASE("SpatialObject2D::Clone copies position, rotation, scale and direction")
{
    SpatialObject2DPtr o = new SpatialObject2D();
    o->SetPosition(Vector2(1.0f, 2.0f));
    o->SetRotation(0.5f);
    o->SetScale(3.0f);
    o->SetDirection(Vector2::UnitX);

    SpatialObject2DPtr clone = o->Clone();
    REQUIRE(clone != nullptr);
    CHECK(clone != o);
    CHECK(clone->GetPosition() == Vector2(1.0f, 2.0f));
    CHECK(clone->GetRotation() == 0.5f);
    CHECK(clone->GetScale() == 3.0f);
    CHECK(clone->GetDirection() == Vector2::UnitX);
}

TEST_CASE("SpatialObject2D reads position, rotation, scale and direction in that order")
{
    MemoryStreamPtr stream = MemoryStream::NewWritableStream(64, true);
    BinaryWriter writer(stream);
    writer.Write(Vector2(7.0f, 8.0f));
    writer.Write(0.25f);
    writer.Write(4.0f);
    writer.Write(Vector2(-1.0f, 0.0f));
    stream->Seek(0, Stream::FromBegin);

    SharedPointer<TestSpatialObject> o = new TestSpatialObject();
    ComponentStreamReader reader(stream, nullptr);
    o->OnRead(reader);
    CHECK(o->GetPosition() == Vector2(7.0f, 8.0f));
    CHECK(o->GetRotation() == 0.25f);
    CHECK(o->GetScale() == 4.0f);
    CHECK(o->GetDirection() == Vector2(-1.0f, 0.0f));
}
