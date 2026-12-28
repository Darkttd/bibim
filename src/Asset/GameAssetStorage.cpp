#include <Bibim/Config.h>
#include <Bibim/GameAssetStorage.h>
#include <Bibim/Assert.h>
#include <Bibim/AssetProvider.h>
#include <Bibim/AutoLocker.h>
#include <Bibim/AssetLoadingTask.h>
#include <Bibim/Clock.h>
#include <Bibim/GameAsset.h>
#include <Bibim/Stream.h>
#include <algorithm>

namespace Bibim
{
    const GameAssetPtr GameAssetStorage::BadAsset = new GameAsset();

    GameAssetStorage::GameAssetStorage()
        : modules(nullptr)
    {
    }

    GameAssetStorage::GameAssetStorage(GameModuleTree* modules)
        : modules(modules)
    {
    }

    GameAssetStorage::~GameAssetStorage()
    {
        loadingThread.RequestClose();
        loadingThread.Join();
    }

    Stream* GameAssetStorage::Open(const String& name)
    {
        for (ProviderCollection::const_iterator it = providers.begin(); it != providers.end(); ++it)
        {
            Stream* stream = (*it)->Open(name);
            if (stream && stream->CanRead())
                return stream;
            else
                delete stream;
        }

        return nullptr;
    }

    bool GameAssetStorage::Preload(const String& name)
    {
        {
            BBAutoLock(assetsLock);
            AssetTable::iterator it = assets.find(name);
            if (it != assets.end() && (*it).second != BadAsset)
                return true;

            // The loading thread may finish the task before Preload returns.
            assets[name] = GameAssetPtr();
        }

        for (ProviderCollection::const_iterator it = providers.begin(); it != providers.end(); ++it)
        {
            if ((*it)->Preload(name))
                return true;
        }

        BBAutoLock(assetsLock);
        AssetTable::iterator it = assets.find(name);
        if (it != assets.end() && (*it).second == nullptr)
            assets.erase(it);

        return false;
    }

    GameAsset* GameAssetStorage::Load(const String& name)
    {
        {
            BBAutoLock(assetsLock);
            AssetTable::iterator it = assets.find(name);
            if (it != assets.end())
            {
                GameAsset* result = (*it).second;
                if (result == BadAsset)
                {
                    assets.erase(it);
                    return nullptr;
                }
                else
                    return result;
            }
        }

        GameAssetPtr asset = LoadNew(name);
        if (asset == nullptr)
            return nullptr;

        BBAutoLock(assetsLock);
        GameAssetPtr& entry = assets[name];
        // The other thread may have loaded the same asset.
        if (entry == nullptr || entry == BadAsset)
            entry = asset;

        return entry;
    }

    void GameAssetStorage::Store(const String& name, GameAsset* asset)
    {
        if (name.IsEmpty() || asset == nullptr)
            return;

        // BBAssertDebug(FindName(asset) == String::Empty);

        // 주의
        // 기존에 있던 애셋이 완전히 삭제될 경우 다른 쓰레드에서 로딩중인 애셋에서 메모리 접근 에러가 날 수 있습니다.
        // 지금은 머리가 아파서 나중으로 미룹니다. (2013.03.18 11:57 PM)
        GameAssetPtr replaced;
        BBAutoLock(assetsLock);
        GameAssetPtr& entry = assets[name];
        replaced = entry;
        entry = asset;
    }

    void GameAssetStorage::Restore()
    {
        const AssetTable current = GetAssets();
        for (AssetTable::const_iterator it = current.begin(); it != current.end(); ++it)
        {
            if ((*it).second && (*it).second->GetStatus() == GameAsset::DirtyStatus)
            {
                const String& name = (*it).first;
                GameAsset* asset = (*it).second;
                asset->SetStatus(GameAsset::LoadingStatus);

                bool restoring = false;
                for (ProviderCollection::const_iterator it = providers.begin(); it != providers.end(); ++it)
                {
                    if ((*it)->Restore(name, asset))
                    {
                        restoring = true;
                        break;
                    }
                }

                if (restoring == false)
                    asset->SetStatus(GameAsset::DirtyStatus);
            }
        }
    }

    void GameAssetStorage::Reset()
    {
        loadingThread.RequestClose();
        loadingThread.Join();
        loadingThread.DeleteTasks();
        {
            AssetTable removed;
            BBAutoLock(assetsLock);
            assets.swap(removed);
        }
        loadingThread.Start();
    }

