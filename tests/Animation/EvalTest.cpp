// Tests for the evals: constants, operators, interpolators, caches, variables, EvalUnitRandom and EvalTimeflow.
// Sequence evals are tested in SequenceTest.cpp.
//
// Test cases state the intended behavior. A case marked doctest::should_fail
// documents a known bug: it is expected to fail until the bug is fixed, and then
// the marker must be removed (doctest reports a should_fail case that passes).
#include <Bibim/Config.h>
#include <Bibim/AssetStreamReader.h>
#include <Bibim/ComponentStreamReader.h>
#include <Bibim/GameAsset.h>
#include <Bibim/AnyStorage.h>
#include <Bibim/EvalBinaryOperators.h>
#include <Bibim/EvalCaches.h>
#include <Bibim/EvalConstants.h>
#include <Bibim/EvalContext.h>
#include <Bibim/EvalInterpolators.h>
#include <Bibim/EvalSelectors.h>
#include <Bibim/EvalTimeflow.h>
#include <Bibim/EvalUnaryOperators.h>
#include <Bibim/EvalUnitRandom.h>
#include <Bibim/EvalVariables.h>
#include <Bibim/Timeline.h>
#include <doctest.h>

using namespace Bibim;

namespace
{
    // Counts Start, Stop, Reset and Evaluate calls, and evaluates to the Evaluate count.
    class CountingEval : public EvalFloat
    {
        BBComponentClass(CountingEval, EvalFloat, 'T', 'C', 'E', 'V');
        public:
            CountingEval()
                : Starts(0),
                  Stops(0),
                  Resets(0),
                  Evaluations(0)
            {
            }

            virtual void Start() { Starts++; }
            virtual void Stop() { Stops++; }
            virtual void Reset() { Resets++; }
            virtual float Evaluate(EvalContext& /*context*/) { return static_cast<float>(++Evaluations); }

            int Starts;
            int Stops;
            int Resets;
            int Evaluations;
    };

    BBImplementsComponent(CountingEval);

    void CountingEval::OnRead(ComponentStreamReader& reader)
    {
        Base::OnRead(reader);
    }

    void CountingEval::OnCopy(const GameComponent* original, CloningContext& context)
    {
        Base::OnCopy(original, context);
    }

    EvalFloat* Float(float value)
    {
        return new EvalFloatConstant(value);
    }

    EvalInt* Int(int value)
    {
        return new EvalIntConstant(value);
    }
}

TEST_CASE("Eval constants evaluate to their value")
{
    EvalContext context;
    SharedPointer<EvalFloatConstant> constant = new EvalFloatConstant(1.5f);
    CHECK(constant->Evaluate(context) == 1.5f);

    constant->SetValue(2.5f);
    CHECK(constant->GetValue() == 2.5f);
    CHECK(constant->Evaluate(context) == 2.5f);

    SharedPointer<EvalFloatConstant> clone = constant->Clone();
    CHECK(clone != constant);
    CHECK(clone->Evaluate(context) == 2.5f);

    SharedPointer<EvalVector2Constant> vector = new EvalVector2Constant(Vector2(1.0f, 2.0f));
    CHECK(vector->Evaluate(context) == Vector2(1.0f, 2.0f));
}

TEST_CASE("Eval unary operators apply to their operand")
{
    EvalContext context;
    CHECK(SharedPointer<EvalFloatNegation>(new EvalFloatNegation(Float(2.0f)))->Evaluate(context) == -2.0f);
    CHECK(SharedPointer<EvalIntNegation>(new EvalIntNegation(Int(3)))->Evaluate(context) == -3);
    CHECK(SharedPointer<EvalBoolNegation>(new EvalBoolNegation(new EvalBoolConstant(true)))->Evaluate(context)
          == false);
    CHECK(SharedPointer<EvalIntToFloatCast>(new EvalIntToFloatCast(Int(7)))->Evaluate(context) == 7.0f);
    CHECK(SharedPointer<EvalVector2Negation>(new EvalVector2Negation(new EvalVector2Constant(Vector2(1.0f, -2.0f))))
              ->Evaluate(context) == Vector2(-1.0f, 2.0f));

    SharedPointer<EvalFloatNegation> empty = new EvalFloatNegation();
    CHECK(empty->GetOperand() == nullptr);
    CHECK(empty->Evaluate(context) == 0.0f);
}

