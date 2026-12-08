// Tests for the easing curve components: the standard curves, the elastic curves and OscillationCurve.
// The Ease functions they call are tested in EaseTest.cpp.
//
// Test cases state the intended behavior. A case marked doctest::should_fail
// documents a known bug: it is expected to fail until the bug is fixed, and then
// the marker must be removed (doctest reports a should_fail case that passes).
#include <Bibim/Config.h>
#include <Bibim/EasingCurves.h>
#include <Bibim/ElasticEasingCurves.h>
#include <Bibim/Math.h>
#include <Bibim/OscillationCurve.h>
#include <doctest.h>

using namespace Bibim;

namespace
{
    doctest::Approx Near(float value)
    {
        return doctest::Approx(value).epsilon(1e-5);
    }

    const float Samples[] = { 0.0f, 0.1f, 0.25f, 0.5f, 0.75f, 0.9f, 1.0f };

    template <typename TCurve>
    void CheckCurve(float (*expected)(float))
    {
        for (float t : Samples)
        {
            CAPTURE(t);
            CHECK(TCurve::Instance->Ease(t) == Near(expected(t)));
        }
    }
}

TEST_CASE("Each standard easing curve eases with its Ease function")
{
    CheckCurve<LinearCurve>(Ease::Linear);
    CheckCurve<EaseInQuadraticCurve>(Ease::InQuadratic);
    CheckCurve<EaseOutQuadraticCurve>(Ease::OutQuadratic);
    CheckCurve<EaseInOutQuadraticCurve>(Ease::InOutQuadratic);
    CheckCurve<EaseInCubicCurve>(Ease::InCubic);
    CheckCurve<EaseOutCubicCurve>(Ease::OutCubic);
    CheckCurve<EaseInOutCubicCurve>(Ease::InOutCubic);
    CheckCurve<EaseInQuarticCurve>(Ease::InQuartic);
    CheckCurve<EaseOutQuarticCurve>(Ease::OutQuartic);
    CheckCurve<EaseInOutQuarticCurve>(Ease::InOutQuartic);
    CheckCurve<EaseInQuinticCurve>(Ease::InQuintic);
    CheckCurve<EaseOutQuinticCurve>(Ease::OutQuintic);
    CheckCurve<EaseInOutQuinticCurve>(Ease::InOutQuintic);
    CheckCurve<EaseInSinusoidalCurve>(Ease::InSinusoidal);
    CheckCurve<EaseOutSinusoidalCurve>(Ease::OutSinusoidal);
    CheckCurve<EaseInOutSinusoidalCurve>(Ease::InOutSinusoidal);
    CheckCurve<EaseInExponentialCurve>(Ease::InExponential);
    CheckCurve<EaseOutExponentialCurve>(Ease::OutExponential);
    CheckCurve<EaseInOutExponentialCurve>(Ease::InOutExponential);
    CheckCurve<EaseInCircularCurve>(Ease::InCircular);
    CheckCurve<EaseOutCircularCurve>(Ease::OutCircular);
    CheckCurve<EaseInOutCircularCurve>(Ease::InOutCircular);
}

TEST_CASE("A standard easing curve is a singleton that clones to itself")
{
    EasingCurve* curve = EaseInCubicCurve::Instance;
    EasingCurvePtr clone = curve->Clone();
    CHECK(clone == curve);
}

TEST_CASE("Elastic easing curves ease with their amplitude and period")
{
    const float amplitude = 1.5f;
    const float period = 0.4f;
    EaseInElasticCurve in(amplitude, period);
    EaseOutElasticCurve out(amplitude, period);
    EaseInOutElasticCurve inOut(amplitude, period);

    for (float t : Samples)
    {
        CAPTURE(t);
        CHECK(in.Ease(t) == Near(Ease::InElastic(t, amplitude, period)));
        CHECK(out.Ease(t) == Near(Ease::OutElastic(t, amplitude, period)));
        CHECK(inOut.Ease(t) == Near(Ease::InOutElastic(t, amplitude, period)));
    }
}

