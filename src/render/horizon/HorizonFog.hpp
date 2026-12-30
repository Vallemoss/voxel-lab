// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include "terrain/ViewDistance.hpp"
#include "render/Environment.hpp"
#include "HorizonCoverage.hpp"
#include <algorithm>
#include <array>
#include <cmath>
// Compatible resident fallback has the same current source/representation and
// verified GPU upload, even while its requested LOD replacement is pending.
inline int verifiedResidentHorizonCoverage(const HorizonCoverageState& coverage){return std::max(coverage.presented,coverage.fallback);}
// This readiness bound describes verified resident geometry, independently of atmosphere.
// Shrinking coverage withdraws it immediately; expansion approaches the safe limit.
inline float horizonFogLimit(int radius,int coverage,double localX,double localZ,double detailedDistance,bool exact=false) {
 if(!validViewDistance(radius)||!std::isfinite(localX)||!std::isfinite(localZ)||!std::isfinite(detailedDistance))return 0.25f;
 const double edge=std::min({localX+0.5,15.5-localX,localZ+0.5,15.5-localZ});
 const double distant=coverage<0?0.0:std::min(coverage,radius)*16.0+edge;
 return float(std::max(0.25,std::min(double((exact?radius:radius-2)*16),std::max(detailedDistance,distant)-2)));
}
inline float approachHorizonFog(float current,float limit,double seconds) {
 if(!std::isfinite(limit)||limit<=0)return 0.25f;
 if(!std::isfinite(current)||current<=0||current>limit)return limit;
 if(!std::isfinite(seconds)||seconds<0)return current;
 return current+(limit-current)*float(1-std::exp(-3*std::min(seconds,0.1)));
}
struct HorizonFogBands {
 bool enabled=false,readinessEnabled=false;
 std::array<float,2> atmosphere{},readiness{};
 std::array<float,3> color{};
};
// Fog is presentation only. It neither modifies Environment nor changes terrain,
// requested/prepared/presented coverage, upload stamps, or representation policy.
inline HorizonFogBands horizonFogBands(const Environment& environment,bool horizonEnabled,
 bool cave,int requestedRadius,float readinessEnd,bool exact=false){
 HorizonFogBands result;
 result.enabled=environment.effectsEnabled&&environment.fogEnabled;
 result.readinessEnabled=result.enabled&&horizonEnabled;
 float end=environment.fogEnd,start=environment.fogStart;
 if(horizonEnabled&&validViewDistance(requestedRadius)){
  end=float((exact?requestedRadius:requestedRadius-2)*16);start=exact?std::max(0.f,end-16):end*.65f;
 }
 if(!std::isfinite(start)||start<0)start=0;
 if(!std::isfinite(end)||end<=start)end=start+.25f;
 result.atmosphere={start,end};
 if(!std::isfinite(readinessEnd)||readinessEnd<=0)readinessEnd=.25f;
 result.readiness={exact?std::max(0.f,readinessEnd-16):readinessEnd*.65f,readinessEnd};
 const auto daylight=sampleSun(environment.clock.phase).daylight;
 result.color=environment.skyEnabled?skyHorizon(cave?0:daylight):std::array<float,3>{.10f,.20f,.35f};
 return result;
}
