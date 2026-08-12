struct BuildingRegistryEntity{
    int code; //read only
    std::string name; //read only
    int grainCost,ironCost; //read only
    enum class EffectType { GrainBoost, IronBoost, InfluenceBoost, DefenseBoost, LoyaltyBoost } effectType;
    int effectMagnitude; //read only
}
class BuildingRegistry {
    std::unordered_map<int, BuildingRegistryEntity> registry; //INTERNAL
public:
    void loadFromCsv(const std::string& path); //throws InvalidCsvFormatException
    const BuildingRegistryEntity& get(int code) const; //throws if not found
    bool canAfford(int code, int grain, int iron) const;
}