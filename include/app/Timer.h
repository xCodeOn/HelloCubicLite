// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <stdint.h>

// Single-loop, monotonic countdown. No dynamic allocation, wall-clock dependency,
// or flash writes. Running state is deliberately not restored after reboot.
class CountdownTimer {
public:
    enum class State : uint8_t { Idle, Running, Paused, Finished };
    static constexpr uint32_t MinSeconds = 1;
    static constexpr uint32_t MaxSeconds = 3u*60u*60u;
    static constexpr uint32_t DefaultSeconds = 5u*60u;

    // Select duration without starting; valid while idle. Start always starts
    // a new interval. Resume continues a paused interval without rounding.
    bool setDuration(uint32_t seconds) noexcept;
    bool start(uint32_t seconds, uint32_t now) noexcept;
    bool pause(uint32_t now) noexcept;
    bool resume(uint32_t now) noexcept;
    void reset() noexcept;
    // Call on the regular device loop and before an API snapshot.
    void update(uint32_t now) noexcept;

    State state() const noexcept { return status; }
    const char* stateName() const noexcept;
    uint32_t durationSeconds() const noexcept { return duration/1000u; }
    uint32_t remainingMs(uint32_t now) const noexcept;
    uint32_t remainingSeconds(uint32_t now) const noexcept;
    uint32_t generation() const noexcept { return revision; }
    bool completed() const noexcept { return status==State::Finished; }

private:
    uint32_t duration = DefaultSeconds*1000u;
    uint32_t held = DefaultSeconds*1000u;
    uint32_t epoch = 0;
    uint32_t revision = 0;
    State status = State::Idle;
    static bool valid(uint32_t seconds) noexcept {
        return seconds >= MinSeconds && seconds <= MaxSeconds;
    }
};

extern CountdownTimer countdownTimer;
