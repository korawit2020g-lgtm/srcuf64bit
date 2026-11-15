#pragma once
#include "../Lib_Engine/Common/ClientFramePacing.h"

namespace ClientForegroundLimit
{
    // The release client always uses this built-in ceiling; no settings file is read.
    enum { FIXED_FPS = 60 };

    inline double SecondsNow()
    {
        static LARGE_INTEGER frequency = {0};
        static const BOOL available = ::QueryPerformanceFrequency(&frequency);
        LARGE_INTEGER counter;
        if (available && ::QueryPerformanceCounter(&counter))
            return static_cast<double>(counter.QuadPart) / static_cast<double>(frequency.QuadPart);
        return ::GetTickCount() * 0.001;
    }

    class Clock
    {
        double m_previous;
        double m_interval;
        bool m_armed;
    public:
        Clock() : m_previous(0.0), m_interval(1.0 / FIXED_FPS), m_armed(false) {}
        void Reset() { m_armed = false; }
        double Remaining(double now) const
        {
            if (!m_armed || now < m_previous) return 0.0;
            const double remaining = m_previous + m_interval - now;
            return remaining > 0.0 ? remaining : 0.0;
        }
        void Record(double now)
        {
            m_previous = m_armed ? ClientFramePacing::AdvanceFrameTime(now, m_previous, m_interval) : now;
            m_armed = true;
        }
    };
}
