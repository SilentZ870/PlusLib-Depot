#pragma once

// Extracted from PlusLib PR #1 by SilentZ870; see NOTICE.md and LICENSE.
// This header does not create tasks, access hardware or require PlusLib.

#include <cmath>
#include <cstdint>
#include <optional>

namespace pluslib_extensions {
namespace detail {
/** Convert a raw V5 reading to inches. Ignore errors, missing targets and out-of-range readings. */
inline std::optional<float> liftCalibrationDistanceInches(std::int32_t mm) {
    if (mm < 20 || mm > 2000) return std::nullopt;
    return mm / 25.4f;
}

} // namespace detail

/** Two measured endpoints for a linear lift. The range may decrease as the lift rises. */
struct LiftCalibration {
        int bottomMm = 0, topMm = 0;
        float travelInches = 0;

        std::optional<float> height(std::int32_t mm) const {
            if (!detail::liftCalibrationDistanceInches(mm) || !detail::liftCalibrationDistanceInches(bottomMm) || !detail::liftCalibrationDistanceInches(topMm) || bottomMm == topMm ||
                !std::isfinite(travelInches) || travelInches <= 0)
                return std::nullopt;
            const float fraction = static_cast<float>(mm - bottomMm) / (topMm - bottomMm);
            if (fraction < 0 || fraction > 1) return std::nullopt;
            return fraction * travelInches;
        }
};
} // namespace pluslib_extensions
