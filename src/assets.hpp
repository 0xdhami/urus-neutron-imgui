#pragma once

#include <imgui.h>

struct ID3D11Device;

namespace neutron::assets {
bool load(ID3D11Device* device);
void finishAtlas();
void release();
void beginTextPass(ImDrawList* draw);
void endTextPass(ImDrawList* draw);
ImTextureID scene();
ImTextureID blurred();
ImU32 sample(float u, float v);
ImFont* font(float pixelSize=16.f);
}
