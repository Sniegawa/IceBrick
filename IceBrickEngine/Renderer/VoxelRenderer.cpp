#include "VoxelRenderer.hpp"
#include "RHI/rhi.hpp"
#include "RHI/rhi_handles.hpp"
#include "RHI/rhi_types.hpp"
#include "Renderer/VoxelFormat.hpp"

#include "Core/IOHelper.hpp"
#include "Renderer/VoxelInstance.hpp"

namespace IceBrick::Renderer 
{
    VoxelRenderer::VoxelRenderer(RHI::BufferHandle sceneDataBuffer)
    {
        auto* device = RHI::GetDevice();

        RHI::TextureDescription outTexture;
        outTexture.width = 1920;
        outTexture.height = 1080;
        outTexture.format = RHI::TextureFormat::RGBA8_UNORM;
        outTexture.type = RHI::TextureType::Texture2D;
        outTexture.usage = RHI::TextureUsage::Storage;
        outTexture.filter = RHI::TextureFilter::Linear;
        outTexture.generateMips = false;

        m_OutputTexture = device->CreateTexture(outTexture);

        RHI::BufferDescription volumeHandleBufferDesc;
        volumeHandleBufferDesc.usage = RHI::BufferUsage::UniformBuffer;
        volumeHandleBufferDesc.sizeInBytes = sizeof(VolumeHandleUBO);
        volumeHandleBufferDesc.memoryAccess = RHI::BufferMemoryAccess::CpuToGpu;
        
        m_VolumeHandleBuffer = device->CreateBuffer(volumeHandleBufferDesc);

        VolumeHandleUBO empty{ 0 };
        device->Upload(m_VolumeHandleBuffer, empty);

        RHI::BufferDescription raycastHitDesc;
        raycastHitDesc.sizeInBytes = sizeof(RaycastHit);
        raycastHitDesc.usage = RHI::BufferUsage::StorageBuffer;
        raycastHitDesc.memoryAccess = RHI::BufferMemoryAccess::GpuToCpu;
        m_RaycastHitBuffer = device->CreateBuffer(raycastHitDesc);

        
        RHI::BufferDescription instanceBufDesc;
        instanceBufDesc.sizeInBytes = sizeof(InstanceBufferData);
        instanceBufDesc.usage = RHI::BufferUsage::StorageBuffer;
        instanceBufDesc.memoryAccess = RHI::BufferMemoryAccess::CpuToGpu;
        m_InstanceBuffer = device->CreateBuffer(instanceBufDesc);
        device->Upload(m_InstanceBuffer, m_InstanceData);

        std::string voxelSource = ReadShaderFile("../../../IceBrickEngine/Renderer/Voxel.comp");
        m_VoxelPipeline = device->CreateComputePipeline(voxelSource);

        m_VoxelPipelineResources.SetStorageImage(0, m_OutputTexture);
        m_VoxelPipelineResources.SetUniformBuffer(1, m_VolumeHandleBuffer);
        m_VoxelPipelineResources.SetUniformBuffer(2, sceneDataBuffer);
        m_VoxelPipelineResources.SetStorageBuffer(3, m_RaycastHitBuffer);
        m_VoxelPipelineResources.SetStorageBuffer(4, m_InstanceBuffer);
    }
    VoxelRenderer::~VoxelRenderer()
    {
        auto* device = RHI::GetDevice();

        device->DestroyTexture(m_OutputTexture);
        device->DeleteBuffer(m_RaycastHitBuffer);
        device->DestroyPipeline(m_VoxelPipeline);
    }

    void VoxelRenderer::Draw()
    {
        auto* device = RHI::GetDevice();

        m_VoxelPipelineResources.Commit(device);

        device->BindComputePipeline(m_VoxelPipeline);

        // TODO : CHANGE SO THAT IT USES THE OUT TEXTURE RESOLUTION DYNAMICALLY
        device->DispatchCompute(
                static_cast<uint32_t>((1920.0 + 7.0) / 8.0),
                static_cast<uint32_t>((1080.0 + 7.0) / 8.0),
                1
        );

        device->InsertImageMemoryBarrier(RHI::MemoryBarrierBits::ShaderImageAccess);
    }

    void VoxelRenderer::SetStaticVolume(const VoxelVolumeRef& volume)
    {
        m_StaticVolume = volume;
        VolumeHandleUBO data{ RHI::GetDevice()->GetTextureBindlessHandle(volume.texture) };
        RHI::GetDevice()->Upload(m_VolumeHandleBuffer, data);
    }

    void VoxelRenderer::UploadInstances(std::span<const VoxelInstance> instances)
    {
        const size_t count = std::min(instances.size(), MAX_DYNAMIC_INSTANCES);
        m_InstanceData.count = static_cast<uint32_t>(count);

        if(count > 0)
            std::memcpy(m_InstanceData.instances, instances.data(), count * sizeof(VoxelInstance));

        RHI::GetDevice()->Upload(m_InstanceBuffer, m_InstanceData);
    }

    RaycastHit VoxelRenderer::getHitData()
    {
        RaycastHit hit;
        auto* device = RHI::GetDevice();
        device->GetBufferData(m_RaycastHitBuffer, &hit, sizeof(RaycastHit));
        return hit;
    }
}
