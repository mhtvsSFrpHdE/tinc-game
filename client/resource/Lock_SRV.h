#pragma once
#include <mutex>
#include <condition_variable>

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
