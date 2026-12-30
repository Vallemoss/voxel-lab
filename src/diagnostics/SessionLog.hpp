// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>

inline constexpr std::array<const char*,14> SessionStageNames{"input","physics","loading","edit_mesh","native","horizon","plants","water","light","torch","draw","overlay","swap","static_light"};
inline constexpr std::array<const char*,23> SessionStaticNames{"static_known_sources","static_selected_sources","static_catalog_candidates","static_catalog_drops","static_unsupported_sources","static_source_overflow","static_outside_window","static_pending_sources","static_pending_pages","static_pages","static_page_overflow","static_page_capacity","static_source_builds_total","static_page_uploads_total","static_source_evictions_total","static_page_evictions_total","static_scanned_cells","static_composed_cells","static_cpu_payload_bytes","static_gpu_payload_bytes","static_discovery_ms","static_build_ms","static_page_ms"};
inline constexpr std::array<const char*,7> SessionMotionNames{"day_phase","vertical_velocity","grounded","flying","unknown_contact","physics_ticks","native_primed_columns"};
inline constexpr std::array<const char*,6> SessionFlightNames{
 "yaw_deg","pitch_deg","vertical_fov_deg","mesh_revision","light_revision","sky_mapping_revision"};
std::string sessionFileSignature(const std::filesystem::path&);
struct SessionFrame {
 std::array<double,SessionFlightNames.size()> flight{};
 std::array<double,SessionMotionNames.size()> motion{};
 std::array<double,SessionStaticNames.size()> staticLight{};
 std::array<double,SessionStageNames.size()> stages{};
 double rawInterval=0,activeInterval=0,x=0,y=0,z=0;
 int view=0,width=0,height=0,coverage=-1,prepared=-1,fallback=-1,toggles=0;
 std::size_t draws=0,triangles=0,lightReads=0,lightRebuilds=0,roofPending=0,nativePending=0,farPending=0;
};
// Four rotating files and a bounded staging buffer; diagnostics never stop play.
class SessionLog {
 std::filesystem::path directory;
 std::ofstream output,stalls;
 std::string metadata,buffer,stallBuffer;
 std::size_t bytes=0,stallBytes=0,slot=0,frames=0;
 double seconds=0;
 std::chrono::steady_clock::time_point started;
 bool enabled=false,warned=false;
 bool openSlot();
 void fail()noexcept;
public:
 static constexpr std::size_t FileLimit=4*1024*1024,BufferLimit=32*1024,FileCount=4,StallLimit=1024*1024;
 SessionLog()=default;
 ~SessionLog(){close();}
 SessionLog(const SessionLog&)=delete;
 bool start(const std::filesystem::path&,std::string metadata);
 void record(const SessionFrame&);
 void flush();
 void close();
 bool active()const{return enabled;}
};
std::string sessionExecutableIdentity(const std::filesystem::path&);
