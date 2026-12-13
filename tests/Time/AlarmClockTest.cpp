// Tests for AlarmClock.
//
// The clock holds each callback in a SharedPointer and releases it when its alarm stops or is cancelled,
// so the callbacks here are created with new and never deleted.
//
// Not covered here (each use-after-free aborts under ASan, so they are fixed with their own tests):
// - TimelineGameComponent::SetTimeline(nullptr) when the timeline holds the last reference
// - a Timeline destroyed before the SubTimeline, module or component that joined it
//
// Test cases state the intended behavior. A case marked doctest::should_fail
// documents a known bug: it is expected to fail until the bug is fixed, and then
// the marker must be removed (doctest reports a should_fail case that passes).
#include <Bibim/Config.h>
#include <Bibim/AlarmClock.h>
#include <Bibim/Timeline.h>
#include <doctest.h>
#include <vector>

using namespace Bibim;

namespace
{
    struct CallbackLog
    {
        std::vector<float> TickElapsed;
        std::vector<float> TickAlarmTime;
        int Alarms;
        int Cancels;
        int Destroyed;

        CallbackLog()
            : Alarms(0),
              Cancels(0),
              Destroyed(0)
        {
        }

        int GetTicks() const { return static_cast<int>(TickElapsed.size()); }
    };

    class TestCallback : public AlarmClock::Callback
    {
        public:
            enum Reply
            {
                ReplyContinue,
                ReplyStop,
                ReplyStopTick,
                ReplyRestart,
            };

            explicit TestCallback(CallbackLog& log)
                : log(log),
                  tickReply(ReplyContinue),
                  alarmReply(ReplyStop),
                  tickRepliesLeft(-1)
            {
            }

            virtual ~TestCallback()
            {
                log.Destroyed++;
            }

            // Replies with reply to the next count ticks (to every tick if count is negative), then Continue.
            void SetTickReply(Reply reply, int count = -1)
            {
                tickReply = reply;
                tickRepliesLeft = count;
            }

            void SetAlarmReply(Reply reply)
            {
                alarmReply = reply;
            }

        protected:
            virtual Result OnTick(AlarmClock* /*clock*/, float elapsedAlarmTime, float alarmTime)
            {
                log.TickElapsed.push_back(elapsedAlarmTime);
                log.TickAlarmTime.push_back(alarmTime);

                if (tickRepliesLeft == 0)
                    return Continue;
                if (tickRepliesLeft > 0)
                    tickRepliesLeft--;
                return ToResult(tickReply);
            }

            virtual Result OnAlarm(AlarmClock* /*clock*/)
            {
                log.Alarms++;
                return ToResult(alarmReply);
            }

            virtual void OnCancelled(AlarmClock* /*clock*/)
            {
                log.Cancels++;
            }

        private:
            static Result ToResult(Reply reply)
            {
                switch (reply)
                {
                    case ReplyStop:
                        return Stop;
                    case ReplyStopTick:
                        return StopTick;
                    case ReplyRestart:
                        return Restart;
                    default:
                        return Continue;
                }
            }

        private:
            CallbackLog& log;
            Reply tickReply;
            Reply alarmReply;
            int tickRepliesLeft;
    };

    const float NoTicks = AlarmClock::InvalidTime;
    const float NoAlarm = AlarmClock::InvalidTime;

    // Starts alarms or cancels itself on its first tick or alarm.
    class ActingCallback : public AlarmClock::Callback
    {
        public:
            enum Action
            {
                StartAlarms,
                CancelSelf,
            };

            ActingCallback(CallbackLog& log, CallbackLog& startedLog, Action action)
                : log(log),
                  startedLog(startedLog),
                  action(action),
                  done(false)
            {
            }

            virtual ~ActingCallback()
            {
                log.Destroyed++;
            }

        protected:
            virtual Result OnTick(AlarmClock* clock, float elapsedAlarmTime, float alarmTime)
            {
                Act(clock);
                log.TickElapsed.push_back(elapsedAlarmTime);
                log.TickAlarmTime.push_back(alarmTime);
                return Continue;
            }

            virtual Result OnAlarm(AlarmClock* clock)
            {
                Act(clock);
                log.Alarms++;
                return Stop;
            }