TEST_CASE("Eval binary operators apply to their operands")
{
    EvalContext context;
    CHECK(SharedPointer<EvalFloatAddition>(new EvalFloatAddition(Float(1.5f), Float(2.0f)))->Evaluate(context) == 3.5f);
    CHECK(SharedPointer<EvalFloatSubtraction>(new EvalFloatSubtraction(Float(1.5f), Float(2.0f)))->Evaluate(context)
          == -0.5f);
    CHECK(SharedPointer<EvalFloatMultiplication>(new EvalFloatMultiplication(Float(1.5f), Float(2.0f)))
              ->Evaluate(context) == 3.0f);
    CHECK(SharedPointer<EvalFloatDivision>(new EvalFloatDivision(Float(3.0f), Float(2.0f)))->Evaluate(context) == 1.5f);
    CHECK(SharedPointer<EvalFloatModulus>(new EvalFloatModulus(Float(5.5f), Float(2.0f)))->Evaluate(context) == 1.5f);
    CHECK(SharedPointer<EvalIntModulus>(new EvalIntModulus(Int(7), Int(3)))->Evaluate(context) == 1);
    CHECK(SharedPointer<EvalIntDivision>(new EvalIntDivision(Int(7), Int(2)))->Evaluate(context) == 3);
    CHECK(SharedPointer<EvalBoolAND>(new EvalBoolAND(new EvalBoolConstant(true), new EvalBoolConstant(false)))
              ->Evaluate(context) == false);
    CHECK(SharedPointer<EvalBoolOR>(new EvalBoolOR(new EvalBoolConstant(true), new EvalBoolConstant(false)))
              ->Evaluate(context) == true);
    CHECK(SharedPointer<EvalVector2Multiplication>(
              new EvalVector2Multiplication(new EvalVector2Constant(Vector2(1.0f, 2.0f)), Float(3.0f)))
              ->Evaluate(context) == Vector2(3.0f, 6.0f));

    SharedPointer<EvalFloatAddition> missingRight = new EvalFloatAddition();
    missingRight->SetLeft(Float(1.0f));
    CHECK(missingRight->GetRight() == nullptr);
    CHECK(missingRight->Evaluate(context) == 0.0f);
}

TEST_CASE("Eval operators pass Start, Stop and Reset on to their operands")
{
    CountingEval* left = new CountingEval();
    CountingEval* right = new CountingEval();
    SharedPointer<EvalFloatAddition> addition = new EvalFloatAddition(left, right);

    addition->Start();
    addition->Stop();
    addition->Reset();
    CHECK(left->Starts == 1);
    CHECK(left->Stops == 1);
    CHECK(left->Resets == 1);
    CHECK(right->Starts == 1);
    CHECK(right->Stops == 1);
    CHECK(right->Resets == 1);

    CountingEval* operand = new CountingEval();
    SharedPointer<EvalFloatNegation> negation = new EvalFloatNegation(operand);
    negation->Start();
    negation->Stop();
    negation->Reset();
    CHECK(operand->Starts == 1);
    CHECK(operand->Stops == 1);
    CHECK(operand->Resets == 1);
}

TEST_CASE("A cloned eval operator gets copies of its operands")
{
    EvalContext context;
    SharedPointer<EvalFloatAddition> original = new EvalFloatAddition(Float(1.0f), Float(2.0f));
    SharedPointer<EvalFloatAddition> clone = original->Clone();

    CHECK(clone->GetLeft() != original->GetLeft());
    CHECK(clone->GetRight() != original->GetRight());
    CHECK(clone->Evaluate(context) == 3.0f);

    static_cast<EvalFloatConstant*>(original->GetLeft())->SetValue(10.0f);
    CHECK(original->Evaluate(context) == 12.0f);
    CHECK(clone->Evaluate(context) == 3.0f);
}

