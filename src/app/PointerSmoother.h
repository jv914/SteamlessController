#pragma once
#include <cmath>
#include <cstdint>

// Low-pass filter for a trackpad driving the pointer — the job Steam Input's
// "Smoothing" slider does.
//
// Movement goes into a backlog and each step pays out a share of it, which is
// the same thing as an exponential average of the finger's position. Two
// consequences matter:
//
//   - Jitter cancels. A tremor out and back mostly meets itself in the backlog
//     and never reaches the cursor.
//   - Distance does not change. Everything put in comes out, only later, so
//     smoothing never alters how far a swipe carries.
//
// The share depends on elapsed time rather than on the number of reports, so
// the setting feels the same over a cable, a receiver and Bluetooth, and a
// burst of reports arriving together is spread out instead of jumping.
//
// Knows nothing about Windows or the pad, so it can be checked on its own.
class PointerSmoother {
public:
    // How long the cursor trails a steadily moving finger. Zero is off.
    void SetTimeConstantMs(float ms) { m_tauMs = ms > 0.0f ? ms : 0.0f; }

    void Reset() { m_x = 0.0f; m_y = 0.0f; }
    bool Idle() const { return m_x == 0.0f && m_y == 0.0f; }

    // Adds this step's movement and returns what to move the cursor by, both in
    // pixels. dtMs is the time since the previous step.
    void Step(float dx, float dy, float dtMs, float& outX, float& outY) {
        m_x += dx;
        m_y += dy;

        // Turned off, including with a backlog still waiting: all of it, now.
        // The same once what is left is too small to see, or the tail would
        // never actually end.
        if (m_tauMs <= 0.0f
                || (std::fabs(m_x) < SETTLED_PX && std::fabs(m_y) < SETTLED_PX)) {
            outX = m_x;
            outY = m_y;
            Reset();
            return;
        }

        const float share = dtMs > 0.0f ? 1.0f - std::exp(-dtMs / m_tauMs) : 0.0f;
        outX = m_x * share;
        outY = m_y * share;
        m_x -= outX;
        m_y -= outY;
    }

private:
    static constexpr float SETTLED_PX = 0.02f;

    float m_tauMs = 0.0f;
    float m_x     = 0.0f;  // movement owed to the cursor
    float m_y     = 0.0f;
};
