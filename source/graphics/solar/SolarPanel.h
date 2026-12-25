#pragma once
#include "../gui/Panel.h"
#include <memory>
struct ID3D11Device;
std::unique_ptr<Panel> MakeSolarPanel(ID3D11Device* device);
