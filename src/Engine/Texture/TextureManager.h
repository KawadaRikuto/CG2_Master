#pragma once
#include <Windows.h>
#include <d3d12.h>
#include <wrl.h>
#include <DirectXTex.h>
#include <string>
#include <unordered_map>
#include <filesystem>
#include <stdexcept>
#include <cstdint>
#include <utility>

class TextureManager {
public:
    using Resource = Microsoft::WRL::ComPtr<ID3D12Resource>;
    struct TextureData {
        Resource resource, intermediateResource;
        uint32_t width = 0, height = 0;
        D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle{};
    };
    using LoadFunction = bool (*)(const std::string&, DirectX::ScratchImage&);
    using CreateFunction = Resource (*)(ID3D12Device*, const DirectX::TexMetadata&);
    using UploadFunction = Resource (*)(ID3D12Resource*, const DirectX::ScratchImage&, ID3D12Device*, ID3D12GraphicsCommandList*);
    void Initialize(ID3D12Device* device, ID3D12GraphicsCommandList* list, ID3D12DescriptorHeap* heap, LoadFunction load, CreateFunction create, UploadFunction upload, uint32_t startIndex = 2) {
        device_ = device; list_ = list; heap_ = heap;
        load_ = load; create_ = create; upload_ = upload; next_ = startIndex;
        stride_ = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    }
    const TextureData& Load(const std::string& path) {
        auto key = std::filesystem::path(path).lexically_normal().generic_string();
        auto it = textures_.find(key);
        if (it != textures_.end()) return it->second;
        if (next_ >= heap_->GetDesc().NumDescriptors) throw std::runtime_error("SRV heap is full");
        DirectX::ScratchImage images;
        if (!load_(key, images)) throw std::runtime_error("Texture load failed: " + key);
        const auto& m = images.GetMetadata();
        TextureData t{};
        t.width = static_cast<uint32_t>(m.width); t.height = static_cast<uint32_t>(m.height);
        t.resource = create_(device_, m);
        t.intermediateResource = upload_(t.resource.Get(), images, device_, list_);
        D3D12_SHADER_RESOURCE_VIEW_DESC desc{};
        desc.Format = m.format; desc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
        desc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
        desc.Texture2D.MipLevels = static_cast<UINT>(m.mipLevels);
        auto cpu = heap_->GetCPUDescriptorHandleForHeapStart();
        cpu.ptr += static_cast<SIZE_T>(stride_) * next_;
        t.gpuHandle = heap_->GetGPUDescriptorHandleForHeapStart();
        t.gpuHandle.ptr += static_cast<UINT64>(stride_) * next_;
        device_->CreateShaderResourceView(t.resource.Get(), &desc, cpu);
        ++next_;
        return textures_.emplace(key, std::move(t)).first->second;
    }
    size_t GetTextureCount() const { return textures_.size(); }
private:
    ID3D12Device* device_ = nullptr;
    ID3D12GraphicsCommandList* list_ = nullptr;
    ID3D12DescriptorHeap* heap_ = nullptr;
    LoadFunction load_ = nullptr; CreateFunction create_ = nullptr; UploadFunction upload_ = nullptr;
    uint32_t next_ = 2, stride_ = 0;
    std::unordered_map<std::string, TextureData> textures_;
};
