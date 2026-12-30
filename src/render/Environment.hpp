// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <array>
#include <algorithm>
#include <cmath>
#include <numbers>
struct DayClock {
    double phase=0.45;
    double durationSeconds=1200;
    bool running=true;
};
inline bool advanceDayClock(DayClock& clock,double seconds) {
    if(!std::isfinite(seconds) || seconds<0 || !std::isfinite(clock.phase)
      || clock.phase<0 || clock.phase>=1 || !std::isfinite(clock.durationSeconds) || clock.durationSeconds<=0)return false;
    if(!clock.running)return true;
    const double next=clock.phase+std::fmod(seconds,clock.durationSeconds)/clock.durationSeconds;
    clock.phase=next-std::floor(next);return true;
}
struct SunState {
    std::array<float,3> direction;
    std::array<float,3> ambient;
    std::array<float,3> color;
    float daylight;
};
inline SunState sampleSun(double phase) {
    const auto angle=(phase-0.25)*2*std::numbers::pi;
    const float y=static_cast<float>(std::sin(angle)),c=static_cast<float>(std::cos(angle));
    const float day=std::clamp((y+0.12f)/0.40f,0.0f,1.0f);
    const float warm=1-std::clamp(y*3,0.0f,1.0f);
    return {{c*0.6f,y,c*0.8f},{0.12f+day*0.25f,0.15f+day*0.24f,0.23f+day*0.17f},
            {0.78f,0.77f-warm*0.18f,0.69f-warm*0.25f},day};
}
// The sky keeps the real sun; terrain/body shading uses the moon at night.
inline SunState sampleCelestialLighting(double phase) {
    auto light=sampleSun(phase);
    if(light.direction[1]<0){
        for(auto& v:light.direction)v=-v;
        const float night=1-light.daylight;
        light.color={.12f*night,.15f*night,.22f*night};
    }
    const std::array<float,3> nightAmbient{.04f,.05f,.08f};
    for(int i=0;i<3;++i)light.ambient[i]=nightAmbient[i]+light.daylight*(light.ambient[i]-nightAmbient[i]);
    return light;
}
inline std::array<float,3> skyHorizon(float day) {
    return {0.06f+0.68f*day,0.08f+0.71f*day,0.15f+0.60f*day};
}
inline std::array<float,3> skyZenith(float day) {
    return {0.018f+0.20f*day,0.028f+0.43f*day,0.065f+0.66f*day};
}
struct Environment {
    DayClock clock;
    bool effectsEnabled=false;
    bool lightingEnabled=true;
    bool skyEnabled=true;
    bool fogEnabled=true;
    bool clouds=true,contact=false;
    float humidity=.5f;
    // Smooth gameplay presentation cue; zero disables it without changing physical light.
    float caveVisibility=.045f;
    float fogStart=32;
    float fogEnd=100;
};
