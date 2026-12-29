#include "../../examples/autonomy.hpp"
#include <cassert>
#include <cstdio>
#include <thread>
#include <cmath>
#include <fstream>
using namespace team_example;

void profileChecks() {
    auto path = mp::Trajectory::plan({{0, 0, 0}, {0, 34, 0}, {12, 46, 90}, {48, 46, 90}}, 12, {42, 60, 45, 16});
    assert(path.duration() > 0 && path.samples().front().velocity == 0 && path.samples().back().velocity == 0);
    float peak = 0, approach = 0;
    for (size_t i = 1; i < path.samples().size(); i++) {
        auto p = path.samples()[i - 1], q = path.samples()[i];
        assert(q.time > p.time && q.velocity - p.velocity <= 60 * (q.time - p.time) + .002);
        assert(p.velocity - q.velocity <= 45 * (q.time - p.time) + .002);
        assert(std::abs(q.velocity * q.omega) < 16.01 && q.velocity + 6 * std::abs(q.omega) < 48.01);
        if (q.y < 20) peak = std::max(peak, q.velocity);
        if (q.y < 33) approach = q.velocity;
    }
    assert(peak > approach + 6);
    assert(path.sample(1e4).x == 48 && path.sample(-1).y == 0);
    auto backwards = mp::Trajectory::plan({{0, 0, 0}, {0, -10, 0}}, 12, {.reverse = true});
    assert(backwards.sample(.1f).velocity < 0);
    assert(!mp::Trajectory::plan({{0, 0, 0}, {0, 0, 90}}, 12).duration());
    assert(!mp::Trajectory::plan({{0, 0, 0}, {1, 2, 0}}, -1).duration());
    assert(!mp::Trajectory::plan({{0, 0, 0}, {1, 2, 0}}, 12, {.speed = NAN}).duration());
    assert(!mp::commands(NAN, 1, 0, 0, 0, 0).valid);
    assert(!mp::commands(1, 1, 0, 0, 0, 0, {.kV = -1}).valid);
    auto ctrl = mp::commands(10, -10, 2, -2, 9, -9, {2, 3, 4, 1}, {2, 3, 4, 1});
    assert(ctrl.valid && ctrl.left == 41 && ctrl.right == -41);
    auto sat = mp::commands(100, 50, 0, 0, 0, 0, {}, {}, 80);
    assert(std::abs(sat.left - 80) < .001 && std::abs(sat.right - 40) < .001);
}

void states() {
    rt::Tracker tracker;
    assert(!tracker.start({0}, 0, 5000));
    assert(tracker.start({12}, 0, 300));
    assert(tracker.update(0, {}, {0, 0, 0, -10, 0}).left == -10);
    auto bend = tracker.update(10, {0, 0, 359}, {3, 2, 1, 100, 0});
    assert(bend.left > bend.right && bend.left <= 48.001f);
    assert(tracker.update(50, {2, 0, 0}, {}, true).state == rt::State::Running);
    assert(tracker.update(300, {2, 0, 0}, {}, true).state == rt::State::TimedOut);
    assert(tracker.start({12}, 0, 5000));
    assert(tracker.update(0, {NAN, 0, 0}, {}).state == rt::State::Invalid);
    assert(tracker.start({12}, 0, 5000));
    tracker.cancel();
    assert(tracker.update(0, {}, {}).state == rt::State::Canceled);
    assert(tracker.start({12}, UINT32_MAX - 40, 300));
    assert(tracker.update(UINT32_MAX - 40, {}, {}, true).state == rt::State::Running);
    assert(tracker.update(59, {}, {}, true).state == rt::State::Reached);
    sr::Guard g;
    assert(!g.start(0, 4000, {.windowMs = 0}));
    assert(g.start(0, 4000));
    assert(g.update(0, 0, 0, 70, 70).left == 70);
    assert(g.update(250, 0, 0, 70, 70).action == sr::Action::Stalled);
    assert(g.update(260, 5, 0, 70, 70).left == 0);
    assert(g.start(0, 4000, {.retryPauseMs = 100}));
    g.update(0, 0, 0, 70, -70);
    g.update(200, 0, 4, 70, -70);
    assert(g.update(300, 0, 4, 70, -70).action == sr::Action::Drive);
    assert(g.update(450, 0, 4, 70, -70).action == sr::Action::Pause);
    assert(g.update(540, 0, 4, 70, -70).left == 0);
    auto d = g.update(550, 0, 4, 70, -70);
    assert(d.action == sr::Action::Retry && d.trajectoryMs == 200 && d.retries == 1);
    assert(g.update(560, 0, 4, 70, -70).left == 70);
    assert(g.update(810, 0, 4, 70, -70).action == sr::Action::Stalled);
    assert(g.start(0, 300, {.retryPauseMs = 200}));
    g.update(0, 0, 0, 70, 70);
    g.update(250, 0, 0, 70, 70);
    assert(g.update(300, 0, 0, 70, 70).action == sr::Action::TimedOut);
    assert(g.start(0, 500));
    g.cancel();
    assert(g.update(1, 0, 0, 80, 80).action == sr::Action::Canceled);
    assert(g.start(0, 500) && g.update(1, NAN, 0, 80, 80).action == sr::Action::Invalid);
}

