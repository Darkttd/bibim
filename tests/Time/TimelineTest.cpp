// Tests for Timeline, SubTimeline, TimelineGameModule and TimelineGameComponent.
//
// Test cases state the intended behavior. A case marked doctest::should_fail
// documents a known bug: it is expected to fail until the bug is fixed, and then
// the marker must be removed (doctest reports a should_fail case that passes).
#include <Bibim/Config.h>
#include <Bibim/AlarmClock.h>
#include <Bibim/EvalTimeflow.h>
#include <Bibim/IUpdateable.h>
#include <Bibim/SubTimeline.h>
#include <Bibim/Timeline.h>
#include <Bibim/TimelineGameComponent.h>
#include <Bibim/UICCParticleSystem.h>
#include <Bibim/UIForceGridEffect.h>
#include <Bibim/UISprite.h>
#include <doctest.h>
#include <vector>

using namespace Bibim;

namespace
{
    struct UpdateRecord
    {
        int Item;
        float Dt;
        int Timestamp;
    };

    class RecordingItem : public IUpdateable
    {
        public:
            RecordingItem(int id, std::vector<UpdateRecord>& records)
                : id(id),
                  records(records)
            {
            }

            virtual void Update(float dt, int timestamp)
            {
                UpdateRecord record = { id, dt, timestamp };
                records.push_back(record);
            }

        private:
            int id;
            std::vector<UpdateRecord>& records;
    };

    class CountingItem : public IUpdateable
    {
        public:
            CountingItem()
                : count(0)
            {
            }

            virtual void Update(float /*dt*/, int /*timestamp*/)
            {
                count++;
            }

            int GetCount() const { return count; }

        private:
            int count;
    };

    // Runs an action on the timeline the first time it is updated.
    class ActingItem : public IUpdateable
    {
        public:
            enum Action
            {
                RemoveTarget,
                RemoveSecond,
                ClearAll,
                AddTarget,
            };

            ActingItem(Timeline& timeline, Action action, IUpdateable* target)
                : timeline(timeline),
                  action(action),
                  target(target),
                  done(false)
            {
            }

            virtual ~ActingItem()
            {
                timeline.Remove(this);
            }

            virtual void Update(float /*dt*/, int /*timestamp*/)
            {
                if (done)
                    return;
                done = true;

                switch (action)
                {
                    case RemoveTarget:
                        timeline.Remove(target);
                        break;
                    case RemoveSecond:
                        timeline.RemoveAt(1);
                        break;
                    case ClearAll:
                        timeline.Clear();
                        break;
                    case AddTarget:
                        timeline.Add(target);
                        break;
                }
            }

        private:
            Timeline& timeline;
            Action action;
            IUpdateable* target;
            bool done;
    };

    class TrackedObject : public SharedObject
    {
        public:
            explicit TrackedObject(int& destroyed)
                : destroyed(destroyed)
            {
            }

            virtual ~TrackedObject()
            {
                destroyed++;
            }

        private:
            int& destroyed;
    };

    class TestTimelineComponent : public TimelineGameComponent
    {
        BBComponentClass(TestTimelineComponent, TimelineGameComponent, 'T', 'T', 'L', 'C');
        public:
            TestTimelineComponent()
                : count(0)
            {
            }

            virtual void Update(float /*dt*/, int timestamp)
            {
                if (Seal(timestamp))
                    return;

                count++;
            }

            int GetCount() const { return count; }

        private:
            int count;
    };

    BBImplementsComponent(TestTimelineComponent);

    void TestTimelineComponent::OnRead(ComponentStreamReader& reader)
    {
        Base::OnRead(reader);
    }

    void TestTimelineComponent::OnCopy(const GameComponent* original, CloningContext& context)
    {
        Base::OnCopy(original, context);
    }
}

