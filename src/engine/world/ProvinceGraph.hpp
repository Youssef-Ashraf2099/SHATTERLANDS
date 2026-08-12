class ProvinceGraph {
    std::unordered_map<int, Province> provinces;
    std::unordered_map<int, std::vector<int>> neighbors;

public:
Province& getProvince(int id);
const Province& getProvince(int id) const;
std::vector<int> getNeighbors(int id) const;
bool areAdjacent(int a, int b) const;
std::vector<int> getProvincesOwnedBy(int warlord_id) const;
bool isFullyConnected() const;
void addProvince(Province province);
};
