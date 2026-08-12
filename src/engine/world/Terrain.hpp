
enum class TerrainType
{
    Plains,
    Forest,
    Hills,
    Coast,
    Mountains,
    Wetlands
};
struct TerrainData {
    TerrainType type;
    int grainModifier;       // added to a province's base grain yield
    int ironModifier;
    int influenceModifier;
    int defenseBonus;        // added into CombatResolver's defenderPower
};