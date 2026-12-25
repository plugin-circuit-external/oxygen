#pragma once

#include <JuceHeader.h>
#include <coroutine>
#include <exception>
#include <optional>
#include <utility>
#include <vector>

namespace oxygen
{
    // The analysis, written once for a thread and for a message loop: a function returning Steps<T> can
    // pause at its cancellation checkpoints. finish() runs it to the end, advance() until a given time.
    // The order of the calculations is the same for both. Destroying it cancels it and everything it called.
    struct PausedSteps
    {
        double pauseAt = 0.0;                          // juce::Time::getMillisecondCounterHiRes(), 0 never pauses
        std::vector<std::coroutine_handle<>> waiting;  // the paused function, then its callers
    };

    struct StepsPromise
    {
        PausedSteps own;
        PausedSteps* paused = &own; // that of the outermost caller
        std::exception_ptr error;

        std::suspend_always initial_suspend() noexcept { return {}; }
        std::suspend_always final_suspend() noexcept { return {}; }
        void unhandled_exception() noexcept { error = std::current_exception(); }
    };

    template <class T>
    struct StepsResult : StepsPromise
    {
        std::optional<T> value;
        void return_value(T result) { value.emplace(std::move(result)); }
        T take() { return std::move(*value); }
    };

    template <>
    struct StepsResult<void> : StepsPromise
    {
        void return_void() noexcept {}
        void take() noexcept {}
    };

    template <class T>
    class [[nodiscard]] Steps
    {
    public:
        struct promise_type : StepsResult<T>
        {
            Steps get_return_object() { return Steps(std::coroutine_handle<promise_type>::from_promise(*this)); }
        };

        Steps(Steps&& other) noexcept : handle(std::exchange(other.handle, {})) {}
        Steps& operator=(Steps&&) = delete;
        ~Steps() { if (handle) handle.destroy(); }

        // True when it has ended
        bool advance(double pauseAt = 0.0)
        {
            auto& own = handle.promise().own;
            own.pauseAt = pauseAt;
            auto waiting = std::exchange(own.waiting, {});
            if (waiting.empty())
                waiting.push_back(handle);
            for (auto next = waiting.begin(); next != waiting.end(); ++next)
            {
                next->resume();
                if (!next->done())
                {
                    own.waiting.insert(own.waiting.end(), next + 1, waiting.end());
                    return false;
                }
            }
            return true;
        }

        T finish()
        {
            advance();
            return await_resume();
        }

        bool await_ready() const noexcept { return false; }

        template <class Caller>
        bool await_suspend(std::coroutine_handle<Caller> caller)
        {
            auto* paused = handle.promise().paused = caller.promise().paused;
            handle.resume();
            if (handle.done())
                return false;
            paused->waiting.push_back(caller);
            return true;
        }

        T await_resume()
        {
            if (handle.promise().error)
                std::rethrow_exception(handle.promise().error);
            return handle.promise().take();
        }

    private:
        explicit Steps(std::coroutine_handle<promise_type> h) : handle(h) {}
        std::coroutine_handle<promise_type> handle;
    };

    struct Checkpoint
    {
        bool await_ready() const noexcept { return false; }

        template <class Caller>
        bool await_suspend(std::coroutine_handle<Caller> caller)
        {
            auto& paused = *caller.promise().paused;
            if (paused.pauseAt <= 0.0 || juce::Time::getMillisecondCounterHiRes() < paused.pauseAt)
                return false;
            paused.waiting.push_back(caller);
            return true;
        }

        void await_resume() const noexcept {}
    };
}
