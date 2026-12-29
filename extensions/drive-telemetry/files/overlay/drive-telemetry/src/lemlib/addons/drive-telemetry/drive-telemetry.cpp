// Bird’s Aren’t Real (3796B) · SilentZ870 · See Depot LICENSE and NOTICE.md.
#include "pluslib/addons/drive-telemetry/api.hpp"
#include <algorithm>
#include <cmath>

namespace lemlib::addons::drive_telemetry {

void Recorder::enable(bool on) { enabled.store(on); }

bool Recorder::record(const Frame& f) {
    if (!enabled.load()) return false;
    if (!std::isfinite(f.x) || !std::isfinite(f.y) || !std::isfinite(f.heading) || !std::isfinite(f.forward) ||
        !std::isfinite(f.turn) || !(std::abs(f.left) <= 127) || !(std::abs(f.right) <= 127) || f.activeSensors > 15 ||
        !std::isfinite(f.sigmaX) || !std::isfinite(f.sigmaY) || !std::isfinite(f.sigmaHeading) ||
        !(std::isfinite(f.refX) || std::isnan(f.refX)) || !(std::isfinite(f.refY) || std::isnan(f.refY)) ||
        !(std::isfinite(f.refHeading) || std::isnan(f.refHeading)) ||
        unsigned(f.result) > unsigned(MotionResult::MissedPose))
        return false;
    auto pos = tail.load(std::memory_order_relaxed);
    if (pos - head.load(std::memory_order_acquire) >= capacity) {
        ++lost;
        return false;
    }
    frames[pos % capacity] = f;
    tail.store(pos + 1, std::memory_order_release);
    return true;
}

bool Recorder::read(Frame& frame) {
    auto pos = head.load(std::memory_order_relaxed);
    if (pos == tail.load(std::memory_order_acquire)) return false;
    frame = frames[pos % capacity];
    head.store(pos + 1, std::memory_order_release);
    return true;
}

unsigned Recorder::write(std::FILE* stream, unsigned limit, bool header) {
    if (!stream) return 0;
    if (header)
        std::fprintf(stream, "ms,motion,x,y,heading,forward,turn,left,right,refX,refY,refHeading,sigmaX,sigmaY,"
                             "sigmaHeading,result,retries,mask\n");
    unsigned n = 0;
    Frame f {};
    while (n < limit && read(f)) {
        if (std::fprintf(stream, "%lu,%lu,%.4f,%.4f,%.3f,%.5f,%.4f,%.2f,%.2f,%.3f,%.3f,%.2f,%.3f,%.3f,%.3f,%u,%u,%u\n",
                         static_cast<unsigned long>(f.ms), static_cast<unsigned long>(f.motion), f.x, f.y, f.heading,
                         f.forward, f.turn, f.left, f.right, f.refX, f.refY, f.refHeading, f.sigmaX, f.sigmaY,
                         f.sigmaHeading, static_cast<unsigned>(f.result), f.retries,
                         static_cast<unsigned>(f.activeSensors)) < 0)
            break;
        ++n;
    }
    return n;
}

} // namespace lemlib::addons::drive_telemetry
