#pragma once

struct ID3D11Device;

namespace neutron {
bool initialize(ID3D11Device* device);
void frame();
bool escape();
void shutdown();
}