            virtual void OnCancelled(AlarmClock* /*clock*/)
            {
                log.Cancels++;
            }

        private:
            void Act(AlarmClock* clock)
            {
                if (done)
                    return;
                done = true;

                if (action == StartAlarms)
                {
                    // Enough alarms to make the clock grow its storage.
                    for (int i = 0; i < 16; i++)
                        clock->Start(new TestCallback(startedLog), AlarmClock::DefaultGroup, 1.0f, NoAlarm);
                }
                else
                    clock->Cancel(this);
            }

        private:
            CallbackLog& log;
            CallbackLog& startedLog;
            Action action;
            bool done;
    };

    void Run(AlarmClock& clock, int count, float dt, int& timestamp)
    {
        for (int i = 0; i < count; i++)
            clock.Update(dt, ++timestamp);
    }
}

TEST_CASE("AlarmClock rings an alarm once its time has passed and then releases the callback")
{
    CallbackLog log;
    AlarmClock clock;
    clock.Start(new TestCallback(log), AlarmClock::DefaultGroup, NoTicks, 1.0f);

    int timestamp = 0;
    Run(clock, 1, 0.5f, timestamp);
    CHECK(log.Alarms == 0);

    Run(clock, 1, 0.5f, timestamp);
    CHECK(log.Alarms == 1);
    CHECK(log.Destroyed == 1);

    Run(clock, 4, 0.5f, timestamp);
    CHECK(log.Alarms == 1);
    CHECK(log.GetTicks() == 0);
    CHECK(log.Cancels == 0);
}

TEST_CASE("AlarmClock ticks at every tick time until the alarm, ticking before it rings in the same update")
{
    CallbackLog log;
    AlarmClock clock;
    clock.Start(new TestCallback(log), AlarmClock::DefaultGroup, 1.0f, 4.0f);

    int timestamp = 0;
    Run(clock, 3, 1.0f, timestamp);
    CHECK(log.GetTicks() == 3);
    CHECK(log.Alarms == 0);

    Run(clock, 1, 1.0f, timestamp);
    CHECK(log.GetTicks() == 4);
    CHECK(log.Alarms == 1);
    REQUIRE(log.TickAlarmTime.size() == 4);
    CHECK(log.TickAlarmTime[0] == 4.0f);
    CHECK(log.Destroyed == 1);
}

TEST_CASE("AlarmClock ticks without end when there is no alarm time")
{
    CallbackLog log;
    AlarmClock clock;
    clock.Start(new TestCallback(log), AlarmClock::DefaultGroup, 1.0f, NoAlarm);

    int timestamp = 0;
    Run(clock, 10, 1.0f, timestamp);
    CHECK(log.GetTicks() == 10);
    CHECK(log.Alarms == 0);
    CHECK(log.Destroyed == 0);

    clock.CancelAll();
}

TEST_CASE("AlarmClock runs an alarm once per timestamp")
{
    CallbackLog log;
    AlarmClock clock;
    clock.Start(new TestCallback(log), AlarmClock::DefaultGroup, 1.0f, NoAlarm);

    clock.Update(1.0f, 1);
    clock.Update(1.0f, 1);
    CHECK(log.GetTicks() == 1);

    clock.Update(1.0f, 2);
    CHECK(log.GetTicks() == 2);

    clock.CancelAll();
}

TEST_CASE("AlarmClock ignores a null callback")
{
    CallbackLog log;
    AlarmClock clock;
    clock.Start(nullptr, AlarmClock::DefaultGroup, 1.0f, 1.0f);
    clock.Start(new TestCallback(log), AlarmClock::DefaultGroup, NoTicks, 1.0f);
    clock.Cancel(static_cast<AlarmClock::Callback*>(nullptr));

    clock.Update(1.0f, 1);
    CHECK(log.Alarms == 1);
    CHECK(log.Cancels == 0);
}

