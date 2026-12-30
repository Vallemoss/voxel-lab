// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "render/materials/Atlas.hpp"
#include "render/geometry/PackedVertex.hpp"
#include "render/materials/BlockMaterials.hpp"
#include <cassert>
#include <algorithm>
#include <string>
int main(int argc,char** argv){
    assert(argc==2);
    for(auto pair:{std::pair{"low",16},std::pair{"medium",32},std::pair{"high",64}}){
        std::vector<unsigned char> layers;
        const auto path=std::string(argv[1])+"/assets/textures/"+pair.first+"/atlas.png";
        const int n=pair.second;
        assert(loadAtlasLayers(path.c_str(),n,layers));
        assert(layers.size()==std::size_t(AtlasActiveLayers*n*n*4));
        static_assert(blockFaceLayer(BlockType::Gravel,2)==5);
        for(int c=0;c<3;c++){
            int drift=0;
            for(int i=0;i<n*n;i++)drift+=layers[4*(12*n*n+i)+c]-layers[4*(3*n*n+i)+c];
            assert(std::abs(drift)<2*n*n);
        }
        int gaps=0;
        for(int i=0;i<n*n;++i)gaps+=layers[4*(8*n*n+i)+3]==0;
        assert(gaps>n*n/4 && gaps<n*n/2);
        for(int layer=OreLayerEnd;layer<AtlasActiveLayers;++layer){
            int visible=0;
            for(int i=0;i<n*n;i++)visible+=layers[4*(layer*n*n+i)+3]==255;
            assert(visible>n*n/2);
        }
        for(int layer=OreLayerBase;layer<OreLayerEnd;++layer){
            int changed=0,amber=0,cool=0;
            for(int i=0;i<n*n;++i){
                const auto p=layers.begin()+4*(layer*n*n+i);
                assert(p[3]==255);
                if(!std::equal(p,p+3,layers.begin()+4*(3*n*n+i))){
                    assert(std::min({i%n,n-1-i%n,i/n,n-1-i/n})>=n/8);
                    amber+=p[0]>p[1]+50;
                    cool+=p[2]>p[0]+8;
                    ++changed;
                }
            }
            assert(changed>n*n/30&&changed<=9*n*n/16);
            if(layer==70)assert(amber>n*n/12 && amber>4*cool);
            if(layer==71)assert(cool>n*n/12 && cool>4*amber);
        }
        for(int layer=0;layer<4;++layer){
            auto pixel=[&](int x,int y,int c){return layers[((layer*n+y)*n+x)*4+c];};
            for(int i=0;i<n;++i)for(int c=0;c<4;++c){
                assert(pixel(0,i,c)==pixel(n-1,i,c));
                if(layer!=0)assert(pixel(i,0,c)==pixel(i,n-1,c));
                if(layer==0)assert(pixel(i,0,c)==layers[((2*n+n-1)*n+i)*4+c]);
            }
        }
        for(int material=0;material<4;++material)for(int normal=0;normal<6;++normal){
            MeshVertex vertex{};vertex.x=vertex.y=vertex.z=-0.5f;vertex.material=material;vertex.normal=normal;vertex.stone=material==3;
            PackedVertex packed{};assert(packVertex(vertex,packed));
            assert(packedMaterial(packed)==unsigned(material) && packedNormal(packed)==unsigned(normal));
        }
        auto old=layers;assert(!loadAtlasLayers("missing-atlas.png",n,layers));assert(old==layers);
    }
}
