#pragma once
// Bird’s Aren’t Real (3796B) · SilentZ870 · See Depot LICENSE and NOTICE.md.
#include <cstdint>

namespace lemlib::addons::ramsete {

struct Pose {
        float x, y, heading;
};

struct Reference {
        float x, y, heading, velocity, omega;
};

struct Config {
        float trackWidth, wheelSpeed = 48, b = 2, zeta = 0.7f, positionTolerance = 1, headingTolerance = 3;
        std::uint32_t settleMs = 100;
};
enum class State { Idle, Running, Reached, TimedOut, Canceled, Invalid };

struct Output {
        State state;
        float left = 0, right = 0;
};

class Tracker {
    public:
        bool start(Config config, std::uint32_t now, std::uint32_t timeout);
        Output update(std::uint32_t now, Pose actual, Reference reference, bool atEnd = false);
        void cancel();

        State state() const { return status; }
    private:
        State status = State::Idle;
        Config cfg {};
        std::uint32_t startMs = 0, limit = 0, since = 0;
        bool settling = false;
};

} // namespace lemlib::addons::ramsete