TEST_CASE("Timeline updates its items in order with the time scaled by its speed")
{
    std::vector<UpdateRecord> records;
    RecordingItem first(1, records);
    RecordingItem second(2, records);

    Timeline timeline;
    CHECK(timeline.GetSpeed() == 1.0f);
    timeline.Add(&first);
    timeline.Add(&second);

    timeline.Update(0.5f, 1);
    REQUIRE(records.size() == 2);
    CHECK(records[0].Item == 1);
    CHECK(records[0].Dt == 0.5f);
    CHECK(records[0].Timestamp == 1);
    CHECK(records[1].Item == 2);
    CHECK(records[1].Dt == 0.5f);

    timeline.SetSpeed(2.0f);
    CHECK(timeline.GetSpeed() == 2.0f);
    timeline.Update(0.5f, 2);
    REQUIRE(records.size() == 4);
    CHECK(records[2].Dt == 1.0f);
    CHECK(records[2].Timestamp == 2);
    CHECK(records[3].Dt == 1.0f);
}

TEST_CASE("Timeline updates its items once per timestamp")
{
    CountingItem item;
    Timeline timeline;
    timeline.Add(&item);

    timeline.Update(0.1f, 7);
    timeline.Update(0.1f, 7);
    CHECK(item.GetCount() == 1);

    timeline.Update(0.1f, 8);
    CHECK(item.GetCount() == 2);
}

TEST_CASE("Timeline does not update its items when stopped, inactive or dead")
{
    CountingItem item;
    Timeline timeline;
    timeline.Add(&item);

    SUBCASE("speed 0")
    {
        timeline.SetSpeed(0.0f);
        timeline.Update(0.1f, 1);
        CHECK(item.GetCount() == 0);
    }

    SUBCASE("a negative speed is clamped to 0")
    {
        timeline.SetSpeed(-1.0f);
        CHECK(timeline.GetSpeed() == 0.0f);
        timeline.Update(0.1f, 1);
        CHECK(item.GetCount() == 0);
    }

    SUBCASE("inactive")
    {
        timeline.SetActive(false);
        timeline.Update(0.1f, 1);
        CHECK(item.GetCount() == 0);

        timeline.SetActive(true);
        timeline.Update(0.1f, 2);
        CHECK(item.GetCount() == 1);
    }

    SUBCASE("dead")
    {
        timeline.SetAlive(false);
        timeline.Update(0.1f, 1);
        CHECK(item.GetCount() == 0);
    }
}

TEST_CASE("Timeline adds, finds and removes items")
{
    CountingItem a;
    CountingItem b;
    CountingItem c;
    Timeline timeline;

    timeline.Add(nullptr);
    CHECK(timeline.GetItems().empty());

    timeline.Add(&a);
    timeline.Add(&b);
    timeline.Add(&c);
    REQUIRE(timeline.GetItems().size() == 3);
    CHECK(timeline.GetItems()[0] == &a);
    CHECK(timeline.GetItems()[1] == &b);
    CHECK(timeline.GetItems()[2] == &c);
    CHECK(timeline.Contains(&b));

    CHECK(timeline.Remove(&b));
    CHECK_FALSE(timeline.Contains(&b));
    CHECK_FALSE(timeline.Remove(&b));
    REQUIRE(timeline.GetItems().size() == 2);
    CHECK(timeline.GetItems()[1] == &c);

    timeline.RemoveAt(0);
    REQUIRE(timeline.GetItems().size() == 1);
    CHECK(timeline.GetItems()[0] == &c);

    timeline.Update(0.1f, 1);
    CHECK(a.GetCount() == 0);
    CHECK(c.GetCount() == 1);

    timeline.Clear();
    CHECK(timeline.GetItems().empty());
    timeline.Update(0.1f, 2);
    CHECK(c.GetCount() == 1);
}

