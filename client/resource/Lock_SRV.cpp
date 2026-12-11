#ifdef BOOST_EXPERMENTAL_SEMAPHORE
#include <boost/date_time/posix_time/posix_time.hpp>
#endif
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

void Lock_SRV::Semaphore::NotifyOne(std::mutex& mutex, std::condition_variable& cb, bool& unlocked)
{
    {
        std::lock_guard<std::mutex> lockGuard(mutex);
        unlocked = true;
    }
    cb.notify_one();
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
    if (notified) {
        unlocked = false;
    }
    return notified;
}

#ifdef BOOST_EXPERMENTAL_SEMAPHORE
void Lock_SRV::BoostUiThreadScheduler::NotifyOne()
{
    semaphore.post();
}

void Lock_SRV::BoostUiThreadScheduler::Wait()
{
    semaphore.wait();
}

bool Lock_SRV::BoostUiThreadScheduler::WaitFor(long timeout)
{
    boost::posix_time::ptime deadline =
        boost::posix_time::microsec_clock::universal_time() +
        boost::posix_time::milliseconds(timeout);
    return semaphore.timed_wait(deadline);
}
#endif

Lock_SRV::ByReferenceTest::ByReferenceTest()
{
}

void Lock_SRV::ByRefTest(ByReferenceTest& byRef)
{
    // Known information

    // C++ 11: "[this] {}", access anything is by reference
}
