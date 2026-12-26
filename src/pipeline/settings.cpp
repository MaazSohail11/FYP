#include "pipeline/settings.h"

#include <cstdio>
#include <sstream>
#include <cstdlib>
#include <functional>
#include <map>
#include <string>

namespace fyp_prototype {
namespace {

// One table drives both load and save so they cannot drift apart.
struct Field {
    std::function<std::string(const Settings&)> get;
    std::function<void(Settings&, const std::string&)> set;
};

template <typename T>
Field num(T Settings::*member) {
    return {[member](const Settings& s) { return std::to_string(s.*member); },
            [member](Settings& s, const std::string& v) { s.*member = static_cast<T>(std::atof(v.c_str())); }};
}

template <typename T>
Field nested(T GestureConfig::*member) {
    return {[member](const Settings& s) { return std::to_string(s.gestures.*member); },
            [member](Settings& s, const std::string& v) { s.gestures.*member = static_cast<T>(std::atof(v.c_str())); }};
}

Field region(float ActiveRegion::*member) {
    return {[member](const Settings& s) { return std::to_string(s.region.*member); },
            [member](Settings& s, const std::string& v) { s.region.*member = static_cast<float>(std::atof(v.c_str())); }};
}

Field flag(bool Settings::*member) {
    return {[member](const Settings& s) { return std::string(s.*member ? "1" : "0"); },
            [member](Settings& s, const std::string& v) { s.*member = v == "1" || v == "true"; }};
}

const std::map<std::string, Field>& fields() {
    static const std::map<std::string, Field> f = {
        {"demonstrated", {[](const Settings& s){ return std::to_string(s.profile.demonstrated); },
                          [](Settings& s,const std::string& v){ s.profile.demonstrated = v=="1"; }}},
        {"personal", {[](const Settings& s){ return std::to_string(s.profile.active); }, [](Settings& s,const std::string& v){ s.profile.active = v=="1"; }}},
        {"pinky_v2", {[](const Settings& s){ return std::to_string(s.profile.pinky[1]); },
                      [](Settings& s,const std::string& v){ s.profile.pinky[1]=std::clamp(float(std::atof(v.c_str())),0.f,3.f); }}},
        {"hand_v1", {[](const Settings& s) {
            const auto& p = s.profile;
            std::ostringstream out;
            for (auto row : {p.open,p.index,p.pinky,p.scroll})
                for (float x : row) out << x << ' ';
            out << p.bounds.x0 << ' ' << p.bounds.y0 << ' ' << p.bounds.x1 << ' ' << p.bounds.y1 << ' ' << p.intervalMs;
            return out.str();
        }, [](Settings& s,const std::string& v) {
            auto& p = s.profile;
            std::istringstream in(v);
            for (auto row : {&p.open,&p.index,&p.pinky,&p.scroll})
                for (float& x : *row) if (!(in >> x) || !(x >= 0 && x < 10)) return;
            // The v1 second column measured the middle finger. Only v2 supplies a pinky gap.
            p.pinky[1] = 0;
            auto& b = p.bounds;
            if (in >> b.x0 >> b.y0 >> b.x1 >> b.y1 && b.x0 >= 0 && b.y0 >= 0 &&
                b.x1 <= 1 && b.y1 <= 1 && b.x1-b.x0 >= .2f && b.y1-b.y0 >= .2f)
                in >> p.intervalMs;
        }}},
        {"camera_index", num(&Settings::cameraIndex)},
        {"capture_width", num(&Settings::captureWidth)},
        {"capture_height", num(&Settings::captureHeight)},
        {"capture_fps", num(&Settings::captureFps)},
        {"mirror", flag(&Settings::mirror)},
        {"region_x0", region(&ActiveRegion::x0)},
        {"region_y0", region(&ActiveRegion::y0)},
        {"region_x1", region(&ActiveRegion::x1)},
        {"region_y1", region(&ActiveRegion::y1)},
        {"smoothing", {[](const Settings& s) { return std::to_string(static_cast<int>(s.smoothing)); },
                       [](Settings& s, const std::string& v) {
                           int m = std::atoi(v.c_str());
                           if (m >= 0 && m < static_cast<int>(SmoothingMode::Count)) s.smoothing = static_cast<SmoothingMode>(m);
                       }}},
        {"predict_strength", num(&Settings::predictStrength)},
        {"one_euro_min_cutoff", num(&Settings::oneEuroMinCutoff)},
        {"one_euro_beta", num(&Settings::oneEuroBeta)},
        {"inference_threads", num(&Settings::inferenceThreads)},
        {"hand_confidence", num(&Settings::handConfidence)},
        {"idle_throttle", flag(&Settings::idleThrottle)},
        {"click_rewind_us", nested(&GestureConfig::clickRewindUs)},
        {"drag_threshold_px", nested(&GestureConfig::dragThresholdPx)},
        {"pinch_hold_ms", nested(&GestureConfig::holdMs)},
        {"palm_buffer", {[](const Settings& s){ return std::to_string(s.profile.dragBuffer); },
                         [](Settings& s,const std::string& v){ s.profile.dragBuffer = std::clamp(float(std::atof(v.c_str())),0.f,60.f); }}},
        {"scroll_gain", nested(&GestureConfig::scrollGain)},
        {"fist_hold_us", nested(&GestureConfig::fistHoldUs)},
        {"enter_prob", nested(&GestureConfig::enterProb)},
        {"exit_prob", nested(&GestureConfig::exitProb)},
    };
    return f;
}

std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? std::string() : s.substr(a, b - a + 1);
}

}  // namespace

bool loadSettings(const std::wstring& path, Settings& s) {
    FILE* f = _wfopen(path.c_str(), L"r");
    if (!f) return false;
    char line[512];
    while (std::fgets(line, sizeof line, f)) {
        std::string l = trim(line);
        if (l.empty() || l[0] == '#' || l[0] == ';') continue;
        size_t eq = l.find('=');
        if (eq == std::string::npos) continue;
        auto it = fields().find(trim(l.substr(0, eq)));
        if (it != fields().end()) it->second.set(s, trim(l.substr(eq + 1)));
    }
    std::fclose(f);
    return true;
}

bool saveSettings(const std::wstring& path, const Settings& s) {
    FILE* f = _wfopen(path.c_str(), L"w");
    if (!f) return false;
    std::fprintf(f, "# FYP Prototype settings\n");
    for (const auto& [key, field] : fields()) std::fprintf(f, "%s=%s\n", key.c_str(), field.get(s).c_str());
    std::fclose(f);
    return true;
}

}  // namespace fyp_prototype
