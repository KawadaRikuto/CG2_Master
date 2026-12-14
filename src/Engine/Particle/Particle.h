#pragma once
#include "../Sprite/Sprite.h"
#include "../Camera/DebugCamera.h"
#include <array>
#include <random>
#include <cmath>

// World-space particles projected into screen-space textured quads.
class Particle {
public:
    void Initialize(ID3D12Device* device, TextureManager* manager, Sprite::BufferFunction create) {
        for (auto& p : particles_) {
            p.sprite.Initialize(device, manager, "resources/monsterBall.png", create);
        }
    }
    void SetCamera(const DebugCamera* camera) { camera_ = camera; }
    void SetEmitterPosition(const DirectX::XMFLOAT3& position) { emitter_ = position; }
    DirectX::XMFLOAT3 GetEmitterPosition() const { return emitter_; }
    unsigned int GetActiveCount() const {
        unsigned int count = 0;
        for (const auto& p : particles_) if (p.life > 0.0f) ++count;
        return count;
    }
    void Emit(unsigned int count) {
        std::uniform_real_distribution<float> random(-1.0f, 1.0f);
        for (auto& p : particles_) {
            if (count == 0) break;
            if (p.life > 0.0f) continue;
            p.position = emitter_;
            p.velocity = {random(rng_) * 1.2f, 1.2f + random(rng_) * 0.5f, random(rng_) * 0.4f};
            p.life = 1.5f + random(rng_) * 0.3f;
            p.totalLife = p.life;
            p.visible = false;
            --count;
        }
    }
    void Update(float dt, float width, float height) {
        using namespace DirectX;
        if (!camera_) return;
        if (dt > 0.05f) dt = 0.05f;
        emissionTime_ += dt;
        if (emissionTime_ >= 0.12f) { Emit(4); emissionTime_ -= 0.12f; }
        const XMMATRIX vp = XMLoadFloat4x4(&camera_->GetViewMatrix()) * XMLoadFloat4x4(&camera_->GetProjectionMatrix());
        for (auto& p : particles_) {
            p.visible = false;
            if (p.life <= 0.0f) continue;
            p.life -= dt;
            if (p.life <= 0.0f) continue;
            p.velocity.y -= 0.7f * dt;
            p.position.x += p.velocity.x * dt;
            p.position.y += p.velocity.y * dt;
            p.position.z += p.velocity.z * dt;
            XMFLOAT4 clip{};
            XMStoreFloat4(&clip, XMVector4Transform(XMVectorSet(p.position.x, p.position.y, p.position.z, 1.0f), vp));
            if (clip.w <= 0.0f || clip.z < 0.0f || clip.z > clip.w) continue;
            const float x = (clip.x / clip.w + 1.0f) * width * 0.5f;
            const float y = (1.0f - clip.y / clip.w) * height * 0.5f;
            const float alpha = p.life / p.totalLife;
            const float size = 12.0f + 16.0f * alpha;
            p.sprite.SetPosition({x - size * 0.5f, y - size * 0.5f});
            p.sprite.SetSize({size, size});
            p.sprite.SetColor({1.0f, 0.85f, 0.5f, alpha});
            p.sprite.Update(width, height);
            p.visible = true;
        }
    }
    void Draw(ID3D12GraphicsCommandList* list) const {
        for (const auto& p : particles_) if (p.visible) p.sprite.Draw(list);
    }
private:
    struct Element {
        Sprite sprite;
        DirectX::XMFLOAT3 position{}, velocity{};
        float life = 0.0f, totalLife = 1.0f;
        bool visible = false;
    };
    std::array<Element, 96> particles_{};
    const DebugCamera* camera_ = nullptr;
    DirectX::XMFLOAT3 emitter_{};
    std::mt19937 rng_{12345};
    float emissionTime_ = 0.0f;
};
