// Compile and link only. No device initialization or task creation.
#include "main.h"
#include "pluslib/api.hpp"
#ifdef TEST_EXAMPLE
#include "autonomy.hpp"
#endif
#ifdef TEST_V5
#include "v5.hpp"
#include <utility>
#endif
void initialize() {}

void disabled() {}

void competition_initialize() {}

void opcontrol() {}

void autonomous() {}

extern "C" int qa_link() {
    int n = 0;
#ifdef TEST_MOTION_PROFILE
    namespace mp = pluslib::addons::motion_profile;
    auto route = mp::Trajectory::plan({{0, 0, 0}, {0, 20, 0}}, 12);
    n += mp::commands(route.sample(.5).velocity, 1, 0, 0, 0, 0).valid;
#endif
#ifdef TEST_RAMSETE
    pluslib::addons::ramsete::Tracker t;
    n += t.start({12}, 0, 4000);
    n += int(t.update(10, {}, {0, 0, 0, 20, 0}).left);
#endif
#ifdef TEST_STALL_RECOVERY
    pluslib::addons::stall_recovery::Guard guard;
    n += guard.start(0, 2000);
    n += int(guard.update(10, 0, 0, 80, 80).left);
#endif
#ifdef TEST_MCL
    static pluslib::addons::mcl::Search search;
    n += search.start({0, 0, 0}, {});
    n += search.update(50, {}, {72, 72, 0, 0}).ready;
#endif
#ifdef TEST_DRIVE_TELEMETRY
    static pluslib::addons::drive_telemetry::Recorder log;
    log.enable();
    n += log.record({});
    n += log.write(stdout);
#endif
#ifdef TEST_WALL_LOCALIZATION
    n += pluslib::setWallSensorMask(3);
    n += int(pluslib::getWallStats().sigmaX);
#endif
#ifdef TEST_V5
    static lemlib::Chassis* volatile robot = nullptr;
    if (auto* chassis = robot) {
        team_example::Drive drive(route, log);
        if (drive.start(1, pros::millis(), 4000)) {
            n += int(team_example::run(
                drive, *chassis, 12,
                [] {
                    return std::pair {0.f, 0.f};
                },
                [](float, float) {}, [] { return true; }));
        }
        n += team_example::observeCorner(search, *chassis, 1, 2).ready;
    }
#endif
    return n;
}
