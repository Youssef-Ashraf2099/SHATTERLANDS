struct MapGenParams {
    int provinceCount;      // 40-70
    uint64_t seed;
    float ruinRuinFeatureChance = 0.15f;
};

ProvinceGraph generateMap(const MapGenParams& params,const std::unordered_map<TerrainType, TerrainData>& terrainTable);

std::vector<int> selectStartingProvinces(const ProvinceGraph& graph, int warlordCount);
// greedy farthest-point selection, see Milestone 2 Section 4 step 7