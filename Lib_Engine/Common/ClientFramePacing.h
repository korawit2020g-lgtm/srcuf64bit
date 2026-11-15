#pragma once
#include <windows.h>

// Main/UI thread only. C++03-compatible; no global timer-resolution change.
namespace ClientFramePacing
{
    enum { BACKGROUND_TICK_MS = 20, MESSAGE_BATCH_LIMIT = 64, MESSAGE_BATCH_BUDGET_MS = 4 };

    class BackgroundClock
    {
        DWORD m_lastTick;
        bool m_armed;
    public:
        BackgroundClock() : m_lastTick(0), m_armed(false) {}
        void Reset() { m_armed = false; }
        void Record(DWORD now) { m_lastTick = now; m_armed = true; }
        DWORD Remaining(DWORD now) const
        {
            if (!m_armed) return 0;
            const DWORD elapsed = now - m_lastTick; // GetTickCount rollover is intentional.
            return elapsed >= BACKGROUND_TICK_MS ? 0 : BACKGROUND_TICK_MS - elapsed;
        }
    };

    inline DWORD TimeoutMilliseconds(double seconds)
    {
        if (!(seconds > 0.0)) return 0; // Also rejects NaN.
        if (seconds > 1.0) seconds = 1.0;
        const double milliseconds = seconds * 1000.0;
        DWORD timeout = static_cast<DWORD>(milliseconds);
        if (static_cast<double>(timeout) < milliseconds) ++timeout;
        return timeout ? timeout : 1;
    }

    inline double AdvanceFrameTime(double now, double previous, double interval)
    {
        // Keep the nominal cadence despite scheduler jitter. Never replay a long backlog.
        if (previous == 0.0 || now < previous || now >= previous + interval * 2.0)
            return now;
        return previous + interval;
    }

    class MessageWaiter
    {
        HANDLE m_timer;
        bool m_highResolution;
        MessageWaiter(const MessageWaiter&);
        MessageWaiter& operator=(const MessageWaiter&);
    public:
        explicit MessageWaiter(bool enableTimer = true, bool allowHighResolution = true)
            : m_timer(NULL), m_highResolution(false)
        {
            if (!enableTimer) return;
            typedef HANDLE (WINAPI *CreateTimerEx)(LPSECURITY_ATTRIBUTES, LPCWSTR, DWORD, DWORD);
            HMODULE kernel = ::GetModuleHandleA("kernel32.dll");
            CreateTimerEx createTimer = kernel ? reinterpret_cast<CreateTimerEx>(
                ::GetProcAddress(kernel, "CreateWaitableTimerExW")) : NULL;
            if (createTimer && allowHighResolution)
            {
                // Resolve dynamically: older Windows can use the ordinary timer path.
                m_timer = createTimer(NULL, NULL, 0x00000002,
                    TIMER_MODIFY_STATE | SYNCHRONIZE);
                m_highResolution = (m_timer != NULL);
            }
            if (!m_timer) m_timer = ::CreateWaitableTimer(NULL, FALSE, NULL);
        }
        ~MessageWaiter() { if (m_timer) ::CloseHandle(m_timer); }
        bool UsesHighResolutionTimer() const { return m_highResolution; }
        bool HasTimer() const { return m_timer != NULL; }

        DWORD Wait(double seconds)
        {
            const DWORD timeout = TimeoutMilliseconds(seconds);
            if (!timeout) return WAIT_TIMEOUT;
            DWORD result = WAIT_FAILED;
            if (m_timer)
            {
                if (seconds > 1.0) seconds = 1.0;
                LARGE_INTEGER due;
                LONGLONG ticks = static_cast<LONGLONG>(seconds * 10000000.0);
                due.QuadPart = -(ticks > 0 ? ticks : 1);
                if (::SetWaitableTimer(m_timer, &due, 0, NULL, NULL, FALSE))
                {
                    result = ::MsgWaitForMultipleObjectsEx(1, &m_timer, timeout + 10,
                        QS_ALLINPUT, MWMO_INPUTAVAILABLE);
                    ::CancelWaitableTimer(m_timer);
                }
            }
            if (result == WAIT_FAILED)
            {
                result = ::MsgWaitForMultipleObjectsEx(0, NULL, timeout,
                    QS_ALLINPUT, MWMO_INPUTAVAILABLE);
                if (result == WAIT_FAILED) ::Sleep(timeout); // Never fall back to a hot loop.
            }
            return result;
        }
    };

    inline MessageWaiter& MainThreadWaiter()
    {
        static MessageWaiter waiter;
        return waiter;
    }

    inline void WaitForMessages(double seconds) { MainThreadWaiter().Wait(seconds); }
}