    void GameAssetStorage::RunLoadingTasks()
    {
#       if (defined(BIBIM_PLATFORM_UNIX))
        // Loading tasks make GL calls, which need the main thread's context on GLES.
        static const int64 TimePerCall = 5000;
        const int64 end = Clock::GetCurrentMicroSeconds() + TimePerCall;
        while (loadingThread.RunNextTask() && Clock::GetCurrentMicroSeconds() < end)
        {
        }
#       endif
    }

    void GameAssetStorage::CollectGarbage()
    {
        // Deleting an asset can leave the assets it used without other users.
        std::vector<GameAssetPtr> garbage;
        do
        {
            garbage.clear();

            BBAutoLock(assetsLock);
            for (AssetTable::iterator it = assets.begin(); it != assets.end();)
            {
                if ((*it).second.GetReferenceCount() == 1)
                {
                    garbage.push_back((*it).second);
                    assets.erase(it++);
                }
                else
                    ++it;
            }
        } while (garbage.empty() == false);
    }

    String GameAssetStorage::FindName(GameAsset* value) const
    {
        BBAutoLock(assetsLock);
        for (AssetTable::const_iterator it = assets.begin(); it != assets.end(); ++it)
        {
            if ((*it).second == value)
                return (*it).first;
        }

        return String::Empty;
    }

    GameAssetStorage::AssetTable GameAssetStorage::GetAssets() const
    {
        BBAutoLock(assetsLock);
        return assets;
    }

    void GameAssetStorage::OnStatusChanged(Status /*old*/)
    {
    }

    GameAsset* GameAssetStorage::LoadNew(const String& name)
    {
        for (ProviderCollection::const_iterator it = providers.begin(); it != providers.end(); ++it)
        {
            if (GameAsset* asset = (*it)->Load(name))
                return asset;
        }

        return nullptr;
    }

    void GameAssetStorage::AddFirst(AssetLoadingTask* item)
    {
        loadingThread.AddFirst(item);
    }

    void GameAssetStorage::AddLast(AssetLoadingTask* item)
    {
        loadingThread.AddLast(item);
    }

    void GameAssetStorage::Add(AssetProvider* item)
    {
        BBAssertDebug(std::find(providers.begin(), providers.end(), item) == providers.end());

        providers.push_back(item);
        Reorder();
    }

    void GameAssetStorage::Remove(AssetProvider* item)
    {
        ProviderCollection::iterator it = std::find(providers.begin(), providers.end(), item);
        BBAssertDebug(it != providers.end());

        providers.erase(it);
    }

    struct AssetProviderComparer
    {
        bool operator () (const AssetProvider* a, const AssetProvider* b) const
        {
            return a->GetPriority() < b->GetPriority();
        }
    };

    void GameAssetStorage::Reorder()
    {
        std::sort(providers.begin(), providers.end(), AssetProviderComparer());
    }

