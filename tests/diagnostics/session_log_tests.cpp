// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "TestHarness.hpp"
#include "diagnostics/SessionLog.hpp"
#include <cassert>
#include <sstream>
namespace voxel_tests::session_log {
std::string read(const std::filesystem::path& p){std::ifstream f(p);return std::string(std::istreambuf_iterator<char>(f),{});}
int run(){
 const auto path=std::filesystem::temp_directory_path()/("voxel-session-test-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
 std::filesystem::create_directories(path);{std::ofstream old(path/"long-stalls.csv");old<<"frame,old_stage_ms\nold,999\n";}
 SessionLog log;assert(log.start(path,"# executable=test; profile=geology; seed=1337\n"));
 SessionFrame frame;frame.rawInterval=.016;frame.activeInterval=.016;frame.x=-65;frame.y=-240;frame.view=32;
 frame.flight={-120,35,65,42,18,3};frame.motion={.975,-30,0,1,1,2,1};frame.stages[8]=4.5;log.record(frame);log.close();
 assert(read(path/"long-stalls.csv").find("incompatible_previous_schema")!=std::string::npos);assert(read(path/"long-stalls.csv").find("old,999")==std::string::npos);
 auto latest=read(path/"latest-session.txt");latest.pop_back();auto contents=read(path/latest);assert(contents.find("# executable=test")!=std::string::npos&&contents.find("-65,-240")!=std::string::npos&&contents.find("light_ms")!=std::string::npos);
 assert(contents.find("yaw_deg,pitch_deg,vertical_fov_deg")!=std::string::npos);
 assert(contents.find("-120,35,65,42,18,3")!=std::string::npos);
 assert(sessionFileSignature(path/latest)!=sessionFileSignature(path/"latest-session.txt"));
 assert(contents.find("day_phase")!=std::string::npos&&contents.find("0.975,-30,0,1,1,2,1")!=std::string::npos);
 assert(log.start(path,"# executable=second\n"));frame.rawInterval=5.25;frame.activeInterval=.25;frame.stages[8]=5100;log.record(frame);
 frame.rawInterval=.016;frame.stages[8]=999;log.record(frame);frame.stages[8]=4.5;for(int i=0;i<180000;++i)log.record(frame);log.close();
 assert(read(path/"long-stalls.csv").find("5.25,0.25")!=std::string::npos);assert(read(path/"long-stalls.csv").find(",999,")!=std::string::npos);
 std::size_t files=0;for(const auto& file:std::filesystem::directory_iterator(path)){if(file.path().filename().string().starts_with("runtime-")){++files;assert(file.file_size()<=SessionLog::FileLimit);}else if(file.path().filename()=="long-stalls.csv")assert(file.file_size()<=SessionLog::StallLimit);}
 assert(files<=SessionLog::FileCount);assert(!log.start(path/"latest-session.txt"/"blocked","# failure test\n"));assert(!log.active());log.record(frame);log.close();
 std::filesystem::remove_all(path);return 0;
}
const bool registered=test_harness::add("session_log",run);
}
