//
#include "Recluse/Threading/ThreadPool.hpp"

#include <thread>

namespace Recluse {


U32 ThreadPool::threadEntryTask(void* payload)
{
    // Entry point of a worker thread, that begins to 
    // query for any tasks it needs to do.
    Worker* worker = static_cast<Worker*>(payload);
    if (!worker)
    {
        return RecluseResult_Failed;
    }

    // Initialize the worker's status and id.
    {
        ScopedCriticalSection lock(worker->section);
        worker->status = ThreadPool::Status_Running;
        worker->workerId = getCurrentThreadId();
    }

    // Check and loop while we aren't signaled to stop.
    while (!(worker->getSignals() & ThreadPool::Signal_Stop))
    {
        // Try to pull the next task.
        ThreadTask task = worker->nextTask();
        if (task)
        {
            task();
        }
        else
        {
            std::this_thread::yield();
        }
    }

    {
        ScopedCriticalSection lock(worker->section);
        worker->status = ThreadPool::Status_Stopped;
    }
    return RecluseResult_Ok;
}

ThreadPool::ThreadPool(U32 numWorkers)
{
    m_threadWorkers.resize(numWorkers);
    m_taskCs.initialize();
}


ThreadPool::~ThreadPool()
{
    // Need to clean up.
    stop();
    if (m_taskCs.isInitialized())
        m_taskCs.release();
}


void ThreadPool::start()
{
    uint index = 0;
    for (auto& worker : m_threadWorkers)
    {
        worker = Worker(m_taskCs, this, index++);
        // Pass on this thread pool.
        worker.thread.payload = (void*)&worker;
        createThread(&worker.thread, threadEntryTask);
    }
    // Wait until all threads are initialized and idle.
    waitIdle();
}


void ThreadPool::stop()
{
    for (auto& worker : m_threadWorkers)
    {
        worker.signal(ThreadPool::Signal_Stop);
        worker.join();
    }
}


ResultCode ThreadPool::submitTaskInternal(ThreadTask job)
{
    ScopedCriticalSection _(m_taskCs);
    m_jobTasks.push_back(job);
    return RecluseResult_Ok;
}


ThreadTask ThreadPool::Worker::nextTask()
{
    ThreadTask task = nullptr;
    // Pick up the next front task, and remove from the queue.
    ScopedCriticalSection _(section);
    if (poolRef)
    {
        if (!poolRef->m_jobTasks.empty())
        {
            task = poolRef->m_jobTasks.front();
            poolRef->m_jobTasks.pop_front();
            status = ThreadPool::Status_Running;
        }
        else
        {
            status = ThreadPool::Status_Idle;
        }
    }
    return task;
}


void ThreadPool::Worker::join()
{
    joinThread(&thread);
}


void ThreadPool::waitIdle()
{
    while (true)
    {
        bool idle = true;
        {
            ScopedCriticalSection lock(m_taskCs);
            idle = m_jobTasks.empty();
            for (const auto& worker : m_threadWorkers)
            {
                if (worker.status != Status_Idle && worker.status != Status_Stopped)
                {
                    idle = false;
                    break;
                }
            }
        }
        if (idle)
            return;
        std::this_thread::yield();
    }
}

ThreadPool::ThreadPool(ThreadPool&& other) noexcept
{
    CriticalSection::Reference ref(other.m_taskCs);

    ref.enter();

    m_taskCs = std::move(other.m_taskCs);
    m_jobTasks = std::move(other.m_jobTasks);
    m_threadWorkers = std::move(other.m_threadWorkers);

    for (auto& it : m_threadWorkers)
    {
        it.poolRef = this;
    }

    ref.leave();
}

ThreadPool& ThreadPool::operator=(ThreadPool&& other) noexcept
{
    CriticalSection::Reference ref(other.m_taskCs);

    ref.enter();

    m_taskCs = std::move(other.m_taskCs);
    m_jobTasks = std::move(other.m_jobTasks);
    m_threadWorkers = std::move(other.m_threadWorkers);

    for (auto& it : m_threadWorkers)
    {
        it.poolRef = this;
    }

    ref.leave();

    return *this;
}
} // Recluse