#pragma once
// Bird’s Aren’t Real (3796B) · SilentZ870 · See Depot LICENSE and NOTICE.md.
#include <cstdint>
#include <array>
#include <vector>

namespace lemlib::addons::motion_profile {
struct Knot {
        float x, y, theta;
};

// All distances in inches, time in seconds. Path headings are clockwise degrees from +Y.
struct ProfileLimits {
        float speed = 32, acceleration = 42, braking = 48, lateralAcceleration = 34;
        float wheelSpeed = 48;
        bool reverse = false;
};

struct TrajectorySample {
        float time, x, y, heading, velocity, omega; // signed in/s, clockwise rad/s
};

class Trajectory {
    public:
        // Includes the starting pose. Invalid, degenerate or oversized routes return an empty profile.
        static Trajectory plan(const std::vector<Knot>& knots, float trackWidth, ProfileLimits limits = {});
        TrajectorySample sample(float seconds) const;

        float duration() const { return points.empty() ? 0 : points.back().time; }

        const std::vector<TrajectorySample>& samples() const { return points; }

        float width() const { return track; }

        float wheelLimit() const { return wheel; }
    private:
        std::vector<TrajectorySample> points;
        float track = 0, wheel = 0;
};

// Output in PROS command units (127 full scale), wheel speed in in/s and acceleration in in/s².
struct WheelGains {
        float kS = 0, kV = 127.f / 52.f, kA = 0, kP = 0.15f;
};

struct Drive {
        float left = 0, right = 0;
        bool valid = false;
};

// Convert desired wheel speeds and accelerations to PROS commands, preserving their ratio.
Drive commands(float leftSpeed, float rightSpeed, float leftAccel, float rightAccel, float measuredLeft,
               float measuredRight, WheelGains left = {}, WheelGains right = {}, float cap = 100);

} // namespace lemlib::addons::motion_profile
