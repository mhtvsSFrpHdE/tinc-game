#include "Lock_SRV.h"

void Lock_SRV::UiThreadScheduler::BackToPreviousThread()
{
    {
        std::lock_guard<std::mutex> lockGuard(mutex);
        unlocked = true;
    }
    cv.notify_one();
}

void Lock_SRV::UiThreadScheduler::Wait()
{
    std::unique_lock<std::mutex> ulock(mutex);
    cv.wait(ulock, [this] { return unlocked; });
    unlocked = false;
}

void Lock_SRV::Semaphore::Notify(std::mutex& mutex, std::condition_variable& cb, bool& unlocked)
{
    {
        std::lock_guard<std::mutex> lockGuard(mutex);
        unlocked = true;
    }
    cb.notify_all();
}

void Lock_SRV::Semaphore::Wait(std::mutex& mutex, std::condition_variable& cb, bool& unlocked)
{
    std::unique_lock<std::mutex> ulock(mutex);
    cb.wait(ulock, [&] { return unlocked; });
    unlocked = false;
}

bool Lock_SRV::Semaphore::WaitFor(std::mutex& mutex, std::condition_variable& cb, bool& unlocked,
    std::chrono::milliseconds timeout)
{
    std::unique_lock<std::mutex> ulock(mutex);
    bool notified = cb.wait_for(ulock, timeout, [&] { return unlocked; });
    unlocked = false;
    return notified;
}

Lock_SRV::ByReferenceTest::ByReferenceTest()
{
}

void Lock_SRV::ByRefTest(ByReferenceTest& byRef)
{
    // Known information

    // C++ 11: "[this] {}", access anything is by reference
}
