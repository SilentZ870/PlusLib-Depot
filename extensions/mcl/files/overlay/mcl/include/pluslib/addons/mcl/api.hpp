#pragma once
// Bird’s Aren’t Real (3796B) · SilentZ870 · See Depot LICENSE and NOTICE.md.
#include <cstdint>
#include <array>

namespace lemlib::addons::mcl {

struct Pose {
        float x, y, heading;
};

struct Sensor {
        float right = 0, forward = 0, yawDeg = 0, sigma = 1;
};

struct Config {
        std::array<Sensor, 4> sensors {};
        std::uint8_t mask = 3;
        float minX = -72, maxX = 72, minY = -72, maxY = 72, maxAngleDeg = 30, cornerMargin = 3;
        std::uint32_t periodMs = 50;
};

struct Fix {
        bool active = false, ready = false;
        float x = 0, y = 0, spread = -1;
        std::uint32_t sampleMs = 0;
};

class Search {
    public:
        bool start(Pose center, Config config, float radius = 12);
        Fix update(std::uint32_t now, Pose current, std::array<float, 4> inches);
        Fix get(std::uint32_t now) const;

        void cancel() { status = {}; }
    private:
        Config cfg {};
        Pose previous {};
        bool sampled = false;
        Fix status {};
        void measure(Pose prior, const std::array<float, 4>& ranges, std::uint32_t now);
        static constexpr int side = 16, count = side * side;

        struct Particle {
                float x, y;
        };

        std::array<Particle, count> cloud {}, next {};
        std::array<float, count> weights {};
        std::uint32_t seed = 93761;
        float minX, maxX, minY, maxY;
        float movement = 0, rotation = 0;
        unsigned consistent = 0;

        float uniform();
};

} // namespace lemlib::addons::mcl