TEST_CASE("AlarmClock follows the reply to a tick")
{
    CallbackLog log;
    AlarmClock clock;
    int timestamp = 0;

    SUBCASE("Stop ends the alarm without ringing it")
    {
        TestCallback* callback = new TestCallback(log);
        callback->SetTickReply(TestCallback::ReplyStop);
        clock.Start(callback, AlarmClock::DefaultGroup, 1.0f, 2.5f);
        Run(clock, 5, 1.0f, timestamp);
        CHECK(log.GetTicks() == 1);
        CHECK(log.Alarms == 0);
        CHECK(log.Destroyed == 1);
    }

    SUBCASE("StopTick ends the ticks, and the alarm still rings")
    {
        TestCallback* callback = new TestCallback(log);
        callback->SetTickReply(TestCallback::ReplyStopTick);
        clock.Start(callback, AlarmClock::DefaultGroup, 1.0f, 3.5f);
        Run(clock, 5, 1.0f, timestamp);
        CHECK(log.GetTicks() == 1);
        CHECK(log.Alarms == 1);
        CHECK(log.Destroyed == 1);
    }

    SUBCASE("Restart starts the alarm time over")
    {
        TestCallback* callback = new TestCallback(log);
        callback->SetTickReply(TestCallback::ReplyRestart, 2);
        clock.Start(callback, AlarmClock::DefaultGroup, 1.0f, 2.5f);

        // Without the restarts the alarm would ring in the third update.
        Run(clock, 3, 1.0f, timestamp);
        CHECK(log.Alarms == 0);
        Run(clock, 2, 1.0f, timestamp);
        CHECK(log.Alarms == 1);
    }
}

TEST_CASE("AlarmClock follows the reply to an alarm")
{
    CallbackLog log;
    AlarmClock clock;
    int timestamp = 0;

    SUBCASE("Restart rings the alarm again after the alarm time")
    {
        TestCallback* callback = new TestCallback(log);
        callback->SetAlarmReply(TestCallback::ReplyRestart);
        clock.Start(callback, AlarmClock::DefaultGroup, NoTicks, 1.0f);
        Run(clock, 3, 1.0f, timestamp);
        CHECK(log.Alarms == 3);
        CHECK(log.Destroyed == 0);
        clock.CancelAll();
    }

    SUBCASE("Continue ends the alarm like Stop")
    {
        TestCallback* callback = new TestCallback(log);
        callback->SetAlarmReply(TestCallback::ReplyContinue);
        clock.Start(callback, AlarmClock::DefaultGroup, NoTicks, 1.0f);
        Run(clock, 3, 1.0f, timestamp);
        CHECK(log.Alarms == 1);
        CHECK(log.Destroyed == 1);
    }
}

TEST_CASE("AlarmClock cancels alarms by group, by callback or all at once")
{
    CallbackLog first;
    CallbackLog second;
    CallbackLog third;
    AlarmClock clock;
    TestCallback* firstCallback = new TestCallback(first);
    clock.Start(firstCallback, 1, 1.0f, NoAlarm);
    clock.Start(new TestCallback(second), 1, 1.0f, NoAlarm);
    clock.Start(new TestCallback(third), 2, 1.0f, NoAlarm);
    int timestamp = 0;

    SUBCASE("group")
    {
        clock.Cancel(1);
        CHECK(first.Cancels == 1);
        CHECK(second.Cancels == 1);
        CHECK(third.Cancels == 0);
        CHECK(first.Destroyed == 1);
        CHECK(second.Destroyed == 1);

        Run(clock, 2, 1.0f, timestamp);
        CHECK(first.GetTicks() == 0);
        CHECK(second.GetTicks() == 0);
        CHECK(third.GetTicks() == 2);
    }

    SUBCASE("callback")
    {
        clock.Cancel(firstCallback);
        CHECK(first.Cancels == 1);
        CHECK(first.Destroyed == 1);
        CHECK(second.Cancels == 0);

        Run(clock, 2, 1.0f, timestamp);
        CHECK(first.GetTicks() == 0);
        CHECK(second.GetTicks() == 2);
    }

    SUBCASE("all")
    {
        clock.CancelAll();
        CHECK(first.Cancels == 1);
        CHECK(second.Cancels == 1);
        CHECK(third.Cancels == 1);
        CHECK(third.Destroyed == 1);

        Run(clock, 2, 1.0f, timestamp);
        CHECK(first.GetTicks() + second.GetTicks() + third.GetTicks() == 0);

        clock.CancelAll();
        CHECK(first.Cancels == 1);
    }

    clock.CancelAll();
}

