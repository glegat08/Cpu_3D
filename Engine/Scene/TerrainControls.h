#pragma once

#include "TerrainGenerator.h"
#include <algorithm>
#include <cmath>

class TerrainControls
{
public:
    enum class Preset 
    {
        Mountains,
        Hills,
        Plateau
    };

    enum class Parameter 
    {
        Height,
        Frequency,
        Octaves,
        Persistence,
        Plateau,
        ErosionIterations,
        TalusSlope,
        Count
    };

    static TerrainSettings MakePreset(Preset preset)
    {
        TerrainSettings settings;
        settings.cellsX = settings.cellsZ = 64;
        settings.cellSize = 0.5f;
        settings.seed = 42;
        settings.erosion.iterations = 8;

        switch (preset)
        {
        case Preset::Mountains:
            settings.heightScale = 28.0f;
            settings.frequency = 0.1f;
            settings.persistence = 0.6f;
            break;

        case Preset::Hills:
            settings.heightScale = 12.0f;
            settings.frequency = 0.065f;
            settings.octaves = 3;
            settings.persistence = 0.35f;
            break;

        case Preset::Plateau:
            settings.heightScale = 24.0f;
            settings.frequency = 0.09f;
            settings.octaves = 3;
            settings.persistence = 0.35f;
            settings.plateau = 1.0f;
            break;
        }

        return settings;
    }

    static const char* Name(Preset preset)
    {
        switch (preset)
        {
        case Preset::Mountains:
            return "Montagnes";

        case Preset::Hills:
            return "Collines";

        case Preset::Plateau:
            return "Plateau";
        }

        return "Terrain";
    }

    static const char* Name(Parameter parameter)
    {
        switch (parameter)
        {
        case Parameter::Height:
            return "Hauteur";

        case Parameter::Frequency: 
            return "Frequence";

        case Parameter::Octaves:
            return "Octaves";

        case Parameter::Persistence:
            return "Persistance";

        case Parameter::Plateau:
            return "Plateau";

        case Parameter::ErosionIterations:
            return "Erosion (passes)";

        case Parameter::TalusSlope:
            return "Pente stable";

        default:
            return "";
        }
    }

    static float Value(const TerrainSettings& settings, Parameter parameter)
    {
        switch (parameter)
        {
        case Parameter::Height:
            return settings.heightScale;

        case Parameter::Frequency:
            return settings.frequency;

        case Parameter::Octaves:
            return static_cast<float>(settings.octaves);

        case Parameter::Persistence:
            return settings.persistence;

        case Parameter::Plateau:
            return settings.plateau;

        case Parameter::ErosionIterations:
            return static_cast<float>(settings.erosion.iterations);

        case Parameter::TalusSlope:
            return settings.erosion.talusSlope;

        default:
            return 0.0f;
        }
    }

    static void Adjust(TerrainSettings& settings, Parameter parameter, int direction)
    {
        switch (parameter)
        {
        case Parameter::Height:
            settings.heightScale = std::clamp(settings.heightScale + direction * 1.0f, 0.0f, 40.0f);
            break;

        case Parameter::Frequency:
            settings.frequency = std::clamp(settings.frequency + direction * 0.005f, 0.005f, 0.25f);
            break;
            
        case Parameter::Octaves:
            settings.octaves = std::clamp(settings.octaves + direction, 1, 6);
            break;

        case Parameter::Persistence:
            settings.persistence = std::clamp(settings.persistence + direction * 0.05f, 0.0f, 1.0f);
            break;

        case Parameter::Plateau:
            settings.plateau = std::clamp(settings.plateau + direction * 0.05f, 0.0f, 1.0f);
            break;

        case Parameter::ErosionIterations:
            settings.erosion.iterations = std::clamp(settings.erosion.iterations + direction * 2, 0, 40);
            break;

        case Parameter::TalusSlope:
            settings.erosion.talusSlope = std::clamp(settings.erosion.talusSlope + direction * 0.05f, 0.0f, 2.0f);
            break;

        default:
            break;
        }

        const float maxFrequency = 0.49f / (settings.cellSize * std::pow(settings.lacunarity, static_cast<float>(settings.octaves - 1)));
        settings.frequency = std::min(settings.frequency, maxFrequency);
    }
};
