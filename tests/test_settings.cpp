#include <doctest/doctest.h>

#include <windows.h>

#include <cstdio>

#include "pipeline/settings.h"

using namespace fyp_prototype;

namespace {

std::wstring tempFile(const wchar_t* name) {
    wchar_t dir[MAX_PATH];
    GetTempPathW(MAX_PATH, dir);
    return std::wstring(dir) + name;
}

}  // namespace

TEST_CASE("settings round-trip through the file") {
    Settings s;
    s.cameraIndex = 2;
    s.profile.active = true;
    s.profile.demonstrated = true;
    s.profile.intervalMs = 410;
    s.profile.index[0] = .21f;
    s.profile.bounds.x0 = .28f;
    s.drilling = true;
    s.mirror = false;
    s.region = {0.1f, 0.2f, 0.7f, 0.9f};
    s.smoothing = SmoothingMode::AiPredict;
    s.predictStrength = 0.25f;
    s.oneEuroBeta = 42.5;
    s.gestures.scrollGain = 3.0f;
    s.gestures.clickRewindUs = 150000;
    std::wstring path = tempFile(L"fyp_prototype_settings_test.ini");
    REQUIRE(saveSettings(path, s));

    Settings r;
    REQUIRE(loadSettings(path, r));
    CHECK(r.cameraIndex == 2);
    CHECK(r.profile.active);
    CHECK(r.profile.demonstrated);
    CHECK(r.profile.intervalMs == 410);
    CHECK(r.profile.index[0] == doctest::Approx(.21f));
    CHECK(r.profile.bounds.x0 == doctest::Approx(.28f));
    CHECK_FALSE(r.drilling);
    CHECK_FALSE(r.mirror);
    CHECK(r.region.x0 == doctest::Approx(0.1f));
    CHECK(r.region.y1 == doctest::Approx(0.9f));
    CHECK(r.smoothing == SmoothingMode::AiPredict);
    CHECK(r.predictStrength == doctest::Approx(0.25f));
    CHECK(r.oneEuroBeta == doctest::Approx(42.5));
    CHECK(r.gestures.scrollGain == doctest::Approx(3.0f));
    CHECK(r.gestures.clickRewindUs == 150000);
    DeleteFileW(path.c_str());
}

TEST_CASE("unknown keys and junk lines are ignored") {
    std::wstring path = tempFile(L"fyp_prototype_settings_junk.ini");
    FILE* f = _wfopen(path.c_str(), L"w");
    REQUIRE(f);
    std::fputs("# comment\nnot a setting\nfoo=bar\ncamera_index = 3\nsmoothing=99\n", f);
    std::fclose(f);
    Settings r;
    REQUIRE(loadSettings(path, r));
    CHECK(r.cameraIndex == 3);
    CHECK(r.smoothing == Settings{}.smoothing);  // out of range -> default kept
    DeleteFileW(path.c_str());
}

TEST_CASE("missing file keeps defaults") {
    CHECK_FALSE(Settings{}.profile.active);
    Settings r;
    CHECK_FALSE(loadSettings(tempFile(L"fyp_prototype_does_not_exist.ini"), r));
    CHECK(r.captureWidth == 1280);
}

TEST_CASE("demonstrated pinches work with distinct tips and release") {
    HandProfile p;
    p.demonstrated = true;
    p.intervalMs = 500;
    p.open = {.85f,1.1f,1.7f,1.8f,1.7f,1.5f};
    p.index = {.29f,.88f,1.2f,1.7f,1.6f,1.5f};
    p.pinky = {.85f,.28f,1.7f,1.2f,1.6f,1.5f};
    CHECK(personalPose(p,p.index,Pose::Move)==Pose::PinchIndex);
    auto contact = p.index;
    contact[0] = .25f;
    CHECK(personalPose(p,contact,Pose::Move)==Pose::PinchIndex);
    CHECK(personalPose(p,p.pinky,Pose::Move)==Pose::PinchMiddle);
    auto ambiguous = p.index;
    ambiguous[0] = ambiguous[1] = .2f;
    CHECK(personalPose(p,ambiguous,Pose::Move)==Pose::Move);
    CHECK(personalPose(p,p.pinky,Pose::PinchIndex)==Pose::Move);
    auto early = p.index;
    early[0] = .34f;
    CHECK(personalPose(p,early,Pose::Move)==Pose::Move);
    auto relaxed = p.index;
    relaxed[0] = .65f;
    CHECK(personalPose(p,relaxed,Pose::PinchIndex)==Pose::Move);
}