TEST_CASE("AlarmClock keeps the other alarms running when several stop in the same update")
{
    CallbackLog first;
    CallbackLog second;
    CallbackLog third;
    AlarmClock clock;
    clock.Start(new TestCallback(first), AlarmClock::DefaultGroup, NoTicks, 1.0f);
    clock.Start(new TestCallback(second), AlarmClock::DefaultGroup, 1.0f, NoAlarm);
    clock.Start(new TestCallback(third), AlarmClock::DefaultGroup, NoTicks, 1.0f);

    int timestamp = 0;
    Run(clock, 1, 1.0f, timestamp);
    CHECK(first.Destroyed == 1);
    CHECK(third.Destroyed == 1);
    CHECK(second.GetTicks() == 1);

    Run(clock, 2, 1.0f, timestamp);
    CHECK(second.GetTicks() == 3);
    CHECK(first.Alarms + third.Alarms == 2);

    clock.CancelAll();
}

TEST_CASE("AlarmClock leaves the other alarms alone when cancelling a group or callback it is not running")
{
    CallbackLog log;
    CallbackLog stranger;
    AlarmClock clock;
    clock.Start(new TestCallback(log), 1, 1.0f, NoAlarm);
    SharedPointer<TestCallback> notStarted = new TestCallback(stranger);

    clock.Cancel(2);
    clock.Cancel(notStarted.GetPointee());
    CHECK(log.Cancels == 0);
    CHECK(stranger.Cancels == 0);

    clock.Update(1.0f, 1);
    CHECK(log.GetTicks() == 1);

    clock.CancelAll();
}

TEST_CASE("AlarmClock releases its callbacks when destroyed")
{
    CallbackLog log;
    {
        AlarmClock clock;
        clock.Start(new TestCallback(log), AlarmClock::DefaultGroup, 1.0f, NoAlarm);
    }
    CHECK(log.Destroyed == 1);
}

TEST_CASE("AlarmClock runs on its timeline at the timeline's speed")
{
    CallbackLog log;
    Timeline timeline;
    timeline.SetSpeed(2.0f);
    AlarmClock clock;
    clock.SetTimeline(&timeline);
    clock.Start(new TestCallback(log), AlarmClock::DefaultGroup, 1.0f, NoAlarm);

    timeline.Update(0.5f, 1);
    CHECK(log.GetTicks() == 1);

    clock.CancelAll();
    clock.SetTimeline(nullptr);
}

TEST_CASE("AlarmClock scales the time of the alarms in a group")
{
    CallbackLog fast;
    CallbackLog paused;
    CallbackLog other;
    AlarmClock clock;
    clock.Start(new TestCallback(fast), 1, 1.0f, NoAlarm);
    clock.Start(new TestCallback(paused), 2, 1.0f, NoAlarm);
    clock.Start(new TestCallback(other), 3, 1.0f, NoAlarm);

    clock.SetScale(1, 2.0f);
    clock.SetScale(2, 0.0f);

    int timestamp = 0;
    Run(clock, 4, 0.5f, timestamp);
    CHECK(fast.GetTicks() == 4);
    CHECK(paused.GetTicks() == 0);
    CHECK(other.GetTicks() == 2);

    clock.SetScale(2, 1.0f);
    Run(clock, 2, 0.5f, timestamp);
    CHECK(paused.GetTicks() == 1);

    clock.CancelAll();
}

TEST_CASE("AlarmClock reports the scale set for a group")
{
    AlarmClock clock;
    CHECK(clock.GetScale(1) == 1.0f);

    clock.SetScale(1, 2.0f);
    CHECK(clock.GetScale(1) == 2.0f);
}

TEST_CASE("AlarmClock applies a group's scale to alarms started after it was set")
{
    CallbackLog log;
    AlarmClock clock;
    clock.SetScale(1, 0.0f);
    clock.Start(new TestCallback(log), 1, 1.0f, NoAlarm);

    int timestamp = 0;
    Run(clock, 2, 1.0f, timestamp);
    CHECK(log.GetTicks() == 0);

    clock.CancelAll();
}

