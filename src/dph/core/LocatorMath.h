#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>

namespace dph {

inline constexpr float Pi                   = 3.14159265358979323846f;
inline constexpr float DefaultHorizontalFov = 2.09439510239f; // 120 degrees

struct Vec2 {
    float x = 0.0f;
    float y = 0.0f;
};

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct Rect {
    float x      = 0.0f;
    float y      = 0.0f;
    float width  = 0.0f;
    float height = 0.0f;
};

struct MarkerPlacement {
    bool  visible       = false;
    float centerX       = 0.0f;
    float centerY       = 0.0f;
    float faceSize      = 0.0f;
    float ringThickness = 0.0f;
    float distance      = 0.0f;
};

inline float wrapAngle(float angle) noexcept { return std::remainder(angle, 2.0f * Pi); }

/// Projects a waypoint to a horizontal locator-bar view arc.
/// Visibility is controlled by the caller's authoritative waypoint list.
inline MarkerPlacement projectMarker(
    Rect const& bar,
    Vec3 const& local,
    Vec3 const& target,
    float       cameraYawRadians,
    float       horizontalFovRadians = DefaultHorizontalFov,
    float       nearHeadSize         = 14.0f,
    float       farHeadSize          = 9.0f,
    float       sizeFadeDistance     = 128.0f,
    float       ringThickness        = 1.5f
) noexcept {

    MarkerPlacement result{};
    if (bar.width <= 0.0f || bar.height <= 0.0f || horizontalFovRadians <= 0.0f || horizontalFovRadians >= 2.0f * Pi
        || sizeFadeDistance <= 0.0f || nearHeadSize <= 0.0f || farHeadSize <= 0.0f || ringThickness < 0.0f) {
        return result;
    }

    float const dx       = target.x - local.x;
    float const dz       = target.z - local.z;
    float const distance = std::sqrt(dx * dx + dz * dz);
    if (!std::isfinite(distance)) {
        return result;
    }

    // Minecraft's +Z axis is south; yaw 0 therefore faces south.
    float const bearing  = std::atan2(-dx, dz);
    float const relative = wrapAngle(bearing - cameraYawRadians);
    float const halfFov  = horizontalFovRadians * 0.5f;
    if (std::abs(relative) > halfFov) {
        return result;
    }

    float const normalized = (relative + halfFov) / horizontalFovRadians;
    float const fade       = std::clamp(distance / sizeFadeDistance, 0.0f, 1.0f);

    result.visible       = true;
    result.centerX       = bar.x + normalized * bar.width;
    result.centerY       = bar.y + bar.height * 0.5f;
    result.faceSize      = nearHeadSize + (farHeadSize - nearHeadSize) * fade;
    result.ringThickness = ringThickness;
    result.distance      = distance;
    return result;
}

enum class Cardinal : std::size_t { North = 0, East = 1, South = 2, West = 3 };

struct CardinalPosition {
    Cardinal direction{};
    bool     visible = false;
    float    x       = 0.0f;
    float    y       = 0.0f;
};

/// Returns screen-space x positions for N/E/S/W when each bearing is in view.
inline std::array<CardinalPosition, 4>
projectCardinals(Rect const& bar, float cameraYawRadians, float horizontalFovRadians = DefaultHorizontalFov) noexcept {

    // Bedrock yaw convention: 0=south, -90 degrees=east,
    // +/-180 degrees=north, +90 degrees=west.
    constexpr std::array<float, 4> bearings{Pi, -Pi * 0.5f, 0.0f, Pi * 0.5f};

    std::array<CardinalPosition, 4> result{};
    if (bar.width <= 0.0f || bar.height <= 0.0f || horizontalFovRadians <= 0.0f || horizontalFovRadians >= 2.0f * Pi) {
        return result;
    }

    float const halfFov = horizontalFovRadians * 0.5f;
    for (std::size_t i = 0; i < result.size(); ++i) {
        float const relative = wrapAngle(bearings[i] - cameraYawRadians);
        auto&       position = result[i];
        position.direction   = static_cast<Cardinal>(i);
        if (std::abs(relative) <= halfFov) {
            position.visible = true;
            position.x       = bar.x + ((relative + halfFov) / horizontalFovRadians) * bar.width;
            position.y       = bar.y + bar.height * 0.5f;
        }
    }
    return result;
}

} // namespace dph
