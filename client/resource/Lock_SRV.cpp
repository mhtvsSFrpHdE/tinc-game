#include <condition_variable>
#include <mutex>
#include "pch.h"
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

Lock_SRV::ByReferenceTest::ByReferenceTest()
{
}

void Lock_SRV::ByRefTest(ByReferenceTest& byRef)
{
    // Known information

    // C++ 11: "[this] {}", access anything is by reference
}