TEST_CASE("AlarmClock tells a tick how much of the alarm time has passed")
{
    CallbackLog log;
    AlarmClock clock;
    clock.Start(new TestCallback(log), AlarmClock::DefaultGroup, 1.0f, 4.0f);

    int timestamp = 0;
    Run(clock, 3, 1.0f, timestamp);
    REQUIRE(log.GetTicks() == 3);
    CHECK(log.TickElapsed[0] == 1.0f);
    CHECK(log.TickElapsed[1] == 2.0f);
    CHECK(log.TickElapsed[2] == 3.0f);

    clock.CancelAll();
}

TEST_CASE("AlarmClock tells a tick on the update the alarm rings no more than the alarm time")
{
    CallbackLog log;
    AlarmClock clock;
    clock.Start(new TestCallback(log), AlarmClock::DefaultGroup, 1.0f, 2.5f);

    int timestamp = 0;
    Run(clock, 3, 1.0f, timestamp);
    REQUIRE(log.GetTicks() == 3);
    CHECK(log.TickElapsed[2] == 2.5f);
    CHECK(log.Alarms == 1);
}

TEST_CASE("AlarmClock rings a full alarm time after a tick restarts it")
{
    CallbackLog log;
    AlarmClock clock;
    TestCallback* callback = new TestCallback(log);
    callback->SetTickReply(TestCallback::ReplyRestart, 1);
    clock.Start(callback, AlarmClock::DefaultGroup, 1.0f, 2.5f);

    int timestamp = 0;
    // Restarted at 1, so it rings at 3.5, in the fourth update.
    Run(clock, 3, 1.0f, timestamp);
    CHECK(log.Alarms == 0);
    Run(clock, 1, 1.0f, timestamp);
    CHECK(log.Alarms == 1);

    clock.CancelAll();
}

TEST_CASE("AlarmClock does not run its alarms while inactive or dead")
{
    CallbackLog log;
    AlarmClock clock;
    clock.Start(new TestCallback(log), AlarmClock::DefaultGroup, 1.0f, NoAlarm);

    clock.SetActive(false);
    clock.Update(1.0f, 1);
    CHECK(log.GetTicks() == 0);

    clock.SetActive(true);
    clock.SetAlive(false);
    clock.Update(1.0f, 2);
    CHECK(log.GetTicks() == 0);

    clock.CancelAll();
}

TEST_CASE("AlarmClock lets a callback start alarms or cancel itself")
{
    CallbackLog log;
    CallbackLog started;
    AlarmClock clock;
    int timestamp = 0;

    SUBCASE("start from a tick")
    {
        clock.Start(new ActingCallback(log, started, ActingCallback::StartAlarms),
                    AlarmClock::DefaultGroup, 1.0f, 2.0f);
        Run(clock, 1, 1.0f, timestamp);
        CHECK(log.GetTicks() == 1);
        CHECK(started.GetTicks() == 0);

        Run(clock, 1, 1.0f, timestamp);
        CHECK(log.Alarms == 1);
        CHECK(log.Destroyed == 1);
        CHECK(started.GetTicks() == 16);
    }

    SUBCASE("start from an alarm")
    {
        clock.Start(new ActingCallback(log, started, ActingCallback::StartAlarms),
                    AlarmClock::DefaultGroup, NoTicks, 1.0f);
        Run(clock, 1, 1.0f, timestamp);
        CHECK(log.Alarms == 1);
        CHECK(log.Destroyed == 1);

        Run(clock, 1, 1.0f, timestamp);
        CHECK(started.GetTicks() == 16);
    }

    SUBCASE("cancel from a tick")
    {
        clock.Start(new ActingCallback(log, started, ActingCallback::CancelSelf),
                    AlarmClock::DefaultGroup, 1.0f, 1.0f);
        Run(clock, 1, 1.0f, timestamp);
        CHECK(log.GetTicks() == 1);
        CHECK(log.Cancels == 1);
        CHECK(log.Alarms == 0);
        CHECK(log.Destroyed == 1);
    }

    SUBCASE("cancel from an alarm")
    {
        clock.Start(new ActingCallback(log, started, ActingCallback::CancelSelf),
                    AlarmClock::DefaultGroup, NoTicks, 1.0f);
        Run(clock, 1, 1.0f, timestamp);
        CHECK(log.Alarms == 1);
        CHECK(log.Cancels == 1);
        CHECK(log.Destroyed == 1);
    }

    clock.CancelAll();
}
