#pragma once

#include <string>
#include <algorithm>
#include <cmath>

#include "ai/smoother.h"
#include "control/cursor_mapper.h"
#include "control/gesture_engine.h"

namespace fyp_prototype {

// Tip gaps and finger reach in wrist-to-middle-knuckle units.
using HandShape = std::array<float, 6>;
struct HandProfile {
    HandShape open{}, index{}, pinky{}, scroll{};
    ActiveRegion bounds;
    float intervalMs = 0;  // legacy profile validity field
    float dragBuffer = 0;
    bool active = false;
    bool demonstrated = false;
    bool ready() const { return intervalMs > 0 && intervalMs <= 5000; }
};

inline float indexContact(const HandProfile& p) {
    return p.ready() ? std::clamp(p.index[0],.10f,.32f) : .207f;
}

inline bool clearIndexContact(const HandProfile& p, const HandShape& h) {
    return p.ready() && h[0] <= indexContact(p)*.94f && h[1]-h[0] > .22f &&
           std::abs(h[2]-p.index[2]) < std::abs(h[2]-p.open[2]);
}

inline Pose personalPose(const HandProfile& p, const HandShape& h, Pose previous) {
    // Old profiles contain a middle-finger measurement. Use a conservative
    // pinky contact distance until the next drill supplies a new example.
    float pinky = p.pinky[1] > 0 ? p.pinky[1] : .29f;
    float leftLimit = indexContact(p);
    // Allow landmark noise near contact only when the index curls like the recorded click.
    if (p.ready() && h[1]-h[0] > .22f && std::abs(h[2]-p.index[2]) < .12f)
        leftLimit = std::min(.35f,leftLimit+.025f);
    float rightLimit = std::clamp(pinky*1.04f,.14f,.42f);
    bool leftHeld = previous==Pose::PinchIndex;
    bool rightHeld = previous==Pose::PinchMiddle;
    bool left = h[0] <= (leftHeld ? std::min(.37f,leftLimit+.045f) : leftLimit);
    bool right = h[1] <= rightLimit + (rightHeld ? .075f : 0.f);
    // Require clear separation from the opposite fingertip before pressing.
    if (left && !right && !rightHeld && h[1]-h[0] > (leftHeld ? .03f : .12f)) return Pose::PinchIndex;
    if (right && !left && !leftHeld && h[0]-h[1] > (rightHeld ? .03f : .12f)) return Pose::PinchMiddle;
    float openError = 0, scrollError = 0;
    for (int i = 2; i < 6; ++i) {
        openError += std::abs(h[i] - p.open[i]);
        scrollError += std::abs(h[i] - p.scroll[i]);
    }
    return scrollError < openError * .8f ? Pose::Scroll : Pose::Move;
}

struct Settings {
    HandProfile profile;
    bool drilling = false;
    // Camera
    int cameraIndex = 0;
    int captureWidth = 1280;
    int captureHeight = 720;
    int captureFps = 30;
    bool mirror = true;

    // Pointer
    ActiveRegion region;
    SmoothingMode smoothing = SmoothingMode::Ai;
    float predictStrength = 0.5f;
    double oneEuroMinCutoff = 1.0;  // see models/smoother_report.json for the trade-offs
    double oneEuroBeta = 80.0;

    // Gestures
    GestureConfig gestures;

    // Tracking
    float handConfidence = 0.6f;  // minimum landmark-model presence to accept a hand

    // Performance
    int inferenceThreads = 2;
    bool idleThrottle = true;  // search for hands less often after 2 s without one
};

inline ActiveRegion pointerRegion(const Settings& s) {
    if (!s.profile.active || !s.profile.ready()) return s.region;
    auto r = s.profile.bounds;
    // Reach desktop edges before tracking deteriorates near the camera limits.
    float dx = (r.x1-r.x0)*.14f;
    float dy = (r.y1-r.y0)*.14f;
    return {r.x0+dx,r.y0+dy,r.x1-dx,r.y1-dy};
}

bool loadSettings(const std::wstring& path, Settings& s);
bool saveSettings(const std::wstring& path, const Settings& s);

}  // namespace fyp_prototype