TEST_CASE("a clear calibrated contact clicks in one frame while an approach needs confirmation") {
    HandProfile p;
    p.intervalMs = 500;
    p.index = {.289f,.71f,1.25f,1.66f,1.62f,1.44f};
    p.open = {.785f,1.05f,1.54f,1.69f,1.63f,1.44f};
    GestureEngine engine;
    GestureConfig cfg;
    cfg.emaAlpha = .85f;
    cfg.enterFrames = 2;
    engine.setConfig(cfg);
    MouseActions actions;
    engine.setEnabled(true,actions);
    int64_t time = 10000000;
    auto frame = [&](HandShape h) {
        PoseProbs probs{};
        probs[static_cast<int>(personalPose(p,h,engine.pose()))] = 1;
        time += 33000;
        engine.update({time,true,probs,{200,200},clearIndexContact(p,h)});
    };
    frame(p.open);
    frame(p.index);
    frame(p.open);
    CHECK(engine.counters().leftClicks==0);
    auto touch = p.index;
    touch[0] = .26f;
    frame(touch);
    CHECK(engine.pose()==Pose::PinchIndex);
    CHECK(engine.counters().leftClicks==0);
    frame(p.open);
    CHECK(engine.counters().leftClicks==1);
    frame(p.open);
    CHECK(engine.pose()==Pose::Move);
}

TEST_CASE("personal geometry drives the mouse engine through short pinch pairs and scroll") {
    HandProfile p;
    p.open = {1,1.3f,2,2,2,2};
    p.index = {.353f,.7f,1.6f,2,2,2};
    p.intervalMs = 500;
    p.pinky = {.8f,.25f,2,1.6f,2,2};
    p.scroll = {1,1,2,2,.8f,.8f};
    GestureEngine engine;
    GestureConfig config;
    config.emaAlpha = .85f;
    config.enterFrames = 2;
    engine.setConfig(config);
    MouseActions actions;
    engine.setEnabled(true,actions);
    int64_t time = 10000000;
    auto show = [&](HandShape shape) {
        for (int i=0;i<2;++i) {
            PoseProbs probs{};
            probs[static_cast<int>(personalPose(p,shape,engine.pose()))] = 1;
            time += 33000;
            engine.update({time,true,probs,{200,200}});
        }
    };
    show(p.open);
    auto pinch = p.index;
    pinch[0] = .48f;
    show(pinch);
    CHECK(engine.pose()==Pose::Move);
    pinch[0] = .26f;
    show(pinch);
    CHECK(engine.pose()==Pose::PinchIndex);
    pinch[0] = .4f;
    show(pinch);
    CHECK(engine.pose()==Pose::Move);
    pinch[0] = .26f;
    show(pinch);
    show(p.open);
    show(p.pinky);
    show(p.open);
    show(p.scroll);
    CHECK(engine.pose()==Pose::Scroll);
    CHECK(engine.counters().doubleClicks==0);
    CHECK(engine.counters().leftClicks==2);
    CHECK(engine.counters().rightClicks==1);
}

TEST_CASE("personal reach spans the virtual desktop including negative coordinates") {
    Settings s;
    s.profile.bounds = {.29f,.32f,.75f,.63f};
    s.profile.intervalMs = 500;
    s.profile.active = true;
    CursorMapper mapper;
    mapper.configure(pointerRegion(s),true,{-1920,0,3840,1080});
    auto topLeft = mapper.toScreen({.65f,.36f});
    auto bottomRight = mapper.toScreen({.31f,.59f});
    CHECK(topLeft.x == -1920);
    CHECK(topLeft.y == 0);
    CHECK(bottomRight.x == 1919);
    CHECK(bottomRight.y == 1079);
}
