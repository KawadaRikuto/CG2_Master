#pragma once
#include "ModelTypes.h"
#include "../Texture/TextureManager.h"
#include <cstring>
#include <unordered_map>
#include <filesystem>
#include <stdexcept>
#include <utility>

class ModelManager {
public:
    using Resource = Microsoft::WRL::ComPtr<ID3D12Resource>;
    using LoadFunction = ModelData (*)(const std::string&, const std::string&);
    using BufferFunction = Resource (*)(ID3D12Device*, size_t);
    struct Model {
        ModelData data;
        Resource vertexResource;
        D3D12_VERTEX_BUFFER_VIEW vertexView{};
        D3D12_GPU_DESCRIPTOR_HANDLE textureHandle{};
    };

    void Initialize(ID3D12Device* device, TextureManager* textures,
                    LoadFunction load, BufferFunction createBuffer) {
        device_ = device;
        textures_ = textures;
        load_ = load;
        createBuffer_ = createBuffer;
    }

    const Model& Load(const std::string& directory, const std::string& filename) {
        const auto key = (std::filesystem::path(directory) / filename).lexically_normal().generic_string();
        const auto it = models_.find(key);
        if (it != models_.end()) return it->second;

        Model model{};
        model.data = load_(directory, filename);
        if (model.data.vertices.empty()) throw std::runtime_error("Empty model: " + key);
        const size_t bytes = sizeof(VertexData) * model.data.vertices.size();
        model.vertexResource = createBuffer_(device_, bytes);
        void* mapped = nullptr;
        D3D12_RANGE readRange{0, 0};
        if (FAILED(model.vertexResource->Map(0, &readRange, &mapped))) {
            throw std::runtime_error("Model vertex map failed");
        }
        std::memcpy(mapped, model.data.vertices.data(), bytes);
        model.vertexResource->Unmap(0, nullptr);
        model.vertexView.BufferLocation = model.vertexResource->GetGPUVirtualAddress();
        model.vertexView.SizeInBytes = static_cast<UINT>(bytes);
        model.vertexView.StrideInBytes = static_cast<UINT>(sizeof(VertexData));
        const auto& path = model.data.material.textureFilePath;
        model.textureHandle = textures_->Load(path.empty() ? "resources/uvChecker.png" : path).gpuHandle;
        return models_.emplace(key, std::move(model)).first->second;
    }

    size_t GetModelCount() const { return models_.size(); }

private:
    ID3D12Device* device_ = nullptr;
    TextureManager* textures_ = nullptr;
    LoadFunction load_ = nullptr;
    BufferFunction createBuffer_ = nullptr;
    std::unordered_map<std::string, Model> models_;
};
