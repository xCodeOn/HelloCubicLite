# Countdown timer host test

Run `test/timer_host/run.sh` (C++17 compiler required). It compiles the exact
firmware implementation in `src/app/Timer.cpp`, with ASAN and UBSAN, without
Arduino mocks: the application passes a monotonic 32-bit millisecond timestamp.

Tests verify state/action guards, default configuration, 1-second to 3-hour
duration limits, pause/resume at exact millisecond precision, rounding the
display to the next whole second, timeline replacement on explicit start,
one-time completion transition, reset, and 10,000 deterministic randomized
start/pause/resume timelines that include wraparound.

The timer uses neither a network clock nor heap allocation. It has no hardware
buzzer output and running/paused state is not persisted on restart. The firmware
may retain a configured duration in its normal settings, separately from this
module. The device loop must call `update(millis())` regularly; the supported
maximum interval is much shorter than the 49-day millisecond wrap period.