TEST_CASE("Timeline keeps the object added with an item until the item is removed")
{
    int destroyed = 0;
    CountingItem item;
    Timeline timeline;

    timeline.Add(&item, new TrackedObject(destroyed));
    CHECK(destroyed == 0);

    SUBCASE("Remove")
    {
        timeline.Remove(&item);
        CHECK(destroyed == 1);
    }

    SUBCASE("RemoveAt")
    {
        timeline.RemoveAt(0);
        CHECK(destroyed == 1);
    }

    SUBCASE("Clear")
    {
        timeline.Clear();
        CHECK(destroyed == 1);
    }
}

TEST_CASE("Timeline does not update an item that an earlier item removes during the update")
{
    CountingItem target;
    Timeline timeline;
    ActingItem remover(timeline, ActingItem::RemoveTarget, &target);
    timeline.Add(&remover);
    timeline.Add(&target);

    timeline.Update(0.1f, 1);
    CHECK(target.GetCount() == 0);
    CHECK_FALSE(timeline.Contains(&target));
}

TEST_CASE("Timeline updates an item added during an update from the next update on")
{
    CountingItem added;
    Timeline timeline;
    ActingItem adder(timeline, ActingItem::AddTarget, &added);
    timeline.Add(&adder);

    timeline.Update(0.1f, 1);
    CHECK(added.GetCount() == 0);
    CHECK(timeline.Contains(&added));

    timeline.Update(0.1f, 2);
    CHECK(added.GetCount() == 1);
}

TEST_CASE("Timeline does not update an item that an earlier item removes by index during the update")
{
    CountingItem target;
    Timeline timeline;
    ActingItem remover(timeline, ActingItem::RemoveSecond, nullptr);
    timeline.Add(&remover);
    timeline.Add(&target);

    timeline.Update(0.1f, 1);
    CHECK_FALSE(timeline.Contains(&target));
    CHECK(target.GetCount() == 0);
}

TEST_CASE("Timeline does not update the items that an earlier item clears during the update")
{
    CountingItem target;
    Timeline timeline;
    ActingItem clearer(timeline, ActingItem::ClearAll, nullptr);
    timeline.Add(&clearer);
    timeline.Add(&target);

    timeline.Update(0.1f, 1);
    CHECK(timeline.GetItems().empty());
    CHECK(target.GetCount() == 0);
}

TEST_CASE("SubTimeline runs on its parent at both timelines' speeds")
{
    std::vector<UpdateRecord> records;
    RecordingItem item(1, records);

    Timeline parent;
    parent.SetSpeed(2.0f);
    SubTimeline sub;
    CHECK(sub.GetParent() == nullptr);
    sub.SetSpeed(3.0f);
    sub.Add(&item);

    sub.SetParent(&parent);
    CHECK(sub.GetParent() == &parent);
    CHECK(parent.Contains(&sub));

    parent.Update(0.5f, 1);
    REQUIRE(records.size() == 1);
    CHECK(records[0].Dt == 3.0f);
    CHECK(records[0].Timestamp == 1);
}

TEST_CASE("SubTimeline moves between parents and leaves its parent when destroyed")
{
    Timeline first;
    Timeline second;
    SubTimeline* sub = new SubTimeline();

    sub->SetParent(&first);
    sub->SetParent(&second);
    CHECK_FALSE(first.Contains(sub));
    CHECK(second.Contains(sub));

    sub->SetParent(nullptr);
    CHECK(sub->GetParent() == nullptr);
    CHECK(second.GetItems().empty());

    sub->SetParent(&first);
    delete sub;
    CHECK(first.GetItems().empty());
}

TEST_CASE("TimelineGameModule joins its timeline and leaves it when destroyed")
{
    Timeline first;
    Timeline second;
    AlarmClock* clock = new AlarmClock();
    CHECK(clock->GetTimeline() == nullptr);

    clock->SetTimeline(&first);
    CHECK(clock->GetTimeline() == &first);
    CHECK(first.Contains(clock));

    clock->SetTimeline(&second);
    CHECK_FALSE(first.Contains(clock));
    CHECK(second.Contains(clock));

    clock->SetTimeline(nullptr);
    CHECK(second.GetItems().empty());

    clock->SetTimeline(&first);
    delete clock;
    CHECK(first.GetItems().empty());
}

