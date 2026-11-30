#pragma once
#include <d3d12.h>
#include <wrl.h>
#include <stdexcept>
class SpriteCommon {
public:
    void Initialize(ID3D12Device* device, const D3D12_GRAPHICS_PIPELINE_STATE_DESC& base) {
        auto desc = base;
        root_ = base.pRootSignature;
        desc.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
        desc.DepthStencilState.DepthEnable = FALSE;
        desc.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
        auto& b = desc.BlendState.RenderTarget[0];
        b.BlendEnable = TRUE; b.SrcBlend = D3D12_BLEND_SRC_ALPHA; b.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
        b.BlendOp = D3D12_BLEND_OP_ADD; b.SrcBlendAlpha = D3D12_BLEND_ONE; b.DestBlendAlpha = D3D12_BLEND_ZERO;
        b.BlendOpAlpha = D3D12_BLEND_OP_ADD; b.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
        if (FAILED(device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(pso_.GetAddressOf())))) throw std::runtime_error("Sprite PSO creation failed");
    }
    void PreDraw(ID3D12GraphicsCommandList* list) const {
        list->SetGraphicsRootSignature(root_.Get()); list->SetPipelineState(pso_.Get());
        list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    }
private:
    Microsoft::WRL::ComPtr<ID3D12RootSignature> root_;
    Microsoft::WRL::ComPtr<ID3D12PipelineState> pso_;
};
