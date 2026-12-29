#pragma once
// Bird’s Aren’t Real (3796B) · SilentZ870 · See Depot LICENSE and NOTICE.md.
#include <cstdint>

namespace lemlib::addons::stall_recovery {

struct Policy {
        std::uint32_t windowMs = 250;
        float minCommand = 38, minTravel = 0.35f, minTurnDeg = 3;
        std::uint32_t retryPauseMs = 0;
};
enum class Action { Idle, Drive, Pause, Retry, Stalled, TimedOut, Canceled, Invalid };

struct Decision {
        Action action;
        float left = 0, right = 0;
        std::uint32_t trajectoryMs = 0;
        unsigned retries = 0;
};

class Guard {
    public:
        bool start(std::uint32_t now, std::uint32_t timeout, Policy policy = {});
        Decision update(std::uint32_t now, float travel, float turnDeg, float left, float right);
        void cancel();
    private:
        Action state = Action::Idle;
        Policy policy {};
        bool watching = false;
        float startDistance = 0, startTurn = 0;
        std::uint32_t begin = 0, limit = 0, anchor = 0, pause = 0, lost = 0;
        unsigned retries = 0;
};

} // namespace lemlib::addons::stall_recovery
