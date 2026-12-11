#pragma once
#include <mutex>
#include <condition_variable>
#include <chrono>
#ifdef BOOST_EXPERMENTAL_SEMAPHORE
#include <boost/interprocess/sync/interprocess_semaphore.hpp>
#endif

namespace Lock_SRV
{
    /// <summary>
    /// Ask UI thread do things and wait for done
    /// 
    /// "Unlock mutex from another thread", which is normally undefined behavior
    /// by using condition_variable
    /// </summary>
    class UiThreadScheduler
    {
    public:
        UiThreadScheduler() {}
        UiThreadScheduler(const UiThreadScheduler&) = delete;
        UiThreadScheduler& operator=(const UiThreadScheduler&) = delete;

        void BackToPreviousThread();
        void Wait();

    private:
        std::mutex mutex;
        std::condition_variable cv;
        bool unlocked = false;
    };

#ifdef BOOST_EXPERMENTAL_SEMAPHORE
    class BoostUiThreadScheduler {
        BoostUiThreadScheduler() {}
        BoostUiThreadScheduler(const UiThreadScheduler&) = delete;
        BoostUiThreadScheduler& operator=(const UiThreadScheduler&) = delete;
        void NotifyOne();
        void Wait();
        bool WaitFor(long timeout);
    private:
        boost::interprocess::interprocess_semaphore semaphore{ 0 };
    };
#endif

    /// <summary>
    /// Implement <semaphore> in C++ 11
    /// Or called how to use condition_variable correctly
    /// 
    /// Create 3 variable at once
    ///     std::mutex featureNameMutex;
    ///     std::condition_variable featureNameCv;
    ///     bool featureNameUnlocked = false;
    /// Then using condition_variable functions
    ///     Semaphore::Wait(featureNameMutex, featureNameCv, featureNameUnlocked)    // <- Block, until...
    ///     Semaphore::Notify(featureNameMutex, featureNameCv, featureNameUnlocked)    // <- Called in another thread cause Wait to return
    /// </summary>
    namespace Semaphore {
        void NotifyOne(std::mutex& mutex, std::condition_variable& cb, bool& unlocked);
        void Wait(std::mutex& mutex, std::condition_variable& cb, bool& unlocked);
        bool WaitFor(std::mutex& mutex, std::condition_variable& cb, bool& unlocked,
            std::chrono::milliseconds timeout);
    }

    class ByReferenceTest {
    public:
        ByReferenceTest();
        ByReferenceTest(const ByReferenceTest&) = delete; // Delete copy constructor
        ByReferenceTest& operator=(const ByReferenceTest&) = delete; // Delete copy assignment operator
    };
    /// <summary>
    /// Test your lambda is capture by reference or by value
    /// Create ByReferenceTest as object, later pass it to ByRefTest function inside lambda
    /// If any copy happens, you'll receive a compiler error
    /// 
    /// See function definition for more
    /// </summary>
    void ByRefTest(ByReferenceTest& byRef);
};
