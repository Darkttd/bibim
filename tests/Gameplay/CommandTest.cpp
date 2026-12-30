// Tests for Command, RestorableCommand, BatchCommand and CommandQueue.
//
// Test cases state the intended behavior. A case marked doctest::should_fail
// documents a known bug: it is expected to fail until the bug is fixed, and then
// the marker must be removed (doctest reports a should_fail case that passes).
//
// Not covered here:
// - BatchCommand with commands: its destructor and SetCommands delete objects
//   that its CommandPtr elements still own (heap-use-after-free).
#include <Bibim/Config.h>
#include <Bibim/BatchCommand.h>
#include <Bibim/Command.h>
#include <Bibim/CommandQueue.h>
#include <Bibim/RestorableCommand.h>
#include <Bibim/Timeline.h>
#include <doctest.h>

using namespace Bibim;

namespace
{
    class CountingCommand : public Command
    {
        public:
            CountingCommand(int& executions, bool* destroyed = nullptr)
                : executions(executions),
                  destroyed(destroyed)
            {
            }

            virtual ~CountingCommand()
            {
                if (destroyed)
                    *destroyed = true;
            }

            virtual void Execute()
            {
                executions++;
            }

        private:
            int& executions;
            bool* destroyed;
    };

    class CountingRestorableCommand : public RestorableCommand
    {
        public:
            CountingRestorableCommand()
                : executions(0),
                  undos(0)
            {
            }

            virtual void Execute()
            {
                executions++;
            }

            virtual void Undo()
            {
                undos++;
            }

            int GetExecutions() const
            {
                return executions;
            }

            int GetUndos() const
            {
                return undos;
            }

        private:
            int executions;
            int undos;
    };
}

TEST_CASE("Command is not restorable")
{
    int executions = 0;
    CommandPtr command = new CountingCommand(executions);
    CHECK_FALSE(command->IsRestorable());
}

TEST_CASE("RestorableCommand can undo and redo, and Redo executes it again")
{
    SharedPointer<CountingRestorableCommand> command = new CountingRestorableCommand();
    CHECK(command->IsRestorable());
    CHECK(command->CanUndo());
    CHECK(command->CanRedo());

    command->Execute();
    command->Undo();
    command->Redo();
    CHECK(command->GetExecutions() == 2);
    CHECK(command->GetUndos() == 1);
}

TEST_CASE("Empty BatchCommand does nothing and can undo and redo")
{
    BatchCommandPtr batch = new BatchCommand();
    CHECK(batch->GetCommands().empty());
    CHECK(batch->IsRestorable());
    CHECK(batch->CanUndo());
    CHECK(batch->CanRedo());

    batch->Execute();
    batch->Undo();
    batch->Redo();
}

TEST_CASE("CommandQueue executes a command and records it with the current time and frame")
{
    CommandQueue queue;
    CHECK(queue.GetEvents().empty());

    int executions = 0;
    Command* first = new CountingCommand(executions);
    queue.Execute(first);
    CHECK(executions == 1);

    queue.Update(0.25f, 1);
    queue.Update(0.5f, 2);

    Command* second = new CountingCommand(executions);
    queue.Execute(second);
    CHECK(executions == 2);

    REQUIRE(queue.GetEvents().size() == 2);
    const CommandQueue::Event& firstEvent = queue.GetEvents().front();
    CHECK(firstEvent.GetTime() == 0.0f);
    CHECK(firstEvent.GetFrame() == 0);
    CHECK(firstEvent.GetCommand() == first);

    const CommandQueue::Event& secondEvent = queue.GetEvents().back();
    CHECK(secondEvent.GetTime() == 0.75f);
    CHECK(secondEvent.GetFrame() == 2);
    CHECK(secondEvent.GetCommand() == second);
}

TEST_CASE("CommandQueue records commands of one frame in execution order")
{
    CommandQueue queue;
    queue.Update(0.5f, 1);

    int executions = 0;
    Command* first = new CountingCommand(executions);
    Command* second = new CountingCommand(executions);
    queue.Execute(first);
    queue.Execute(second);

    REQUIRE(queue.GetEvents().size() == 2);
    const CommandQueue::Event& firstEvent = queue.GetEvents().front();
    const CommandQueue::Event& secondEvent = queue.GetEvents().back();
    CHECK(firstEvent.GetCommand() == first);
    CHECK(secondEvent.GetCommand() == second);
    CHECK(firstEvent.GetTime() == secondEvent.GetTime());
    CHECK(firstEvent.GetFrame() == secondEvent.GetFrame());
}

TEST_CASE("CommandQueue ignores a null command")
{
    CommandQueue queue;
    queue.Execute(nullptr);
    CHECK(queue.GetEvents().empty());
}

TEST_CASE("CommandQueue::Reset sets the time and frame of later events")
{
    CommandQueue queue;
    int executions = 0;

    queue.Reset(10.0f, 600);
    queue.Execute(new CountingCommand(executions));
    queue.Update(0.5f, 1);
    queue.Execute(new CountingCommand(executions));

    queue.Reset();
    queue.Execute(new CountingCommand(executions));

    REQUIRE(queue.GetEvents().size() == 3);
    CommandQueue::EventCollection::const_iterator it = queue.GetEvents().begin();
    CHECK(it->GetTime() == 10.0f);
    CHECK(it->GetFrame() == 600);
    ++it;
    CHECK(it->GetTime() == 10.5f);
    CHECK(it->GetFrame() == 601);
    ++it;
    CHECK(it->GetTime() == 0.0f);
    CHECK(it->GetFrame() == 0);
}

TEST_CASE("CommandQueue keeps its commands alive until it is destroyed")
{
    int executions = 0;
    bool destroyed = false;
    {
        CommandQueue queue;
        queue.Execute(new CountingCommand(executions, &destroyed));
        CHECK_FALSE(destroyed);
    }
    CHECK(destroyed);
}

TEST_CASE("CommandQueue on a timeline counts one frame per timeline update and scaled time")
{
    Timeline timeline;
    timeline.SetSpeed(2.0f);
    CommandQueue* queue = new CommandQueue();
    queue->SetTimeline(&timeline);

    timeline.Update(0.25f, 1);
    timeline.Update(0.25f, 2);

    int executions = 0;
    queue->Execute(new CountingCommand(executions));
    REQUIRE(queue->GetEvents().size() == 1);
    CHECK(queue->GetEvents().front().GetTime() == 1.0f);
    CHECK(queue->GetEvents().front().GetFrame() == 2);

    delete queue;
    CHECK(timeline.GetItems().empty());
}

TEST_CASE("CommandQueue::Event copies share the command and the last one releases it")
{
    int executions = 0;
    bool destroyed = false;
    {
        CommandPtr command = new CountingCommand(executions, &destroyed);

        CommandQueue::Event original(1.5f, 90, command);
        CommandQueue::Event copy(original);
        CHECK(copy.GetTime() == 1.5f);
        CHECK(copy.GetFrame() == 90);
        CHECK(copy.GetCommand() == command);

        CommandQueue::Event assigned(0.0f, 0, nullptr);
        assigned = original;
        CHECK(assigned.GetTime() == 1.5f);
        CHECK(assigned.GetFrame() == 90);
        CHECK(assigned.GetCommand() == command);

        command.Reset();
        CHECK_FALSE(destroyed);
    }
    CHECK(destroyed);
}
