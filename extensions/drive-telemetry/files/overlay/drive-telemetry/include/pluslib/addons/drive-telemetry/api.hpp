#pragma once
// Bird’s Aren’t Real (3796B) · SilentZ870 · See Depot LICENSE and NOTICE.md.
#include <cstdint>
#include <array>
#include <atomic>
#include <cstdio>
#include <cmath>

namespace lemlib::addons::drive_telemetry {
enum class MotionResult {
    Idle,
    Running,
    Finished,
    Reached,
    TimedOut,
    Stalled,
    Canceled,
    ModeChanged,
    Invalid,
    MissedPose
};

struct Frame {
        std::uint32_t ms = 0, motion = 0;
        float x = 0, y = 0, heading = 0, forward = 0, turn = 0, left = 0, right = 0;
        float refX = NAN, refY = NAN, refHeading = NAN;
        float sigmaX = -1, sigmaY = -1, sigmaHeading = -1;
        MotionResult result = MotionResult::Running;
        unsigned retries = 0;
        std::uint8_t activeSensors = 0;
};

// One producer, one consumer. The producer never waits for file IO.
class Recorder {
    public:
        void enable(bool on = true);
        bool record(const Frame& sample);
        bool read(Frame& frame);

        std::uint32_t dropped() const { return lost.load(); }

        unsigned write(std::FILE* stream, unsigned limit = 64, bool header = false);
    private:
        static constexpr unsigned capacity = 256;
        std::array<Frame, capacity> frames {};
        std::atomic<unsigned> head {0}, tail {0}, lost {0};
        std::atomic<bool> enabled {false};
};

} // namespace lemlib::addons::drive_telemetry
