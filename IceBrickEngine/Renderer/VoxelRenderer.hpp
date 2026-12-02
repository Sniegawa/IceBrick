#pragma once

#include "RHI/rhi_handles.hpp"
#include "RHI/rhi_pipeline_resources.hpp"
#include "Renderer/VoxelFormat.hpp"
#include "Renderer/VoxelInstance.hpp"
#include "Renderer/VoxelModifier.hpp" // TODO: Move VoxelVolumeRef somewhere else

#include <glm/glm.hpp>
#include <span>

namespace IceBrick::Renderer
{
    // TODO : MOVE IT SOMEWHERE ELSE
    struct SceneData
    {
        glm::vec4 SunDir;
        glm::vec4 BackgroundColor;

        glm::vec4 camPos;
        glm::vec4 camFront;
        glm::vec4 camUp;
        glm::vec4 camRight;
    };

    struct alignas(16) VolumeHandleUBO
    {
        uint64_t voxelGridHandle;
        uint64_t pad = 0;
    };


    class VoxelRenderer
    {
    public:
        VoxelRenderer(RHI::BufferHandle sceneDataBuffer);
        ~VoxelRenderer();

        void Draw();

        void SetStaticVolume(const VoxelVolumeRef& volume);
        void UploadInstances(std::span<const VoxelInstance> instances);

        RHI::TextureHandle GetOutTextureHandle() { return m_OutputTexture; }

        RaycastHit getHitData();
        VoxelVolumeRef getVolumeRef() { return m_StaticVolume; }

    private:
        VoxelVolumeRef m_StaticVolume;
        RHI::TextureHandle m_OutputTexture;
        RHI::BufferHandle m_VolumeHandleBuffer;

        RHI::BufferHandle m_InstanceBuffer;
        InstanceBufferData m_InstanceData;

        RHI::BufferHandle m_RaycastHitBuffer;

        RHI::PipelineResources m_VoxelPipelineResources;
        RHI::PipelineHandle m_VoxelPipeline;

    };
};
