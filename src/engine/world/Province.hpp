#pragma once

#include <vector>

#include "Terrain.hpp"

namespace sl::engine
{

class Province
{
private:
    int id;
    TerrainType terrain;

    int baseGrainYield;
    int baseIronYield;
    int baseInfluenceYield;

    int loyalty;
    int buildingCode;
    int ownerId;

    std::vector<int> neighborIds;

    SpecialFeature specialFeature;

public:
    Province(
        int id,
        TerrainType terrain,
        int grain,
        int iron,
        int influence,
        SpecialFeature feature = SpecialFeature::None
    );

    bool isWildlands() const;
    bool hasBuilding() const;

    int effectiveGrainYield(const TerrainData& terrainData) const;
    int effectiveIronYield(const TerrainData& terrainData) const;
    int effectiveInfluenceYield(const TerrainData& terrainData) const;
};

}