TEST_CASE("TimelineGameComponent joins its timeline, which keeps it alive until it leaves")
{
    Timeline timeline;
    SharedPointer<TestTimelineComponent> component = new TestTimelineComponent();
    CHECK(component->GetTimeline() == nullptr);

    component->SetTimeline(&timeline);
    CHECK(component->GetTimeline() == &timeline);
    CHECK(timeline.Contains(component.GetPointee()));

    timeline.Update(0.1f, 1);
    timeline.Update(0.1f, 1);
    CHECK(component->GetCount() == 1);

    TestTimelineComponent* raw = component.GetPointee();
    component.Reset();
    REQUIRE(timeline.Contains(raw));
    timeline.Update(0.1f, 2);
    CHECK(raw->GetCount() == 2);

    component.Reset(raw);
    component->SetTimeline(nullptr);
    CHECK(timeline.GetItems().empty());
}

TEST_CASE("TimelineGameComponent leaves a timeline that holds its last reference")
{
    Timeline first;
    Timeline second;
    TestTimelineComponent* component = new TestTimelineComponent();
    component->SetTimeline(&first);

    component->SetTimeline(&second);
    CHECK(first.GetItems().empty());
    CHECK(second.Contains(component));

    component->SetTimeline(nullptr);
    CHECK(second.GetItems().empty());
}

TEST_CASE("UISprite leaves a timeline that holds its last reference")
{
    Timeline first;
    Timeline second;
    UISprite* sprite = new UISprite();
    sprite->SetTimeline(&first);

    sprite->SetTimeline(&second);
    CHECK(first.GetItems().empty());
    CHECK(second.GetItems().size() == 1);
    CHECK(sprite->GetTimeline() == &second);

    sprite->SetTimeline(nullptr);
    CHECK(second.GetItems().empty());
}

TEST_CASE("A cloned TimelineGameComponent joins the original's timeline")
{
    Timeline timeline;
    SharedPointer<TestTimelineComponent> original = new TestTimelineComponent();
    original->SetTimeline(&timeline);

    SharedPointer<TestTimelineComponent> clone = original->Clone();
    CHECK(clone->GetTimeline() == &timeline);
    CHECK(timeline.Contains(clone.GetPointee()));
    CHECK(timeline.GetItems().size() == 2);

    original->SetTimeline(nullptr);
    clone->SetTimeline(nullptr);
}

TEST_CASE("Items that joined a Timeline can outlive it")
{
    Timeline* timeline = new Timeline();
    SubTimeline* sub = new SubTimeline();
    sub->SetParent(timeline);
    AlarmClock* clock = new AlarmClock();
    clock->SetTimeline(timeline);
    SharedPointer<TestTimelineComponent> component = new TestTimelineComponent();
    component->SetTimeline(timeline);
    SharedPointer<EvalTimeflow> timeflow = new EvalTimeflow();
    timeflow->SetTimeline(timeline);
    timeflow->Start();
    SharedPointer<UISprite> sprite = new UISprite();
    sprite->SetTimeline(timeline);
    SharedPointer<UICCParticleSystem> particles = new UICCParticleSystem();
    particles->SetTimeline(timeline);
    SharedPointer<UIForceGridEffect> grid = new UIForceGridEffect();
    grid->SetTimeline(timeline);

    delete timeline;
    CHECK(sub->GetParent() == nullptr);
    CHECK(clock->GetTimeline() == nullptr);
    CHECK(component->GetTimeline() == nullptr);
    CHECK(timeflow->GetTimeline() == nullptr);
    CHECK(sprite->GetTimeline() == nullptr);
    CHECK(particles->GetTimeline() == nullptr);
    CHECK(grid->GetTimeline() == nullptr);

    delete sub;
    delete clock;
}
