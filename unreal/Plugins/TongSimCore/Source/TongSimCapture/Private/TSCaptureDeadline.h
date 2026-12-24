#pragma once

// Game-thread-only cadence for a bounded single-flight capture.
// A missed deadline remains due while the GPU is busy; no catch-up burst.
template <typename TCounter>
inline bool TSCaptureSingleFlightDue(double Now, double Interval, bool bPending,
    double& Last, double& Next, bool& bMissCounted, TCounter& Missed)
{
    if (Interval <= 0.0) { return false; }
    const bool bReset = Next < 0.0 || Now < Last;
    if (!bReset && Now < Next) { return false; }
    if (bPending)
    {
        if (!bMissCounted) { ++Missed; bMissCounted = true; }
        return false;
    }
    if (bReset || Now - Next >= Interval) { Next = Now; }
    Next += Interval;
    Last = Now;
    bMissCounted = false;
    return true;
}
