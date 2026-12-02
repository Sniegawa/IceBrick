#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <cstdint>
#include "RHI/rhi.hpp"
#include "RHI/rhi_handles.hpp"
#include "RHI/rhi_device.hpp"
#include "RHI/rhi_types.hpp"
#include "Renderer/VoxelModifier.hpp"
#include "VoxelFormat.hpp"

namespace IceBrick::Renderer
{
    struct alignas(16) VoxelInstance
    {
        glm::mat4 invModel;
        glm::mat4 model;

        glm::vec3 worldAABBMin;
        uint32_t maxMipLevel;

        glm::vec3 worldAABBMax;
        uint32_t flags;

        glm::uvec3 gridDims;
        uint32_t pad0;
        
        uint64_t texHandle;
        uint32_t _pad1[2];
    };

    struct VoxelVolumeRef
    {
        RHI::TextureHandle texture{};
        glm::ivec3 dimensions{0};
        uint32_t mipLevels = 1;
    };
    struct VoxelMesh
    {
        std::vector<IceBrick::Renderer::Voxel> VoxelMesh;
        glm::uvec3 gridDims{ 0 }; // Tight voxel resolution
    };


    constexpr size_t MAX_DYNAMIC_INSTANCES = 256;
    struct alignas(16) InstanceBufferData
    {
        uint32_t count;
        uint32_t pad[3] = { 0, 0, 0 };
        VoxelInstance instances[MAX_DYNAMIC_INSTANCES];
    };

    inline VoxelInstance BuildVoxelInstance(const VoxelVolumeRef& vol,
                                            const glm::vec3& position,
                                            const glm::quat& rotation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f),
                                            uint32_t flags = 0x3u)
    {
        glm::mat4 model = glm::translate(glm::mat4(1.0f), position)
                        * glm::mat4_cast(rotation)
                        * glm::scale(glm::mat4(1.0f), glm::vec3(VOXEL_SIZE));

        VoxelInstance inst{};
        inst.model       = model;
        inst.invModel    = glm::inverse(model);
        inst.gridDims    = glm::uvec3(vol.dimensions);
        inst.maxMipLevel = std::min(9u, vol.mipLevels > 0 ? vol.mipLevels - 1 : 0u);
        inst.flags       = flags;
        inst.texHandle   = RHI::GetDevice()->GetTextureBindlessHandle(vol.texture);
        
        glm::vec3 minB( std::numeric_limits<float>::max());
        glm::vec3 maxB(-std::numeric_limits<float>::max());
        glm::vec3 dims(vol.dimensions);

        for (int i = 0; i < 8; ++i)
        {
            glm::vec3 corner(
                (i & 1) ? dims.x : 0.0f,
                (i & 2) ? dims.y : 0.0f,
                (i & 4) ? dims.z : 0.0f
            );
            glm::vec3 worldCorner = glm::vec3(model * glm::vec4(corner, 1.0f));
            minB = glm::min(minB, worldCorner);
            maxB = glm::max(maxB, worldCorner);
        }

        inst.worldAABBMin = minB;
        inst.worldAABBMax = maxB;
        return inst;
    }
    
    // I dont like that I need to pass the modifier, probably i should put the mip rebuild into another class 
    inline VoxelVolumeRef CreateVoxelVolume(const VoxelMesh& mesh, VoxelModifier& modifier)
    {
        auto* device = RHI::GetDevice();

        RHI::TextureDescription texDesc = {};
        texDesc.width = mesh.gridDims.x;
        texDesc.height = mesh.gridDims.y;
        texDesc.depth = mesh.gridDims.z;
        texDesc.format = RHI::TextureFormat::R16_UINT;
        texDesc.type = RHI::TextureType::Texture3D;
        texDesc.usage = RHI::TextureUsage::Sampled | RHI::TextureUsage::Bindless;
        texDesc.filter = RHI::TextureFilter::Nearest;
        texDesc.generateMips = true;

        VoxelVolumeRef vol = {};
        vol.texture = device->CreateTexture(texDesc);
        vol.dimensions = glm::ivec3(mesh.gridDims);

        uint32_t maxDim = std::max(mesh.gridDims.x, std::max(mesh.gridDims.y, mesh.gridDims.z ));
        vol.mipLevels = static_cast<uint32_t>(std::floor(std::log2(std::max(1u,maxDim)))) + 1;

        device->SetTextureData(vol.texture, mesh.VoxelMesh.data(), mesh.VoxelMesh.size() * sizeof(Voxel), 0);

        
        modifier.RebuildMips(vol, glm::ivec3(0), vol.dimensions - 1);

        return vol;
    }

};
