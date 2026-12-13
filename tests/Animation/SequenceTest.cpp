// Tests for the keyframe sequences (SequenceTemplate) and the evals that play them (EvalSequenceTemplate).
// Not covered: EvalRangedSequenceTemplate; UpdateValue reads source2 only for a time index it never uses,
// so the intended behavior is unknown.
//
// Test cases state the intended behavior. A case marked doctest::should_fail
// documents a known bug: it is expected to fail until the bug is fixed, and then
// the marker must be removed (doctest reports a should_fail case that passes).
#include <Bibim/Config.h>
#include <Bibim/AssetStreamReader.h>
#include <Bibim/ComponentStreamReader.h>
#include <Bibim/GameAsset.h>
#include <Bibim/EvalContext.h>
#include <Bibim/EvalSequences.h>
#include <Bibim/Sequences.h>
#include <doctest.h>

using namespace Bibim;

namespace
{
    // Keyframes (value, duration): (0, 1), (10, 2), (20, 0); start times 0, 1 and 3.
    FloatSequence* MakeSequence()
    {
        FloatSequence* sequence = new FloatSequence();
        sequence->AddKeyframe(FloatKeyframe(0.0f, 1.0f));
        sequence->AddKeyframe(FloatKeyframe(10.0f, 2.0f));
        sequence->AddKeyframe(FloatKeyframe(20.0f, 0.0f));
        return sequence;
    }
}

TEST_CASE("SequenceTemplate places keyframes one after another")
{
    SharedPointer<FloatSequence> sequence = MakeSequence();
    REQUIRE(sequence->GetNumberOfKeyframes() == 3);
    CHECK(sequence->GetDuration() == 3.0f);
    CHECK(sequence->GetKeyframe(0).StartTime == 0.0f);
    CHECK(sequence->GetKeyframe(1).StartTime == 1.0f);
    CHECK(sequence->GetKeyframe(2).StartTime == 3.0f);
    CHECK(sequence->GetKeyframe(1).Value == 10.0f);

    sequence->AddKeyframe(FloatKeyframe(30.0f, -1.0f));
    CHECK(sequence->GetNumberOfKeyframes() == 3);
}

TEST_CASE("SequenceTemplate finds the keyframe playing at a time")
{
    SharedPointer<FloatSequence> sequence = MakeSequence();
    CHECK(sequence->GetKeyframeIndex(-1.0f) == 0);
    CHECK(sequence->GetKeyframeIndex(0.5f) == 0);
    CHECK(sequence->GetKeyframeIndex(1.0f) == 1);
    CHECK(sequence->GetKeyframeIndex(2.9f) == 1);
    CHECK(sequence->GetKeyframeIndex(2.9f, 2) == 1);
    CHECK(sequence->GetKeyframeIndex(5.0f) == 2);
    CHECK(sequence->GetKeyframe(1.5f).Value == 10.0f);

    SharedPointer<FloatSequence> empty = new FloatSequence();
    CHECK(empty->GetKeyframeIndex(1.0f) == -1);
    CHECK(empty->GetKeyframe(1.0f).Value == 0.0f);
    CHECK(empty->GetDuration() == 0.0f);
}

TEST_CASE("SequenceTemplate inserts, replaces and removes keyframes")
{
    SharedPointer<FloatSequence> sequence = MakeSequence();

    sequence->InsertKeyframe(1, FloatKeyframe(5.0f, 1.0f));
    REQUIRE(sequence->GetNumberOfKeyframes() == 4);
    CHECK(sequence->GetKeyframe(1).Value == 5.0f);
    CHECK(sequence->GetKeyframe(2).StartTime == 2.0f);

    sequence->SetKeyframe(1, FloatKeyframe(6.0f, 0.5f));
    CHECK(sequence->GetKeyframe(1).Value == 6.0f);
    CHECK(sequence->GetKeyframe(2).StartTime == 1.5f);
    CHECK(sequence->GetDuration() == 3.5f);

    sequence->RemoveKeyframe(0);
    CHECK(sequence->GetNumberOfKeyframes() == 3);
    CHECK(sequence->GetKeyframe(0).Value == 6.0f);
    sequence->RemoveKeyframe(7);
    CHECK(sequence->GetNumberOfKeyframes() == 3);

    sequence->RemoveAllKeyframes();
    CHECK(sequence->GetNumberOfKeyframes() == 0);
    CHECK(sequence->GetDuration() == 0.0f);
}

TEST_CASE("SequenceTemplate updates its duration when keyframes are added, inserted or removed")
{
    SharedPointer<FloatSequence> sequence = MakeSequence();
    REQUIRE(sequence->GetDuration() == 3.0f);

    sequence->AddKeyframe(FloatKeyframe(30.0f, 2.0f));
    CHECK(sequence->GetDuration() == 5.0f);

    sequence->RemoveKeyframe(0);
    CHECK(sequence->GetDuration() == 4.0f);

    sequence->InsertKeyframe(0, FloatKeyframe(40.0f, 1.5f));
    CHECK(sequence->GetDuration() == 5.5f);
}

TEST_CASE("EvalSequenceTemplate interpolates between the keyframes at its time")
{
    EvalContext context;
    SharedPointer<EvalFloatSequence> eval = new EvalFloatSequence();
    CHECK(eval->Evaluate(context) == 0.0f);

    eval->SetSource(MakeSequence());
    eval->Update(0.5f, 1);
    CHECK(eval->GetTime() == 0.5f);
    CHECK(eval->Evaluate(context) == 5.0f);

    eval->Update(1.0f, 2);
    CHECK(eval->Evaluate(context) == 12.5f);

    eval->Update(1.0f, 2);
    CHECK(eval->GetTime() == 1.5f);

    eval->Update(2.0f, 3);
    CHECK(eval->Evaluate(context) == 20.0f);

    eval->Reset();
    CHECK(eval->GetTime() == 0.0f);
    CHECK(eval->Evaluate(context) == 0.0f);
}

TEST_CASE("A looped EvalSequenceTemplate starts over after the sequence's duration")
{
    EvalContext context;
    SharedPointer<EvalFloatSequence> eval = new EvalFloatSequence();
    eval->SetSource(MakeSequence());
    eval->SetLooped(true);
    CHECK(eval->GetLooped());

    eval->Update(3.5f, 1);
    CHECK(eval->Evaluate(context) == 5.0f);
}

TEST_CASE("EvalSequenceTemplate plays at its velocity" * doctest::should_fail())
{
    // Update adds dt to the time without multiplying it by the velocity.
    EvalContext context;
    SharedPointer<EvalFloatSequence> eval = new EvalFloatSequence();
    eval->SetSource(MakeSequence());
    eval->SetVelocity(2.0f);
    CHECK(eval->GetVelocity() == 2.0f);

    eval->Update(0.25f, 1);
    CHECK(eval->Evaluate(context) == 5.0f);
}
