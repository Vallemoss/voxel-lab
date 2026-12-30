// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.
#pragma once
// Shared by terrain and torch bodies; callers declare matching light/camera uniforms.
inline constexpr char VoxelLightFunctions[]=R"VOXEL(
    uniform usampler2DArray cachedSkyPages;
    uniform usampler3D cachedSkyIndex;
    uniform vec3 cachedSkyMinimum;
    uniform bool cachedSkyReady;
    float cachedSkyCell(ivec3 q,out bool blocked){
        blocked=true;
        if(any(lessThan(q,ivec3(0)))||any(greaterThanEqual(q,textureSize(cachedSkyIndex,0)*16)))return 0.0;
        uint encoded=texelFetch(cachedSkyIndex,q/16,0).r;if(encoded==0u)return 0.0;
        ivec3 c=q%16;uint raw=texelFetch(cachedSkyPages,ivec3(c.x,c.y+16*c.z,int(encoded)-1),0).r;
        blocked=raw>15u;return blocked?0.0:float(raw)/15.0;
    }
    float retainedSky(vec3 p){
        if(!cachedSkyReady)return 0.0;
        vec3 grid=p-cachedSkyMinimum;ivec3 lo=ivec3(floor(grid));vec3 f=fract(grid);
        bool blocked;cachedSkyCell(ivec3(floor(grid+vec3(.5))),blocked);if(blocked)return 0.0;
        float values[8];float weights[8];int open=0;
        for(int i=0;i<8;++i){ivec3 d=ivec3(i&1,(i>>1)&1,(i>>2)&1);values[i]=cachedSkyCell(lo+d,blocked);if(!blocked)open|=1<<i;vec3 w=mix(vec3(1)-f,f,vec3(d));weights[i]=w.x*w.y*w.z;}
        ivec3 nearest=ivec3(floor(f+vec3(.5)));int root=nearest.x+2*nearest.y+4*nearest.z;int connected=open==255?255:open&(1<<root);
        for(int step=0;step<4&&connected!=open;++step){int next=connected;for(int i=0;i<8;++i)if((connected&(1<<i))!=0)next|=((1<<(i^1))|(1<<(i^2))|(1<<(i^4)))&open;if(next==connected)break;connected=next;}
        float value=0.0,weight=0.0;for(int i=0;i<8;++i)if((connected&(1<<i))!=0){value+=values[i]*weights[i];weight+=weights[i];}
        return weight>0.0?value/weight:0.0;
    }
    uniform sampler2DArray staticLightPages;
    uniform usampler3D staticLightIndex;
    uniform vec3 staticLightMinimum;
    uniform bool staticLightReady;
    vec3 staticLightCell(ivec3 q,out bool blocked){
        blocked=true;ivec3 size=textureSize(staticLightIndex,0)*16;
        if(any(lessThan(q,ivec3(0)))||any(greaterThanEqual(q,size)))return vec3(0);
        uint encoded=texelFetch(staticLightIndex,q/16,0).r;if(encoded==0u)return vec3(0);
        int layer=int(encoded)-1;if(layer<0||layer>=textureSize(staticLightPages,0).z)return vec3(0);
        ivec3 local=q%16;vec4 raw=texelFetch(staticLightPages,ivec3(local.x,local.y+16*local.z,layer),0)*255.0;
        blocked=raw.r>15.5;return blocked?vec3(0):raw.gba/15.0;
    }
    vec3 staticWorldLight(vec3 p){
        if(!staticLightReady)return vec3(0);
        vec3 grid=p-staticLightMinimum;ivec3 lo=ivec3(floor(grid));vec3 f=fract(grid);
        // An unavailable nearest Air corner makes the connected result zero.
        // Reject sparse empty pages before paying for all eight corner lookups.
        bool nearestBlocked;staticLightCell(ivec3(floor(grid+vec3(.5))),nearestBlocked);
        if(nearestBlocked)return vec3(0);
        vec3 values[8];float weights[8];int open=0;
        for(int i=0;i<8;++i){ivec3 d=ivec3(i&1,(i>>1)&1,(i>>2)&1);bool blocked;values[i]=staticLightCell(lo+d,blocked);if(!blocked)open|=1<<i;vec3 w=mix(vec3(1)-f,f,vec3(d));weights[i]=w.x*w.y*w.z;}
        ivec3 nearest=ivec3(floor(f+vec3(.5)));int root=nearest.x+2*nearest.y+4*nearest.z;int connected=open==255?255:open&(1<<root);
        for(int step=0;step<4&&connected!=open;++step){int next=connected;for(int i=0;i<8;++i)if((connected&(1<<i))!=0)next|=((1<<(i^1))|(1<<(i^2))|(1<<(i^4)))&open;if(next==connected)break;connected=next;}
        vec3 value=vec3(0);float weight=0;for(int i=0;i<8;++i)if((connected&(1<<i))!=0){value+=values[i]*weights[i];weight+=weights[i];}return weight>0?value/weight:vec3(0);
    }
    float directSky(vec3 p) {
        ivec2 column=ivec2(floor(p.xz-roofMinimum+vec2(.5)));
        ivec2 size=textureSize(skyRoofs,0);
        if(any(lessThan(column,ivec2(0)))||any(greaterThanEqual(column,size)))return 0.0;
        return p.y>texelFetch(skyRoofs,column,0).r+.49?1.0:0.0;
    }
    vec4 lightCell(ivec3 q,vec3 origin,bool history,out bool blocked) {
        blocked=false;
        if(any(lessThan(q,ivec3(0)))||any(greaterThanEqual(q,ivec3(33))))
            return vec4(directSky(origin+vec3(q)),0,0,0);
        vec4 raw=(history?texelFetch(previousVoxelLight,q,0):texelFetch(voxelLight,q,0))*255.0;
        blocked=raw.r>15.5;
        if(blocked)return vec4(0);
        return raw/15.0;
    }
    vec4 reconstructedLight(vec3 p,vec3 origin,bool history) {
        vec3 grid=p-origin;
        // Outside the one-cell reconstruction support no local RGB can contribute.
        // In particular, far exterior LOD needs neither light nor roof texture reads.
        if(any(lessThanEqual(grid,vec3(-1)))||any(greaterThanEqual(grid,vec3(33))))
            return vec4(exteriorHeightfield?1.0:directSky(p),0,0,0);
        ivec3 lo=ivec3(floor(grid));vec3 f=fract(grid);
        vec4 values[8];float weights[8];int open=0;
        for(int i=0;i<8;++i){
            ivec3 d=ivec3(i&1,(i>>1)&1,(i>>2)&1);bool blocked;
            values[i]=lightCell(lo+d,origin,history,blocked);
            if(!blocked)open|=1<<i;
            vec3 w=mix(vec3(1)-f,f,vec3(d));weights[i]=w.x*w.y*w.z;
        }
        // Only interpolate corners connected to the nearest air cell. In particular,
        // two diagonal air pockets separated by solid corners never exchange light.
        ivec3 nearest=ivec3(floor(f+vec3(.5)));
        int root=nearest.x+2*nearest.y+4*nearest.z;
        int connected=open==255?255:open&(1<<root);
        // Four edges suffice for every connected subset of the cube graph.
        for(int step=0;step<4&&connected!=open;++step){
            int next=connected;
            for(int i=0;i<8;++i)if((connected&(1<<i))!=0)
                next|=((1<<(i^1))|(1<<(i^2))|(1<<(i^4)))&open;
            if(next==connected)break;
            connected=next;
        }
        vec4 light=vec4(0);float weight=0;
        for(int i=0;i<8;++i)if((connected&(1<<i))!=0){light+=values[i]*weights[i];weight+=weights[i];}
        if(weight>0)light/=weight;
        // Only scattered sky converges to the conservative finite-field fallback.
        // RGB retains its full propagation reach, without an artificial boundary fade.
        float edge=min(min(min(grid.x,grid.y),grid.z),min(min(32-grid.x,32-grid.y),32-grid.z));
        light.r=mix(directSky(p),light.r,smoothstep(0.0,4.0,edge));
        // Horizon geometry is an exterior heightfield approximation, not cave geometry.
        // Its coarse patch can be below an unrelated exact column: never roof-test it.
        if(exteriorHeightfield)light.r=1.0;
        return light;
    }
    vec4 worldLight(vec3 p) {
        vec4 light=reconstructedLight(p,lightMinimum,false);
        if(skyTransition<1.0&&!exteriorHeightfield)
            light.r=mix(reconstructedLight(p,previousLightMinimum,true).r,light.r,smoothstep(0.0,1.0,skyTransition));
        if(light.r<.999)light.r=max(light.r,retainedSky(p));
        light.gba=max(light.gba,staticWorldLight(p));
        return light;
    }
    vec3 voxelIllumination(vec4 light,vec3 normal,vec3 point,vec3 openLight){
        // The readability floor must survive long sight lines.
        vec3 viewDirection=normalize(cameraEye-point+vec3(.00001));
        float form=.55+.25*max(normal.y,0.0)+.20*abs(dot(normal,viewDirection));
        // Configurable smooth presentation cue, separate from propagated sky/RGB.
        vec3 visibility=caveVisibility*max(.22,1./(1.+pow(length(point-cameraEye)/18.,2.)))*form*vec3(.85,.93,1.10)*(1.0-light.r);
        vec3 emission=pow(light.gba,vec3(1.7));
        return vec3(.004,.005,.008)+visibility+light.r*openLight+emission*1.3;
    }
)VOXEL";
