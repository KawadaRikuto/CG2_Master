#pragma once
#include "../Model/ModelManager.h"
#include "../Camera/DebugCamera.h"
#include <cstring>

// Existing math functions in main.cpp.
Matrix4x4 MakeIdentity4x4();
Matrix4x4 Multiply(const Matrix4x4& m1, const Matrix4x4& m2);
Matrix4x4 MakeAffineMatrix(Vector3 scale, Vector3 rotate, Vector3 translate);

class Object3D {
public:
    void Initialize(ID3D12Device* device, ModelManager::BufferFunction createBuffer) {
        materialResource_ = createBuffer(device, 256);
        matrixResource_ = createBuffer(device, 256);
    }
    void SetModel(const ModelManager::Model& model) { model_ = &model; }
    void SetPosition(const Vector3& position) { transform_.translate = position; }
    Transform& GetTransform() { return transform_; }
    Vector4& GetColor() { return color_; }
    const Matrix4x4& GetWorldMatrix() const { return matrices_.World; }

    void SetCamera(const DebugCamera* camera) { camera_ = camera; }
    void Update() {
        if (!camera_) return;
        Matrix4x4 view{}, projection{};
        std::memcpy(view.m, &camera_->GetViewMatrix(), sizeof(view.m));
        std::memcpy(projection.m, &camera_->GetProjectionMatrix(), sizeof(projection.m));
        Update(view, projection);
    }
    void Update(const Matrix4x4& view, const Matrix4x4& projection) {
        matrices_.World = MakeAffineMatrix(transform_.scale, transform_.rotate, transform_.translate);
        matrices_.WVP = Multiply(matrices_.World, Multiply(view, projection));
        Material material{};
        material.color = color_;
        material.enableLighting = 1;
        material.uvTransform = MakeIdentity4x4();
        Write(matrixResource_.Get(), &matrices_, sizeof(matrices_));
        Write(materialResource_.Get(), &material, sizeof(material));
    }

    void Draw(ID3D12GraphicsCommandList* list) const {
        if (!model_) return;
        list->IASetVertexBuffers(0, 1, &model_->vertexView);
        list->SetGraphicsRootConstantBufferView(0, materialResource_->GetGPUVirtualAddress());
        list->SetGraphicsRootConstantBufferView(1, matrixResource_->GetGPUVirtualAddress());
        list->SetGraphicsRootDescriptorTable(2, model_->textureHandle);
        list->DrawInstanced(static_cast<UINT>(model_->data.vertices.size()), 1, 0, 0);
    }

private:
    static void Write(ID3D12Resource* resource, const void* data, size_t bytes) {
        void* mapped = nullptr;
        D3D12_RANGE readRange{0, 0};
        if (FAILED(resource->Map(0, &readRange, &mapped))) throw std::runtime_error("Object3D buffer map failed");
        std::memcpy(mapped, data, bytes);
        resource->Unmap(0, nullptr);
    }
    const DebugCamera* camera_ = nullptr;
    const ModelManager::Model* model_ = nullptr;
    Transform transform_{{1.0f, 1.0f, 1.0f}, {0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f}};
    Vector4 color_{1.0f, 1.0f, 1.0f, 1.0f};
    TransformationMatrix matrices_{};
    ModelManager::Resource materialResource_;
    ModelManager::Resource matrixResource_;
};