void localize() {
    mc::Search filter;
    mc::Config cfg;
    cfg.sensors = {{{0, 6, 0}, {6, 0, 90}, {0, -6, 180}, {-6, 0, -90}}};
    mc::Pose p {9, -8, 0};
    assert(!filter.start(p, cfg, 0) && !filter.start(p, cfg, NAN));
    assert(filter.start(p, cfg));
    for (unsigned i = 0; i < 14; ++i) assert(!filter.update(i * 50, p, {66, NAN, 1, 1}).ready);
    assert(filter.start(p, cfg));
    for (unsigned i = 0; i < 14; ++i) filter.update(i * 50, p, {66, 66, 1, 1});
    auto f = filter.get(650);
    assert(f.ready && std::hypot(f.x, f.y) < 1 && f.spread < 1.5);
    printf("MCL XY (%.3f, %.3f) spread %.3f in\n", f.x, f.y, f.spread);
    assert(!filter.get(701).ready);
    assert(!filter.update(750, {9.4f, -8, 0}, {66, 66}).active);
    assert(filter.start(p, cfg) && !filter.update(10, {9, -8, 2}, {}).active);
    assert(filter.start(p, cfg));
    filter.cancel();
    assert(!filter.get(10).active);
    cfg.mask = 5;
    assert(filter.start(p, cfg));
    for (unsigned i = 0; i < 14; ++i) assert(!filter.update(i * 50, p, {66, 66, 66, 66}).ready);
}

void telemetry() {
    dt::Recorder log;
    assert(!log.record({}));
    log.enable();
    assert(!log.record({.x = NAN}) && !log.record({.left = 128}));
    for (unsigned i = 0; i < 256; ++i) assert(log.record({.ms = i}));
    assert(!log.record({}) && log.dropped() == 1);
    log.enable(false);
    dt::Frame f;
    for (unsigned i = 0; i < 256; ++i) assert(log.read(f) && f.ms == i);
    assert(!log.read(f));
    log.enable();
    std::thread t([&] {
        for (unsigned i = 0; i < 20000; ++i)
            while (!log.record({.ms = i})) std::this_thread::yield();
    });
    for (unsigned i = 0; i < 20000; ++i) {
        while (!log.read(f)) std::this_thread::yield();
        assert(f.ms == i);
    }
    t.join();
}

void simulate(const char* name, unsigned blockUntil = 0, unsigned disableAt = 7000, bool cancel = false,
              const char* profile = nullptr) {
    double lag = .03, gl = 1, gr = 1, width = 12;
    if (profile) {
        std::ifstream input(profile);
        if (!(input >> lag >> gl >> gr >> width) ||
            !(lag >= 0 && lag <= .25 && gl > 0 && gl <= 5 && gr > 0 && gr <= 5 && width > 0 && width < 100)) {
            std::fprintf(stderr, "Invalid simulator profile\n");
            std::exit(2);
        }
    }
    auto route =
        mp::Trajectory::plan({{0, 0, 0}, {0, 34, 0}, {12, 46, 90}, {48, 46, 90}}, float(width), {42, 60, 45, 16});
    dt::Recorder log;
    Drive drive(route, log);
    assert(drive.start(1, 0, 6500, {.windowMs = 180, .retryPauseMs = 120}, {}, {}, 120));
    log.enable();
    auto file = name ? std::fopen(name, "w") : std::tmpfile();
    assert(file);
    double x = 0, y = 0, h = 0, l = 0, r = 0, forward = 0;
    for (unsigned now = 0; now <= 6500; now += 10) {
        const auto c = drive.step(
            now,
            {{float(x), float(y), float(h * 180 / M_PI)}, float(forward), float(h * 180 / M_PI), float(l), float(r)},
            now < disableAt, cancel && now >= 350);
        assert(log.write(file, 16, now == 0) == 1);
        assert(std::abs(c.left) <= 120.001 && std::abs(c.right) <= 120.001);
        if (c.result != Result::Running) {
            assert(c.left == 0 && c.right == 0 && !log.dropped());
            if (profile) {
                printf("Fitted corner result %d, %u ms, XY miss %.3f in, heading error %.3f deg\n", int(c.result), now,
                       std::hypot(x - 48, y - 46), std::abs(std::remainder(h * 180 / M_PI - 90, 360.)));
            } else if (cancel) assert(c.result == Result::Canceled);
            else if (now >= disableAt) assert(c.result == Result::ModeChanged);
            else if (blockUntil > 6500) assert(c.result == Result::Stalled && now < 1500);
            else {
                const double miss = std::hypot(x - 48, y - 46);
                printf("Corner blocked %u ms, exit %u ms, miss %.3f in\n", blockUntil, now, miss);
                assert(c.result == Result::Reached && miss <= 1 && std::abs(h * 180 / M_PI - 90) <= 3);
            }
            std::fclose(file);
            return;
        }
        if (now < blockUntil) continue;
        const double alpha = lag > 0 ? 1 - std::exp(-.01 / lag) : 1;
        l += alpha * (std::trunc(c.left) * gl * 52. / 127 - l);
        r += alpha * (std::trunc(c.right) * gr * 52. / 127 - r);
        const double ds = (l + r) * .005, dh = (l - r) * .01 / width;
        x += ds * std::sin(h + dh / 2);
        y += ds * std::cos(h + dh / 2);
        h += dh;
        forward += ds;
    }
    assert(false);
}

int main(int argc, char** argv) {
    if (argc == 3) {
        simulate(argv[1], 0, 7000, false, argv[2]);
        return 0;
    }
    profileChecks();
    states();
    localize();
    telemetry();
    simulate(argc > 1 ? argv[1] : nullptr);
    simulate(nullptr, 610);
    simulate(nullptr, 8000);
    simulate(nullptr, 8000, 450);
    simulate(nullptr, 0, 7000, true);
    puts("PASS autonomy add-ons");
}