TEST_CASE("Elastic easing curves start with amplitude and period 0 and take new ones")
{
    SharedPointer<EaseOutElasticCurve> curve = new EaseOutElasticCurve();
    CHECK(curve->GetAmplitude() == 0.0f);
    CHECK(curve->GetPeriod() == 0.0f);
    CHECK(curve->Ease(0.5f) == Near(Ease::OutElastic(0.5f, 0.0f, 0.0f)));

    curve->SetAmplitude(2.0f);
    curve->SetPeriod(0.5f);
    CHECK(curve->GetAmplitude() == 2.0f);
    CHECK(curve->GetPeriod() == 0.5f);
    CHECK(curve->Ease(0.5f) == Near(Ease::OutElastic(0.5f, 2.0f, 0.5f)));

    SharedPointer<EaseOutElasticCurve> clone = curve->Clone();
    CHECK(clone != curve);
    CHECK(clone->GetAmplitude() == 2.0f);
    CHECK(clone->GetPeriod() == 0.5f);
}

TEST_CASE("OscillationCurve oscillates around 0.5 at its frequency in each mode")
{
    const float t = 0.3f;
    const float strength = 2.0f;
    const float sine = Math::Sin(Math::Pi * 3.0f * t);

    OscillationCurve curve(OscillationCurve::Still, 3, strength);
    CHECK(curve.GetMode() == OscillationCurve::Still);
    CHECK(curve.GetFrequency() == 3);
    CHECK(curve.GetStrength() == strength);
    CHECK(curve.Ease(t) == Near(0.5f + 0.5f * sine));

    curve.SetMode(OscillationCurve::Crescendo);
    CHECK(curve.Ease(t) == Near(0.5f + 0.3f * Math::Exp(strength * t) * sine));

    curve.SetMode(OscillationCurve::Decrescendo);
    CHECK(curve.Ease(t) == Near(0.5f + 0.3f * Math::Exp(-strength * t) * sine));

    curve.SetMode(OscillationCurve::PitchAndRoll);
    CHECK(curve.Ease(t) == Near(0.5f + 0.3f * Math::Exp(0.5f * Math::Sin(strength * t)) * sine));
}

TEST_CASE("OscillationCurve starts still at frequency 4 and takes new settings")
{
    SharedPointer<OscillationCurve> curve = new OscillationCurve();
    CHECK(curve->GetMode() == OscillationCurve::Still);
    CHECK(curve->GetFrequency() == 4);
    CHECK(curve->GetStrength() == 0.0f);
    CHECK(curve->Ease(0.125f) == Near(0.5f + 0.5f * Math::Sin(Math::Pi * 4.0f * 0.125f)));

    curve->SetFrequency(2);
    curve->SetStrength(1.0f);
    curve->SetMode(OscillationCurve::Decrescendo);
    CHECK(curve->GetFrequency() == 2);
    CHECK(curve->Ease(0.25f) == Near(0.5f + 0.3f * Math::Exp(-0.25f) * Math::Sin(Math::Pi * 2.0f * 0.25f)));

    curve->SetFrequency(-3);
    CHECK(curve->GetFrequency() == 0);
    CHECK(curve->Ease(0.25f) == 0.5f);

    curve->SetFrequency(2);
    SharedPointer<OscillationCurve> clone = curve->Clone();
    CHECK(clone->GetMode() == OscillationCurve::Decrescendo);
    CHECK(clone->GetFrequency() == 2);
    CHECK(clone->GetStrength() == 1.0f);
    CHECK(clone->Ease(0.25f) == curve->Ease(0.25f));
}

TEST_CASE("OscillationCurve built with a negative frequency oscillates at frequency 0" * doctest::should_fail())
{
    // The constructor clamps the frequency it stores, but frequencyFloat uses the unclamped argument.
    OscillationCurve curve(OscillationCurve::Still, -3, 0.0f);
    CHECK(curve.GetFrequency() == 0);
    CHECK(curve.Ease(0.25f) == 0.5f);
}
