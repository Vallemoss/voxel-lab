// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/streaming/VolumeRenderer.hpp"
#include "render/horizon/HorizonRenderer.hpp"
#include "render/lighting/LocalLighting.hpp"
#include "render/SceneSpace.hpp"
#include "app/Camera.hpp"
#include "terrain/recipe/Study.hpp"
#include "diagnostics/SessionLog.hpp"
#include <GLFW/glfw3.h>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string_view>
#include <thread>
#include <cassert>
#include <cmath>

namespace {
using Clock=std::chrono::steady_clock;
constexpr int W=480,H=270;
struct Pose { double x,y,z,yaw,pitch,fov; };
void capture(const std::filesystem::path& path){
    std::vector<unsigned char> pixels(W*H*3);
    glReadPixels(0,0,W,H,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
    std::ofstream file(path,std::ios::binary);
    file<<"P6\n"<<W<<" "<<H<<"\n255\n";
    for(int y=H-1;y>=0;--y)file.write(reinterpret_cast<char*>(pixels.data()+y*W*3),W*3);
    assert(file);
}
double elapsed(Clock::time_point from){
    return std::chrono::duration<double,std::milli>(Clock::now()-from).count();
}
}
int main(int argc,char** argv){
    const bool nightTorch=argc>1&&std::string_view(argv[argc-1])=="--night-torch";
    if(nightTorch)--argc;
    if(argc<5||argc>6)return 2;
    studio::Recipe recipe;
    if(!studio::load(argv[1],recipe)){std::cerr<<"Invalid recipe\n";return 2;}
    if(!studio::installStudy(recipe)){std::cerr<<"No valid study origin\n";return 2;}
    const int radius=std::stoi(argv[3]),passes=std::stoi(argv[4]);
    if(radius<12||radius>32||passes<1||passes>50)return 2;
    std::vector<Pose> route;
    if(argc==6){
        std::ifstream input(argv[5]);
        Pose p;
        while(input>>p.x>>p.y>>p.z>>p.yaw>>p.pitch>>p.fov){
            if(!(p.fov>1&&p.fov<179&&std::abs(p.pitch)<90))return 2;
            route.push_back(p);
        }
        if(!input.eof()||route.empty())return 2;
    }else{
        // Approximate heading for the v3 recording. Positions are in world coordinates.
        for(int i=0;i<90;++i)route.push_back({-102-i*.30,89.73,509+i*.17,146.,-33.,45.});
        for(int i=1;i<=12;++i)route.push_back({-129,89.73,524,146.+15*i,-33.,45.});
        auto study=studio::study({recipe.seed,-220,230,recipe.schema>=3?TerrainProfile::GeologyV3:TerrainProfile::GeologyV2});
        assert(study);
        bool wet=false,cave=false;
        for(int x=-160;x<-40&&!wet;++x){
            auto c=study->sample(x,520);
            if(c.water>c.height){
                for(int i=0;i<=16;++i)route.push_back({double(x),90.+(c.water-88.)*i/16.,520,90,-12,45});
                wet=true;
            }
        }
        for(int z=520;z<900&&!cave;z+=12)for(int x=-240;x<24&&!cave;x+=8){
            for(int y=study->sample(x,z).height-4;y>-230;--y)
                if(study->block(x,y,z)==BlockType::Air&&study->block(x,y-1,z)==BlockType::Air){
                    route.push_back({double(x),double(y),double(z),90,68,45});
                    cave=true;break;
                }
        }
        route.push_back(route.front());
        std::cout<<"water="<<wet<<" cave="<<cave<<"\n";
    }
    const std::filesystem::path out(argv[2]);
    if(!std::filesystem::create_directories(out))return 2;
    assert(glfwInit());
    glfwWindowHint(GLFW_VISIBLE,GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    auto w=glfwCreateWindow(W,H,"Flight probe",nullptr,nullptr);assert(w);
    glfwMakeContextCurrent(w);assert(gladLoadGL(glfwGetProcAddress));glfwSwapInterval(0);
    TerrainSettings settings{recipe.seed,-220,230,recipe.schema>=3?TerrainProfile::GeologyV3:TerrainProfile::GeologyV2};
    TerrainRegionSet source(settings);
    RendererState r;
    r.exactRadiusChunks=MaximumExactRadius;
    assert(initializeRenderer(r,source.active));
    r.environment.effectsEnabled=true;r.environment.clock.phase=nightTorch?0.:.70;
    r.horizon.source=&source;r.horizon.exactVoxels=true;r.retainHorizonCpuPayload=false;
    r.asyncNativeEnabled=true;r.asyncHorizonEnabled=true;
    LocalLighting light;
    std::ofstream log(out/"flight.csv");
    log<<"# "<<sessionFileSignature(argv[1])<<" radius="<<radius<<" night_torch="<<nightTorch<<" gpu="<<glGetString(GL_RENDERER)<<"\n";
    log<<"pass,frame,x,y,z,yaw,pitch,fov,coverage,far_pending,native_pending,roof_pending,light_ms,host_ms,triangles,source_ms,roof_ms,compose_ms,upload_ms,worker_ms,completion_ms,native_hits,view_blocks,prefetch_blocks,retention_blocks,ready_px,ready_nx,ready_pz,ready_nz,oldest_s,ready_batch_max_s,cancelled,stale\n";
    CameraState camera;
    std::ofstream audit(out/"pixels.csv");
    audit<<"pass,frame,dark_pixels,native_dark,distant_dark,roof_unlit,depth_missing\n";
    const auto run=[&](int pass,int i,Pose p){
        auto start=Clock::now();
        std::array<double,3> eye{p.x,p.y,p.z};
        GridPosition center{int(std::round(p.x/32)),int(std::floor(p.y/32)),int(std::round(p.z/32))};
        auto q=worldToRenderPoint(eye);camera.position={q[0],q[1],q[2]};
        camera.yawDegrees=float(p.yaw);camera.pitchDegrees=float(p.pitch);r.verticalFovDegrees=float(p.fov);
        assert(updateVolumeRenderer(r,source,center,eye,8,1));
        const auto look=cameraForward(camera);
        r.flight.heading={look.x,look.z};
        assert(updateHorizonRenderer(r,settings,center,eye,radius,8,1./60));
        auto t=Clock::now();
        assert(light.updateAsync(r,source.active,&source,eye,nightTorch,false,1./60));
        double lighting=elapsed(t);
        const auto counters=drawFrame(r,camera,{},W,H);
        glFinish();
        log<<pass<<','<<i<<','<<p.x<<','<<p.y<<','<<p.z<<','<<p.yaw<<','<<p.pitch<<','<<p.fov<<','
           <<r.horizonCoverage.presented<<','<<r.horizon.queue.size()-r.horizon.cursor<<','
           <<(r.volumePendingKey?33-r.volumeNextIndex:0)<<','<<light.pendingColumns<<','
           <<lighting<<','<<elapsed(start)<<','<<submittedTriangles(counters)<<','<<light.lastSourceMilliseconds<<','<<light.lastRoofMilliseconds<<','
           <<std::max(0.,light.lastFieldMilliseconds-light.lastSourceMilliseconds)<<','<<light.lastUploadMilliseconds<<','
           <<light.lastWorkerMilliseconds<<','<<1000*light.completionSeconds<<','<<light.lastNativeHits<<','<<r.flight.view<<','<<r.flight.prefetch<<','<<r.flight.retention;
        for(float d:r.flight.ready)log<<','<<d;
        log<<','<<r.flight.oldest<<','<<r.flight.lastWait<<','<<r.horizonCancelledJobs<<','<<r.horizonStaleJobs;
        log<<'\n';
        if(pass>=0&&(i%30==0||i==65||i==int(route.size())-2)){
            const auto base=out/(std::to_string(pass)+"-"+std::to_string(i));
            capture(base.string()+".ppm");
            std::vector<unsigned char> color(W*H*4),owner(color.size()),sky(color.size());
            std::vector<float> depth(W*H);
            glReadPixels(0,0,W,H,GL_DEPTH_COMPONENT,GL_FLOAT,depth.data());
            glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,color.data());
            std::ofstream d(base.string()+".depth",std::ios::binary);
            d.write(reinterpret_cast<char*>(depth.data()),depth.size()*sizeof(float));assert(d);
            for(int mode=1;mode<=3;++mode){
                r.diagnosticPass=mode;
                drawFrame(r,camera,{},W,H);
                capture(base.string()+"-"+std::to_string(mode)+".ppm");
                if(mode<3)glReadPixels(0,0,W,H,GL_RGBA,GL_UNSIGNED_BYTE,(mode==1?owner:sky).data());
            }
            r.diagnosticPass=0;
            int dark=0,native=0,far=0,roof=0,missing=0;
            for(int n=0;n<W*H;++n){
                const int j=4*n;
                if(std::max({color[j],color[j+1],color[j+2]})>=12)continue;
                ++dark;
                if(depth[n]>=1){++missing;continue;}
                if(owner[j+1]>128)++far;else ++native;
                if(!sky[j])++roof;
            }
            audit<<pass<<','<<i<<','<<dark<<','<<native<<','<<far<<','<<roof<<','<<missing<<'\n';
        }
        glfwSwapBuffers(w);glfwPollEvents();assert(glGetError()==GL_NO_ERROR);
        if(pass>=0)std::this_thread::sleep_until(start+std::chrono::microseconds(16667));
        else std::this_thread::sleep_for(std::chrono::milliseconds(2));
    };
    auto start=Clock::now();
    int count=0;
    do{run(-1,count++,route.front());}while((r.horizonCoverage.presented<radius||!light.roofReady||!volumeWindowReady(r,{}))&&elapsed(start)<180000);
    assert(r.horizonCoverage.presented>=radius&&light.roofReady);
    assert(volumeWindowReady(r,{}));
    const auto key=r.volumeColumns.begin()->first;
    auto& revision=r.volumeCommittedRevisions.at(key);
    const auto published=revision;
    for(auto trial:{published+1,published-1,published}){
        revision=trial;
        assert(publishedVolumeColumn(r,key)==(trial==published));
    }
    std::cout<<"warmup_ms="<<elapsed(start)<<" coverage="<<r.horizonCoverage.presented<<" frames="<<route.size()<<"\n";
    for(int n=0;n<passes;++n)for(std::size_t i=0;i<route.size();++i)run(n,int(i),route[i]);
    log.flush();assert(log);
    light.release();shutdownRenderer(r);glfwDestroyWindow(w);glfwTerminate();
}