TEST_CASE("EvalInterpolatorTemplate interpolates along its easing curve")
{
    EvalContext context;
    SharedPointer<EvalFloatInterpolator> eval = new EvalFloatInterpolator(Float(0.0f), Float(10.0f), Float(0.5f));
    CHECK(eval->GetEasingCurve() == LinearCurve::Instance);
    CHECK(eval->Evaluate(context) == 5.0f);

    eval->SetEasingCurve(EaseInQuadraticCurve::Instance);
    CHECK(eval->Evaluate(context) == 2.5f);

    eval->SetEasingCurve(nullptr);
    CHECK(eval->GetEasingCurve() == LinearCurve::Instance);

    eval->SetWeigt(nullptr);
    CHECK(eval->Evaluate(context) == 0.0f);
}

TEST_CASE("EvalSelectorTemplate evaluates the case whose range holds its condition")
{
    EvalContext context;
    SharedPointer<EvalFloatSelector> selector = new EvalFloatSelector();
    CHECK(selector->GetCondition() == nullptr);
    CHECK(selector->Evaluate(context) == 0.0f);

    EvalFloatSelector::CaseCollection cases;
    cases.push_back(EvalFloatSelector::Case(0.0f, 1.0f, Float(10.0f)));
    cases.push_back(EvalFloatSelector::Case(2.0f, 3.0f, Float(20.0f)));
    selector->SetCases(cases);
    selector->SetDefaultCase(Float(-1.0f));

    EvalFloat* condition = Float(2.5f);
    selector->SetCondition(condition);
    CHECK(selector->GetCondition() == condition);
    CHECK(selector->Evaluate(context) == 20.0f);

    selector->SetCondition(Float(0.5f));
    CHECK(selector->Evaluate(context) == 10.0f);

    selector->SetCondition(Float(1.5f));
    CHECK(selector->Evaluate(context) == -1.0f);
}

TEST_CASE("A default-constructed EvalInterpolatorTemplate interpolates linearly")
{
    EvalContext context;
    SharedPointer<EvalFloatInterpolator> eval = new EvalFloatInterpolator();
    CHECK(eval->GetEasingCurve() == LinearCurve::Instance);

    eval->SetValue1(Float(0.0f));
    eval->SetValue2(Float(10.0f));
    eval->SetWeigt(Float(0.25f));
    CHECK(eval->Evaluate(context) == 2.5f);
}

TEST_CASE("EvalCacheTemplate evaluates its source again when its update mode says so")
{
    EvalContext context;
    CountingEval* source = new CountingEval();
    SharedPointer<EvalFloatCache> cache = new EvalFloatCache(source);
    CHECK(cache->GetUpdateMode() == EvalFloatCache::UpdateAtEverytime);
    CHECK(cache->Evaluate(context) == 1.0f);
    CHECK(cache->Evaluate(context) == 2.0f);

    SUBCASE("at start")
    {
        cache->SetUpdateMode(EvalFloatCache::UpdateAtStart);
        CHECK(cache->Evaluate(context) == 2.0f);
        cache->Reset();
        CHECK(cache->Evaluate(context) == 2.0f);
        cache->Start();
        CHECK(source->Starts == 1);
        CHECK(cache->Evaluate(context) == 3.0f);
        CHECK(cache->Evaluate(context) == 3.0f);
    }

    SUBCASE("at reset")
    {
        cache->SetUpdateMode(EvalFloatCache::UpdateAtReset);
        CHECK(cache->Evaluate(context) == 2.0f);
        cache->Start();
        CHECK(cache->Evaluate(context) == 2.0f);
        cache->Reset();
        CHECK(source->Resets == 1);
        CHECK(cache->Evaluate(context) == 3.0f);
    }

    SUBCASE("without a source")
    {
        cache->SetSource(nullptr);
        CHECK(cache->Evaluate(context) == 0.0f);
    }
}

