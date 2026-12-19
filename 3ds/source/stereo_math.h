#pragma once
#include <cmath>
#include <cstdint>

// Disparities are physical screen pixels per eye, independent of world zoom.
namespace StereoDepth {
constexpr float Far = -4.5f;
constexpr float GroundSpan = 5.0f;
constexpr float HeightGain = 0.085f;
constexpr float Limit = 6.0f;
constexpr int ExtraQuadsPerEye = 900;
inline float clamp(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
inline float strength(float eye) { return clamp(-eye / 3.0f, -1.0f, 1.0f); }
inline float ground(float y, float viewHeight) { return Far + GroundSpan * y / viewHeight; }
inline float raised(float y, float height, float viewHeight, float zoom) {
    return clamp(ground(y, viewHeight) + height * zoom * HeightGain, -Limit, Limit);
}
inline float bulge(float fraction) {
    // Smooth convex silhouette; zero displacement at the upper and lower edges.
    float t = clamp(fraction, 0.0f, 1.0f);
    return 4.0f * t * (1.0f - t);
}
inline std::uint32_t noise(std::uint32_t effect, std::uint32_t frame, std::uint32_t axis) {
    std::uint32_t h = effect * 0x9e3779b9u ^ frame * 0x85ebca6bu ^ axis * 0xc2b2ae35u;
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; return h ^ (h >> 16);
}
inline float boltJitter(std::uint32_t effect, std::uint32_t frame, std::uint32_t axis) {
    return (noise(effect, frame, axis) & 65535u) * (16.0f / 65535.0f) - 8.0f;
}
}
