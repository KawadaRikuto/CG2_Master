#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <DirectXMath.h>
#include <cstring>
#include "../Texture/TextureManager.h"
class Sprite {
public:
    using Resource = Microsoft::WRL::ComPtr<ID3D12Resource>;
    using BufferFunction = Resource (*)(ID3D12Device*, size_t);
    struct Vertex { DirectX::XMFLOAT4 position; DirectX::XMFLOAT2 texcoord; DirectX::XMFLOAT3 normal; };
    struct Material { DirectX::XMFLOAT4 color; int32_t enableLighting; float padding[3]; DirectX::XMFLOAT4X4 uvTransform; };
    struct Matrix { DirectX::XMFLOAT4X4 WVP, World; };
    void Initialize(ID3D12Device* device, TextureManager* manager, const std::string& path, BufferFunction create) {
        texture_ = &manager->Load(path);
        size_ = {static_cast<float>(texture_->width), static_cast<float>(texture_->height)};
        cropSize_ = size_;
        vertex_ = create(device, sizeof(Vertex)*6); material_ = create(device, 256); matrix_ = create(device, 256);
        view_.BufferLocation = vertex_->GetGPUVirtualAddress(); view_.SizeInBytes = static_cast<UINT>(sizeof(Vertex)*6); view_.StrideInBytes = static_cast<UINT>(sizeof(Vertex));
    }
    void SetPosition(const DirectX::XMFLOAT2& p) { position_ = p; }
    void SetSize(const DirectX::XMFLOAT2& s) { size_ = s; }
    void SetColor(const DirectX::XMFLOAT4& c) { color_ = c; }
    void SetRotation(float r) { rotation_ = r; }
    void SetTextureRect(const DirectX::XMFLOAT2& p, const DirectX::XMFLOAT2& s) { crop_ = p; cropSize_ = s; }
    uint32_t GetTextureWidth() const { return texture_->width; }
    uint32_t GetTextureHeight() const { return texture_->height; }
    void Update(float screenWidth, float screenHeight) {
        using namespace DirectX;
        float w = static_cast<float>(texture_->width), h = static_cast<float>(texture_->height);
        float u0 = crop_.x/w, v0 = crop_.y/h, u1 = (crop_.x+cropSize_.x)/w, v1 = (crop_.y+cropSize_.y)/h;
        Vertex vertices[6] = {
            {{0,0,0,1},{u0,v0},{0,0,-1}}, {{0,size_.y,0,1},{u0,v1},{0,0,-1}}, {{size_.x,0,0,1},{u1,v0},{0,0,-1}},
            {{size_.x,0,0,1},{u1,v0},{0,0,-1}}, {{0,size_.y,0,1},{u0,v1},{0,0,-1}}, {{size_.x,size_.y,0,1},{u1,v1},{0,0,-1}}
        };
        Write(vertex_.Get(), vertices, sizeof(vertices));
        XMMATRIX world = XMMatrixRotationZ(rotation_) * XMMatrixTranslation(position_.x,position_.y,0);
        XMMATRIX projection = XMMatrixOrthographicOffCenterLH(0,screenWidth,screenHeight,0,0,100);
        Matrix m{}; XMStoreFloat4x4(&m.World,world); XMStoreFloat4x4(&m.WVP,world*projection);
        Write(matrix_.Get(), &m, sizeof(m));
        Material mat{}; mat.color = color_; mat.enableLighting = 0; XMStoreFloat4x4(&mat.uvTransform,XMMatrixIdentity());
        Write(material_.Get(), &mat, sizeof(mat));
    }
    void Draw(ID3D12GraphicsCommandList* list) const {
        list->IASetVertexBuffers(0,1,&view_);
        list->SetGraphicsRootConstantBufferView(0,material_->GetGPUVirtualAddress());
        list->SetGraphicsRootConstantBufferView(1,matrix_->GetGPUVirtualAddress());
        list->SetGraphicsRootDescriptorTable(2,texture_->gpuHandle);
        list->DrawInstanced(6,1,0,0);
    }
private:
    static void Write(ID3D12Resource* r,const void* data,size_t size) {
        void* p = nullptr; D3D12_RANGE range{0,0};
        if (FAILED(r->Map(0,&range,&p))) throw std::runtime_error("Sprite map failed");
        std::memcpy(p,data,size); r->Unmap(0,nullptr);
    }
    const TextureManager::TextureData* texture_ = nullptr;
    Resource vertex_, material_, matrix_;
    D3D12_VERTEX_BUFFER_VIEW view_{};
    DirectX::XMFLOAT2 position_{0,0}, size_{100,100}, crop_{0,0}, cropSize_{100,100};
    DirectX::XMFLOAT4 color_{1,1,1,1};
    float rotation_ = 0;
};
