// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#ifndef VOXEL_LAB_RENDERER_HPP
#define VOXEL_LAB_RENDERER_HPP

#include <glad/gl.h>
#include "horizon/FlightRange.hpp"
#include "render/geometry/Mesh.hpp"
#include "Environment.hpp"
#include "render/horizon/HorizonCache.hpp"
#include "render/horizon/HorizonCoverage.hpp"
#include "render/horizon/HorizonWorker.hpp"
#include "render/streaming/TerrainVisual.hpp"
#include "render/streaming/NativeWorker.hpp"
#include "render/streaming/VisualCoverage.hpp"
#include "render/materials/TextureQuality.hpp"
#include "render/vegetation/SurfaceFeatures.hpp"
#include "world/WorldChanges.hpp"
#include "diagnostics/Performance.hpp"
#include "player/Raycast.hpp"

struct CameraState;
struct LoadingTimings;

// Passive handle records owned by a staged batch or the live renderer
struct GpuFluidMesh {GLuint vao=0,vbo=0,ebo=0;GLsizei water=0,lava=0;Bounds3 bounds;};
struct GpuChunkMesh {
    GpuFluidMesh fluid;
    GridPosition chunk;
    std::array<float, 3> translation{};
    Bounds3 localBounds; // Copied with the committed mesh, not recomputed while drawing
    GLuint vao = 0;
    GLuint vbo = 0;
    GLuint ebo = 0;
    std::array<IndexRange, BlockMaterialCount> materials{};
    std::size_t representedBlocks = 0;
    std::size_t vertexCount = 0;
    std::size_t missingNeighborFaces = 0;
};

// Per synchronization, separate from frame cadence and draw counters
struct MeshUpdateStats {
    std::size_t queuedChunks = 0;
    std::size_t rebuiltChunks = 0;
    std::size_t uploadedMeshes = 0;
    std::size_t removedMeshes = 0;
};

// A staged batch owns its uploads until commit or cancellation, with a current GL context.
struct MeshBatch {
    MeshUpdateStats stats;
    std::vector<GpuChunkMesh> pending;
    std::vector<ChunkKey> keys;
    std::size_t cursor = 0;

    MeshBatch() = default;
    MeshBatch(const MeshBatch&) = delete;
    MeshBatch& operator=(const MeshBatch&) = delete;
    ~MeshBatch();
    void clear() noexcept;
};

enum class MeshProgress { Pending, Ready, Failed };

struct GpuHorizonTile {
 GLuint vao=0,vbo=0,ebo=0;std::uint64_t serial=0;
 bool exteriorHeightfield=false,exactVoxels=false;int step=1;
 Bounds3 bounds,renderBounds;std::array<float,16> model{};bool placementReady=false;
 std::size_t count=0,bytes=0,solidCount=0,lavaCount=0,waterCount=0;bool splitRanges=false;
};
struct PlantGpu {
 GLuint vao=0,vbo=0,ebo=0,instances=0;GLsizei count=0,instanceCount=0;
 std::size_t instanceCapacity=0,instanceUploads=0,instanceUploadBytes=0;
 std::vector<PlantInstance> previousInstances;
};
struct RendererState {
 VegetationQuality vegetationMode=VegetationQuality::Off;
 std::array<std::array<PlantGpu,5>,2> plants{};
 bool featuresReady=false,featuresDirty=true;
 PlantPlacementCache plantPlacementCache;
 HorizonKey featureAnchor{};double featureEyeY=0;
 GLint featureLocation=-1,instancedLocation=-1,featureLodLocation=-1;
 GLint fluidLocation=-1,liquidFramesLocation=-1;
 double animationSeconds=0;
 std::array<PlantGpu,2> waterFx;
 bool waterEffectsReady=false,waterEffectsDirty=true;
 HorizonKey waterEffectAnchor{};double waterEffectEyeY=0;
 GLint waterEffectLocation=-1,waterEffectFramesLocation=-1,billboardLocation=-1;
 std::map<HorizonKey,std::vector<GpuChunkMesh>> volumeColumns;
 // Only complete, successfully committed native columns receive a stamp.
 const TerrainRegionSet* volumeSource=nullptr;
 std::optional<TerrainSettings> volumeSettings;
 std::uint64_t volumeRevision=0;
 std::map<HorizonKey,std::uint64_t> volumeColumnRevisions,volumeCommittedRevisions;
 std::optional<HorizonKey> volumePendingKey;
 std::vector<GpuChunkMesh> volumePending;
 int volumeNextY=-16,volumeNextIndex=0;
 std::array<int,33> volumeYOrder{};
 std::set<int> volumePreparedY;
 int exactRadiusChunks=0;
 std::optional<VisualColumnWindow> volumeTarget;
 TerrainVisualCache volumeCpuCache;
 bool volumeCachingEnabled=true;
 bool asyncNativeEnabled=false;
 std::unique_ptr<NativeWorker> nativeWorker;
 std::vector<NativeSlice> nativePreparedSlices;
 std::uint64_t nativeEpoch=0;
 std::size_t nativeCompletedJobs=0,nativeStaleJobs=0;
 double nativeWorkerMilliseconds=0,nativeSnapshotMilliseconds=0;
 GLint debugMaterialLocation=-1;
 bool debugMaterialOutput=false;
 // Explicit capture modes. Zero keeps normal presentation.
 int diagnosticPass=0;
 bool retainHorizonCpuPayload=true;
 HorizonCache horizon;
 HorizonCoverageState horizonCoverage;
 std::optional<std::array<std::uint64_t,8>> horizonInspectionStamp;
 const TerrainRegionSet* inspectedHorizonSource=nullptr;
 const TerrainRegionSet* inspectedNativeSource=nullptr;
 std::size_t horizonCoverageInspections=0;
 bool asyncHorizonEnabled=false;
 std::unique_ptr<HorizonWorker> horizonWorker;
 double horizonWorkerBuildMilliseconds=0;
 std::size_t horizonCompletedJobs=0,horizonStaleJobs=0,horizonCancelledJobs=0,horizonReusedJobs=0;
 std::size_t horizonSampledColumns=0,horizonCachedColumns=0;
 std::set<HorizonKey> horizonInFlight;
 std::uint64_t horizonDispatchRevision=0;
 std::size_t horizonDispatchCursor=0;
 GLuint horizonQuadBuffer=0;
 std::size_t horizonIndexCapacity=0;
 std::map<HorizonKey,GpuHorizonTile> horizonMeshes;
 bool horizonEnabled=false;
 float horizonFogEnd=0;
 FlightRange flight;
 GLint horizonFogLocation=-1;
 GLint distantLocation=-1,exteriorLocation=-1,detailMinLocation=-1,detailMaxLocation=-1;
 std::array<float,3> detailedMin{},detailedMax{};

