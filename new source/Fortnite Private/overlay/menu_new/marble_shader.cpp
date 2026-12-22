#include "marble_shader.h"
#include "imgui.h"

#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>

#include <cstring>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>

namespace imgui::marble {
namespace {
using Microsoft::WRL::ComPtr;

struct Shader {
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<ID3D11PixelShader> pixel;
    ComPtr<ID3D11Buffer> constants;
    ComPtr<ID3D11Buffer> previousConstants;
};
Shader shader;

struct alignas(16) Uniforms {
    float phase;
    float padding[3];
};
static_assert(sizeof(Uniforms) == 16);

void bind(const ImDrawList*, const ImDrawCmd* command) {
    Uniforms uniforms{};
    std::memcpy(&uniforms.phase, command->UserCallbackData, sizeof(uniforms.phase));
    shader.context->UpdateSubresource(shader.constants.Get(), 0, nullptr, &uniforms, 0, 0);
    shader.context->PSGetConstantBuffers(0, 1, shader.previousConstants.ReleaseAndGetAddressOf());
    shader.context->PSSetConstantBuffers(0, 1, shader.constants.GetAddressOf());
    shader.context->PSSetShader(shader.pixel.Get(), nullptr, 0);
}

void restoreConstants(const ImDrawList*, const ImDrawCmd*) {
    
    shader.context->PSSetConstantBuffers(0, 1, shader.previousConstants.GetAddressOf());
    shader.previousConstants.Reset();
}
}

void initialize(ID3D11Device* device, ID3D11DeviceContext* context, const std::filesystem::path& hlsl) {
    Shader next;
    ComPtr<ID3DBlob> code, errors;
    std::ifstream in(hlsl, std::ios::binary);
    if (!in) throw std::runtime_error("Could not open " + hlsl.u8string());
    const std::string source((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    const HRESULT result = D3DCompile(source.data(), source.size(), hlsl.u8string().c_str(), nullptr, nullptr,
        "main", "ps_4_0", D3DCOMPILE_ENABLE_STRICTNESS | D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors);
    if (FAILED(result)) {
        std::string message = "Could not compile " + hlsl.u8string();
        if (errors)
            message += "\n" + std::string(static_cast<const char*>(errors->GetBufferPointer()), errors->GetBufferSize());
        throw std::runtime_error(message);
    }
    if (FAILED(device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &next.pixel)))
        throw std::runtime_error("Could not create the marble pixel shader.");
    D3D11_BUFFER_DESC desc{};
    desc.ByteWidth = sizeof(Uniforms);
    desc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    if (FAILED(device->CreateBuffer(&desc, nullptr, &next.constants)))
        throw std::runtime_error("Could not create the marble constant buffer.");
    next.context = context;
    shader = std::move(next);
}

void begin(ImDrawList* list, float phaseRadians) {
    if (shader.pixel)
        list->AddCallback(bind, &phaseRadians, sizeof(phaseRadians));
}

void end(ImDrawList* list) {
    if (shader.pixel) {
        list->AddCallback(restoreConstants, nullptr);
        list->AddCallback(ImDrawCallback_ResetRenderState, nullptr);
    }
}

void shutdown() { shader = {}; }
}
