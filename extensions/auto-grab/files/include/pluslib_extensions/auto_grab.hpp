#pragma once

// Extracted from PlusLib PR #1 by SilentZ870; see NOTICE.md and LICENSE.
// This header does not create tasks, access hardware or require PlusLib.

#include <cmath>
#include <cstdint>
#include <optional>

namespace pluslib_extensions {
namespace detail {
/** Convert a raw V5 reading to inches. Ignore errors, missing targets and out-of-range readings. */
inline std::optional<float> autoGrabDistanceInches(std::int32_t mm) {
    if (mm < 20 || mm > 2000) return std::nullopt;
    return mm / 25.4f;
}

} // namespace detail

/** One grab request per approach. Call once per fresh sample, and only while pickup is armed. */
class AutoGrab {
    public:
        AutoGrab(int nearMm, int clearMm, unsigned samples = 3)
            : nearMm(nearMm),
              clearMm(clearMm),
              samples(samples) {}

        bool update(std::int32_t mm) {
            if (!detail::autoGrabDistanceInches(mm) || nearMm < 20 || clearMm <= nearMm || clearMm > 2000 || !samples) {
                count = 0;
                return false;
            }
            if (latched ? mm < clearMm : mm > nearMm) {
                count = 0;
                return false;
            }
            if (++count < samples) return false;
            count = 0;
            latched = !latched;
            return latched;
        }

        void reset() {
            count = 0;
            latched = false;
        }
    private:
        int nearMm, clearMm;
        unsigned samples, count = 0;
        bool latched = false;
};

} // namespace pluslib_extensions
