#pragma once

#include <filesystem>

struct ID3D11Device;
struct ID3D11DeviceContext;
struct ImDrawList;

namespace imgui::marble {
void initialize(ID3D11Device* device, ID3D11DeviceContext* context, const std::filesystem::path& hlsl);
void begin(ImDrawList* list, float phaseRadians);
void end(ImDrawList* list);
void shutdown();
}