TEST_CASE("Eval variables read their value from the context's variables")
{
    AnyStorage* storage = new AnyStorage();
    storage->SetValue("count", Any(3));
    storage->SetValue("speed", Any(1.5f));
    storage->SetValue("visible", Any(true));
    EvalContext context(storage);

    SharedPointer<EvalIntVariable> count = new EvalIntVariable("count");
    CHECK(count->GetName() == "count");
    CHECK(count->Evaluate(context) == 3);
    CHECK(SharedPointer<EvalFloatVariable>(new EvalFloatVariable("speed"))->Evaluate(context) == 1.5f);
    CHECK(SharedPointer<EvalBoolVariable>(new EvalBoolVariable("visible"))->Evaluate(context) == true);

    storage->SetValue("count", Any(4));
    CHECK(count->Evaluate(context) == 4);

    EvalContext empty;
    CHECK(count->Evaluate(empty) == 0);
    CHECK(SharedPointer<EvalFloatVariable>(new EvalFloatVariable("speed"))->Evaluate(empty) == 0.0f);
    CHECK(SharedPointer<EvalColorVariable>(new EvalColorVariable("tint"))->Evaluate(empty) == Color::TransparentBlack);
}

TEST_CASE("EvalUnitRandom repeats the same values from the same seed")
{
    EvalContext context;
    SharedPointer<EvalUnitRandom> a = new EvalUnitRandom();
    SharedPointer<EvalUnitRandom> b = new EvalUnitRandom();
    a->SetInitialSeed(12345);
    b->SetInitialSeed(12345);
    CHECK(a->GetInitialSeed() == 12345);

    for (int i = 0; i < 100; i++)
        CHECK(a->Evaluate(context) == b->Evaluate(context));

    b->SetInitialSeed(-5);
    CHECK(b->GetInitialSeed() == 0);
}

TEST_CASE("EvalUnitRandom evaluates to values from 0 to 1")
{
    EvalContext context;
    SharedPointer<EvalUnitRandom> random = new EvalUnitRandom();
    random->SetInitialSeed(12345);

    bool inRange = true;
    for (int i = 0; i < 1000; i++)
    {
        const float value = random->Evaluate(context);
        inRange = inRange && 0.0f <= value && value <= 1.0f;
    }
    CHECK(inRange);
}

TEST_CASE("EvalTimeflow joins its timeline while started")
{
    Timeline timeline;
    SharedPointer<EvalTimeflow> timeflow = new EvalTimeflow();
    CHECK(timeflow->GetTime() == 0.0f);
    CHECK(timeflow->GetDuration() == 0.0f);
    CHECK(timeflow->GetVelocity() == 1.0f);
    CHECK(timeflow->GetStopBehavior() == EvalTimeflow::PauseAtStop);
    CHECK(timeflow->GetLooped());
    CHECK_FALSE(timeflow->GetNormalized());

    timeflow->SetTimeline(&timeline);
    CHECK(timeflow->GetTimeline() == &timeline);
    CHECK(timeline.GetItems().empty());

    timeflow->Start();
    CHECK(timeline.Contains(timeflow.GetPointee()));
    timeflow->Start();
    CHECK(timeline.GetItems().size() == 1);

    timeflow->Stop();
    CHECK(timeline.GetItems().empty());
}

TEST_CASE("EvalTimeflow stops and moves between timelines while a timeline holds the last reference")
{
    Timeline first;
    Timeline second;
    EvalTimeflow* timeflow = new EvalTimeflow();
    timeflow->SetStopBehavior(EvalTimeflow::ResetAtStop);
    timeflow->SetTimeline(&first);
    timeflow->Start();

    timeflow->SetTimeline(&second);
    CHECK(first.GetItems().empty());
    CHECK(second.Contains(timeflow));

    timeflow->Stop();
    CHECK(second.GetItems().empty());
}

TEST_CASE("EvalTimeflow moves on its first update, at timestamp 0")
{
    SharedPointer<EvalTimeflow> timeflow = new EvalTimeflow();
    timeflow->SetDuration(2.0f);
    timeflow->Update(0.5f, 0);
    CHECK(timeflow->GetTime() == 0.5f);

    timeflow->Update(0.5f, 0);
    CHECK(timeflow->GetTime() == 0.5f);
}

TEST_CASE("EvalTimeflow takes a new duration")
{
    SharedPointer<EvalTimeflow> timeflow = new EvalTimeflow();
    timeflow->SetDuration(2.0f);
    CHECK(timeflow->GetDuration() == 2.0f);
}
