#pragma once
// Example composition only. This file is never installed into a robot project.
// Bird’s Aren’t Real (3796B) · SilentZ870 · See Depot LICENSE and NOTICE.md.
#include "pluslib/addons/motion-profile/api.hpp"
#include "pluslib/addons/ramsete/api.hpp"
#include "pluslib/addons/stall-recovery/api.hpp"
#include "pluslib/addons/drive-telemetry/api.hpp"
#include "pluslib/addons/mcl/api.hpp"

namespace team_example {
namespace mp = lemlib::addons::motion_profile;
namespace rt = lemlib::addons::ramsete;
namespace sr = lemlib::addons::stall_recovery;
namespace dt = lemlib::addons::drive_telemetry;
namespace mc = lemlib::addons::mcl;
using Result = dt::MotionResult;

struct Observation {
        rt::Pose pose;
        // Cumulative signed encoder forward travel and unwrapped IMU turn, never field corrections.
        float forward, turn, leftSpeed, rightSpeed;
        float sigmaX = -1, sigmaY = -1, sigmaHeading = -1;
        std::uint8_t mask = 0;
};

struct Command {
        Result result;
        float left = 0, right = 0;
};

// One owner calls step every 10 ms and applies the returned commands to both motors.
// The profile must outlive the drive. Drain the recorder concurrently on a different task.
class Drive {
        const mp::Trajectory& path;
        rt::Tracker tracker;
        sr::Guard guard;
        dt::Recorder& recorder;
        Result state = Result::Idle;
        std::uint32_t motion = 0, startMs = 0, lost = 0;
        unsigned retries = 0;
        mp::WheelGains leftGains {}, rightGains {};
        float cap = 100;
    public:
        Drive(const mp::Trajectory& path, dt::Recorder& recorder)
            : path(path),
              recorder(recorder) {}

        bool start(std::uint32_t id, std::uint32_t now, std::uint32_t timeout, sr::Policy policy = {},
                   mp::WheelGains left = {}, mp::WheelGains right = {}, float maxCommand = 100) {
            state = Result::Invalid;
            if (!(path.duration() > 0) || !mp::commands(0, 0, 0, 0, 0, 0, left, right, maxCommand).valid ||
                !tracker.start({path.width(), path.wheelLimit()}, now, timeout) || !guard.start(now, timeout, policy))
                return false;
            motion = id;
            startMs = now;
            lost = retries = 0;
            leftGains = left;
            rightGains = right;
            cap = maxCommand;
            state = Result::Running;
            return true;
        }

        Command step(std::uint32_t now, const Observation& obs, bool enabled, bool canceled = false) {
            if (state != Result::Running) return {state};
            float t = (now - startMs - lost) * 0.001f;
            auto s = path.sample(t);
            auto emit = [&](Result result, float left = 0, float right = 0) {
                state = result;
                recorder.record({now, motion, obs.pose.x, obs.pose.y, obs.pose.heading, obs.forward, obs.turn, left,
                                 right, s.x, s.y, s.heading, obs.sigmaX, obs.sigmaY, obs.sigmaHeading, state, retries,
                                 obs.mask});
                return Command {result, left, right};
            };
            if (!enabled || canceled) {
                tracker.cancel();
                guard.cancel();
                return emit(enabled ? Result::Canceled : Result::ModeChanged);
            }
            const auto desired =
                tracker.update(now, obs.pose, {s.x, s.y, s.heading, s.velocity, s.omega}, t >= path.duration());
            if (desired.state == rt::State::Reached) return emit(Result::Reached);
            if (desired.state == rt::State::TimedOut) return emit(Result::TimedOut);
            if (desired.state != rt::State::Running) return emit(Result::Invalid);
            const auto next = path.sample(t + .01f);
            float accel = (next.velocity - s.velocity) * 100, turnAccel = (next.omega - s.omega) * 50 * path.width();
            auto effort = mp::commands(desired.left, desired.right, accel + turnAccel, accel - turnAccel, obs.leftSpeed,
                                       obs.rightSpeed, leftGains, rightGains, cap);
            if (!effort.valid) return emit(Result::Invalid);
            auto d = guard.update(now, obs.forward, obs.turn, effort.left, effort.right);
            retries = d.retries;
            switch (d.action) {
                case sr::Action::Pause:
                case sr::Action::Retry:
                    lost = now - startMs - d.trajectoryMs;
                    s = path.sample(d.trajectoryMs * .001f);
                    return emit(Result::Running);
                case sr::Action::Drive: return emit(Result::Running, d.left, d.right);
                case sr::Action::Stalled: return emit(Result::Stalled);
                case sr::Action::TimedOut: return emit(Result::TimedOut);
                default: return emit(Result::Invalid);
            }
        }
};
} // namespace team_example