    void GameAssetStorage::SetAsset(const String& name, GameAsset* asset)
    {
        if (asset == nullptr)
            asset = BadAsset;

        GameAssetPtr replaced;
        BBAutoLock(assetsLock);

        // A failed preload must not replace an asset stored in the meantime.
        if (asset == BadAsset)
        {
            AssetTable::iterator it = assets.find(name);
            if (it == assets.end() || (*it).second)
                return;
        }

        GameAssetPtr& entry = assets[name];
        replaced = entry;
        entry = asset;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////

    GameAssetStorage::LoadingStatus::LoadingStatus()
        : TotalBytes(0),
          LoadedBytes(0),
          CurrentTaskTotalBytes(0),
          CurrentTaskLoadedBytes(0)
    {
    }

    GameAssetStorage::LoadingStatus::LoadingStatus(int totalBytes, int loadedBytes,
                                                   int taskTotalBytes, int taskLoadedBytes, const String& taskName)
        : TotalBytes(totalBytes),
          LoadedBytes(loadedBytes),
          CurrentTaskTotalBytes(taskTotalBytes),
          CurrentTaskLoadedBytes(taskLoadedBytes),
          CurrentTaskName(taskName)
    {
    }

    GameAssetStorage::LoadingStatus::LoadingStatus(const LoadingStatus& original)
        : TotalBytes(original.TotalBytes),
          LoadedBytes(original.LoadedBytes),
          CurrentTaskTotalBytes(original.CurrentTaskTotalBytes),
          CurrentTaskLoadedBytes(original.CurrentTaskLoadedBytes),
          CurrentTaskName(original.CurrentTaskName)
    {
    }

    GameAssetStorage::LoadingStatus& GameAssetStorage::LoadingStatus::operator = (const LoadingStatus& right)
    {
        TotalBytes = right.TotalBytes;
        LoadedBytes = right.LoadedBytes;
        CurrentTaskTotalBytes = right.CurrentTaskTotalBytes;
        CurrentTaskLoadedBytes = right.CurrentTaskLoadedBytes;
        CurrentTaskName = right.CurrentTaskName;
        return *this;
    }

    bool GameAssetStorage::LoadingStatus::operator == (const LoadingStatus& right) const
    {
        return (TotalBytes == right.TotalBytes &&
                LoadedBytes == right.LoadedBytes &&
                CurrentTaskTotalBytes == right.CurrentTaskTotalBytes &&
                CurrentTaskLoadedBytes == right.CurrentTaskLoadedBytes &&
                CurrentTaskName == right.CurrentTaskName);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////

    GameAssetStorage::LoadingThread::LoadingThread()
        : currentTask(nullptr),
          totalBytes(0),
          loadedBytes(0),
          closed(false)
    {
        Start();
    }

    GameAssetStorage::LoadingThread::~LoadingThread()
    {
        DeleteTasks();
    }

    void GameAssetStorage::LoadingThread::DeleteTasks()
    {
        TaskQueue temporaryQueue;
        {
            BBAutoLock(taskQueueLock);
            taskQueue.swap(temporaryQueue);
        }

        for (TaskQueue::const_iterator it = temporaryQueue.begin(); it != temporaryQueue.end(); ++it)
            delete (*it);

        totalBytes = 0;
        loadedBytes = 0;
    }

    void GameAssetStorage::LoadingThread::Start()
    {
        closed = false;
#       if (!defined(BIBIM_PLATFORM_UNIX))
        Thread::Start();
#       endif
    }

    void GameAssetStorage::LoadingThread::AddFirst(AssetLoadingTask* item)
    {
        totalBytes += item->GetTotalBytes();
        AutoLocker locker(taskQueueLock);
        taskQueue.push_front(item);
    }

    void GameAssetStorage::LoadingThread::AddLast(AssetLoadingTask* item)
    {
        totalBytes += item->GetTotalBytes();
        AutoLocker locker(taskQueueLock);
        taskQueue.push_back(item);
    }

    void GameAssetStorage::LoadingThread::RequestClose()
    {
        closed = true;
        if (currentTask)
            currentTask->Cancel();
    }

    void GameAssetStorage::LoadingThread::ResetBackgroundLoadingStatus()
    {
        totalBytes = 0;
        loadedBytes = 0;

        if (taskQueue.empty() == false)
        {
            BBAutoLock(taskQueueLock);
            BBAutoLock(currentTaskLock);

            for (TaskQueue::const_iterator it = taskQueue.begin(); it != taskQueue.end(); ++it)
                totalBytes += (*it)->GetTotalBytes();
        }
    }

    GameAssetStorage::LoadingStatus GameAssetStorage::LoadingThread::GetBackgroundLoadingStatus()
    {
        LoadingStatus result;
        
        if (currentTask)
        {
            BBAutoLock(currentTaskLock);
            result.CurrentTaskTotalBytes = currentTask->GetTotalBytes();
            result.CurrentTaskLoadedBytes = currentTask->GetLoadedBytes();
            result.CurrentTaskName = currentTask->GetName();
        }

        result.TotalBytes = totalBytes;
        result.LoadedBytes = loadedBytes + result.CurrentTaskLoadedBytes;

        return result;
    }

    bool GameAssetStorage::LoadingThread::RunNextTask()
    {
        if (taskQueue.empty())
            return false;

        AssetLoadingTask* task = nullptr;
        {
            BBAutoLock(taskQueueLock);
            task = taskQueue.front();
            taskQueue.pop_front();
        }

        currentTask = task;
        task->Execute();

        {
            BBAutoLock(currentTaskLock);
            currentTask = nullptr;
        }

        loadedBytes += task->GetTotalBytes();

        delete task;
        return true;
    }

    void GameAssetStorage::LoadingThread::OnWork()
    {
        while (closed == false)
        {
            RunNextTask();
            Thread::Sleep();
        }
    }
}