    GLuint skyProgram=0,skyVao=0;
    GLint skyInverse=-1,skyEye=-1,skySun=-1,skyTop=-1,skyHorizon=-1;
    TextureQuality textureQuality=TextureQuality::Low;
    Environment environment;
    bool submerged=false,cameraUnderground=false;
    GLint sectorLocation=-1,fogLocation=-1,fogColorLocation=-1,fogRangeLocation=-1,readinessFogRangeLocation=-1,eyeLocation=-1;
    GLint lightingLocation=-1,sunLocation=-1,ambientLocation=-1,sunColorLocation=-1;
    bool occlusionReady=false;
    GLuint localLightTexture=0,previousLightTexture=0,skyRoofTexture=0;
    GLuint cachedSkyPages=0,cachedSkyIndex=0;
    std::array<float,3> cachedSkyMinimum{};
    bool cachedSkyReady=false;
    GLuint staticLightPages=0,staticLightIndex=0;
    std::array<float,3> staticLightMinimum{};
    bool staticLightReady=false;
    float skyTransition=1;
    std::array<float,3> previousLightMinimum{};
    std::array<float,3> localLightMinimum{};
    std::array<float,2> skyRoofMinimum{};
    GLuint blockAtlas = 0;
    GLuint shaderProgram = 0;
    bool showChunkBorders=false,bordersReady=false;
    GridPosition borderCenter{};
    GLuint borderVao=0,borderVbo=0;
    GLsizei borderChunkVertices=0,borderRegionVertices=0;
    struct PickupView { std::array<double,3> position; BlockType material; };
    std::vector<PickupView> pickups;
    GLuint impactProgram=0,impactVao=0,impactEbo=0,impactTexture=0;
    unsigned impactStage=0;
    GLuint lineProgram = 0;
    GLuint lineVao = 0;
    GLuint lineVbo = 0;
    GLint lineTransformLocation = -1;
    GLint lineColorLocation = -1;
    GLint lineDepthBiasLocation = -1;
    float crosshairHalfSizePixels = 6.0f;

    GLint modelLocation = -1;
    GLint viewLocation = -1;
    GLint projectionLocation = -1;
    std::vector<GpuChunkMesh> meshes;
    float verticalFovDegrees = 45.0f;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;
    bool frustumCullingEnabled = true;

    RendererState() = default;
    RendererState(const RendererState&) = delete;
    RendererState& operator=(const RendererState&) = delete;
};

bool uploadChunkMesh(GpuChunkMesh&,const ChunkMeshData&,const ChunkKey&);
void releaseChunkMesh(GpuChunkMesh&);
bool updateChunkBorders(RendererState&,GridPosition center);
// Fresh state, current context and loaded GLAD; include all present chunks
bool initializeRenderer(RendererState& renderer, World& world);
// The target World stays immutable until commit. Missing and air-only chunks consume only the key budget.
MeshProgress prepareMeshes(RendererState& renderer, const World& world, MeshBatch& batch,
                           std::size_t maxChunks, std::size_t maxKeys, LoadingTimings* timings=nullptr);
MeshUpdateStats commitMeshes(RendererState& renderer, World& world, MeshBatch& batch) noexcept;
// Patch staged work after a local edit without restarting region generation.
bool invalidatePreparedMeshes(MeshBatch& batch,const WorldChanges& delta);
// Stage replacements before committing; failure preserves old meshes and pending changes
bool synchronizeMeshes(RendererState& renderer, World& world, MeshUpdateStats& stats);
RenderCounters drawFrame(const RendererState& renderer, const CameraState& camera, const RaycastResult& selection, int frameBufferWidth, int frameBufferHeight);
// Release partial or complete state while its context is still current
void shutdownRenderer(RendererState& renderer);

#endif
