#pragma once

#include "Scene/TerrainControls.h"

class TerrainDemo
{
public:
    static constexpr int StepCount = 2;
    static constexpr double StepSeconds = 15.0;

    static TerrainControls::Preset Preset(int step)
    {
        return step == 0 ? TerrainControls::Preset::Hills : TerrainControls::Preset::Mountains;
    }

    static const char* Caption(int step)
    {
        return TerrainControls::Name(Preset(step));
    }

    static TerrainSettings Settings(int step)
    {
        return TerrainControls::MakePreset(Preset(step));
    }
};
