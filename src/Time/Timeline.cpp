#include <Bibim/Config.h>
#include <Bibim/Timeline.h>
#include <Bibim/Assert.h>
#include <Bibim/IUpdateable.h>
#include <Bibim/Math.h>
#include <algorithm>

namespace Bibim
{
    Timeline::Timeline()
        : speed(1.0f)
    {
    }

    Timeline::~Timeline()
    {
        for (ItemCollection::iterator it = items.begin(); it != items.end(); ++it)
            (*it)->OnTimelineDestroyed();
    }

    void Timeline::Update(float dt, int timestamp)
    {
        if (GetSpeed() == 0.0f ||
            GetStatus() != ActiveStatus ||
            Seal(timestamp))
            return;

        const int count = static_cast<int>(items.size());
        temporaryItems.resize(count);
        temporaryObjects.resize(count);
        for (int i = 0; i < count; i++)
        {
            temporaryItems[i] = items[i];
            temporaryObjects[i] = objects[i];
        }

        dt *= GetSpeed();
        for (ItemCollection::iterator it = temporaryItems.begin(); it != temporaryItems.end(); ++it)
        {
            if ((*it))
                (*it)->Update(dt, timestamp);
        }

        temporaryObjects.clear();
        temporaryItems.clear();
    }

    void Timeline::Add(IUpdateable* item)
    {
        Add(item, nullptr);
    }

    void Timeline::Add(IUpdateable* item, SharedObject* object)
    {
        if (item == nullptr)
            return;

        BBAssertDebug(Contains(item) == false);

        items.push_back(item);
        objects.push_back(object);
    }

    bool Timeline::Remove(IUpdateable* item)
    {
        ItemCollection::iterator it = std::find(items.begin(), items.end(), item);
        if (it == items.end())
            return false;

        RemoveAt(static_cast<int>(std::distance(items.begin(), it)));
        return true;
    }

    void Timeline::RemoveAt(int index)
    {
        BBAssert(0 <= index && index < static_cast<int>(items.size()));

        IUpdateable* item = items[index];
        items.erase(items.begin() + index);
        objects.erase(objects.begin() + index);

        const int count = static_cast<int>(temporaryItems.size());
        for (int i = index; i < count; i++)
        {
            if (temporaryItems[i] == item)
            {
                temporaryItems[i] = nullptr;
                break;
            }
        }
    }

    void Timeline::Clear()
    {
        items.clear();
        objects.clear();
        std::fill(temporaryItems.begin(), temporaryItems.end(), static_cast<IUpdateable*>(nullptr));
    }

    bool Timeline::Contains(IUpdateable* item) const
    {
        return std::find(items.begin(), items.end(), item) != items.end();
    }
    
    void Timeline::SetSpeed(float value)
    {
        speed = Math::Max(value, 0.0f);
    }
}
