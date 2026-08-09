import os
import csv
import json
import math
import random
import zlib

# Directories specified by documentation
ASSETS_DATA_DIR = os.path.join("assets", "data")
ASSETS_MAP_DIR = os.path.join("assets", "map")

# -------------------------------------------------------------------
# 1. CSV Data Definitions (assets/data)
# -------------------------------------------------------------------
DATA_FILES = {
    "units.csv": {
        "headers": ["code", "name", "attack", "defense", "mobility", "grainUpkeep", "ironCost"],
        "rows": [
            [1, "Levies", 3, 2, 2, 2, 0],
            [2, "Retinue", 6, 6, 3, 3, 10],
            [3, "Siege Engine", 8, 1, 1, 4, 25]
        ]
    },
    "buildings.csv": {
        "headers": ["code", "name", "grainCost", "ironCost", "effectType", "effectMagnitude"],
        "rows": [
            [1, "Farm", 0, 5, "GrainBoost", 5],
            [2, "Mine", 5, 0, "IronBoost", 5],
            [3, "Barracks", 10, 15, "LoyaltyBoost", 10],
            [4, "Watchtower", 5, 10, "DefenseBoost", 20],
            [5, "Shrine", 5, 5, "InfluenceBoost", 3],
            [6, "Market", 10, 10, "GrainBoost", 3]
        ]
    },
    "terrains.csv": {
        "headers": ["code", "name", "grainMod", "ironMod", "influenceMod", "defenseBonus"],
        "rows": [
            [0, "Plains", 3, 0, 0, 0],
            [1, "Forest", 1, 1, 0, 5],
            [2, "Hills", 0, 3, 0, 10],
            [3, "Coast", 2, 0, 2, 0],
            [4, "Mountains", -1, 4, 0, 20],
            [5, "Wetlands", 0, 0, 1, -5]
        ]
    },
    "warlord_personalities.csv": {
        "headers": ["code", "name", "aggression", "loyaltyToPacts", "opportunism", "grudgePersistence", "expansionGreed"],
        "rows": [
            [1, "The Conqueror", 0.85, 0.20, 0.80, 0.60, 0.90],
            [2, "The Diplomat", 0.20, 0.90, 0.30, 0.40, 0.30],
            [3, "The Turncoat", 0.60, 0.10, 0.95, 0.30, 0.70],
            [4, "The Zealot", 0.70, 0.50, 0.40, 0.95, 0.50],
            [5, "The Merchant-Prince", 0.30, 0.70, 0.60, 0.50, 0.60]
        ]
    },
    "warlord_archetypes.csv": {
        "headers": ["code", "name", "startingBonusType", "startingBonusMagnitude", "unlockCost", "flavorText"],
        "rows": [
            [1, "The Warlord", "None", 0, 0, "A pragmatic leader driven by conquest."],
            [2, "The Reaver", "LevyStrength", 15, 100, "Fierce raiders who rely on massive levy hordes."],
            [3, "The Diplomat", "InfluenceBoost", 20, 150, "Masters of words who bend rivals to their will."],
            [4, "The Citadel Keeper", "DefenseBoost", 25, 200, "Defenders who construct impenetrable fortifications."]
        ]
    },
    "reckoning_templates.csv": {
        "headers": ["code", "name", "warningTurn", "arrivalTurn", "severity", "flavorText"],
        "rows": [
            [1, "The Great Horde Migration", 12, 20, 3, "A massive hostile horde approaches from the eastern plains."],
            [2, "The Iron Pestilence", 12, 19, 2, "A terrible plague weakens armies and lowers province loyalty."],
            [3, "The Grand Crusade", 13, 20, 4, "The strongest warlord unites fanatical forces in a total war."],
            [4, "The Great Succession Crisis", 11, 18, 2, "Rebellion strikes across the continent as crowns shatter."]
        ]
    },
    "diplomacy_actions.csv": {
        "headers": ["code", "name", "influenceCost", "relationshipDelta", "reputationDelta"],
        "rows": [
            [1, "Propose Alliance", 20, 20, 0],
            [2, "Offer Tribute", 10, 10, 0],
            [3, "Demand Vassalage", 40, -10, 0],
            [4, "Propose Non-Aggression Pact", 15, 10, 0],
            [5, "Incite Rebellion", 30, -50, -15],
            [6, "Declare War", 0, -40, -10]
        ]
    }
}

# -------------------------------------------------------------------
# 2. Map Graph Generation (assets/map)
# -------------------------------------------------------------------
def generate_province_graph(num_provinces=50, seed=1337):
    """Generates a province graph matching the GDD Map Generation specifications."""[cite: 1, 2]
    random.seed(seed)
    terrains = ["Plains", "Forest", "Hills", "Coast", "Mountains", "Wetlands"]
    features = ["None", "Ruin", "ResourceDeposit"]
    
    provinces = []
    
    # Generate spatial nodes (Poisson-like distance checking)
    width, height = 1000, 1000
    for i in range(1, num_provinces + 1):
        x = random.randint(50, width - 50)
        y = random.randint(50, height - 50)
        terrain = random.choice(terrains)
        feature = "Ruin" if random.random() < 0.15 else ("ResourceDeposit" if random.random() < 0.15 else "None")
        
        provinces.append({
            "id": i,
            "x": x,
            "y": y,
            "terrain": terrain,
            "baseGrainYield": random.randint(1, 5),
            "baseIronYield": random.randint(0, 4),
            "baseInfluenceYield": random.randint(0, 2),
            "specialFeature": feature,
            "neighbors": []
        })

    # Generate Adjacency Graph (Distance-based neighbor connections)
    for p1 in provinces:
        distances = []
        for p2 in provinces:
            if p1["id"] != p2["id"]:
                dist = math.hypot(p1["x"] - p2["x"], p1["y"] - p2["y"])
                distances.append((dist, p2["id"]))
        
        distances.sort(key=lambda item: item[0])
        # Connect to 3 to 5 nearest neighbors
        neighbor_count = random.randint(3, 5)
        for _, n_id in distances[:neighbor_count]:
            if n_id not in p1["neighbors"]:
                p1["neighbors"].append(n_id)
            # Ensure bidirectionality
            target = next(p for p in provinces if p["id"] == n_id)
            if p1["id"] not in target["neighbors"]:
                target["neighbors"].append(p1["id"])

    return {"seed": seed, "provinceCount": num_provinces, "provinces": provinces}


# -------------------------------------------------------------------
# 3. Pure Python PNG Writer (Outputs a visual preview map)
# -------------------------------------------------------------------
def save_simple_png(filename, width, height, draw_func):
    """Creates a basic raw PNG without third-party libraries like Pillow."""
    raw_data = bytearray()
    
    for y in range(height):
        raw_data.append(0) # Filter type 0
        for x in range(width):
            r, g, b = draw_func(x, y)
            raw_data.extend([r, g, b])

    compressed = zlib.compress(bytes(raw_data))

    def make_chunk(chunk_type, data):
        length = len(data).to_bytes(4, 'big')
        ctype = chunk_type.encode('ascii')
        crc = zlib.crc32(ctype + data).to_bytes(4, 'big')
        return length + ctype + data + crc

    png_header = b'\x89PNG\r\n\x1a\n'
    ihdr_data = (
        width.to_bytes(4, 'big') +
        height.to_bytes(4, 'big') +
        (8).to_bytes(1, 'big') +  # bit depth
        (2).to_bytes(1, 'big') +  # color type 2 (RGB)
        (0).to_bytes(3, 'big')    # compression, filter, interlace
    )
    
    idat = make_chunk("IDAT", compressed)
    ihdr = make_chunk("IHDR", ihdr_data)
    iend = make_chunk("IEND", b'')

    with open(filename, 'wb') as f:
        f.write(png_header + ihdr + idat + iend)


def render_map_png(map_data, filename, size=500):
    """Renders the generated province graph onto an image asset."""
    provinces = map_data["provinces"]
    scale = size / 1000.0

    # Rasterize map preview background and nodes
    def pixel_color(x, y):
        # Dark canvas background
        r, g, b = 25, 30, 35
        
        # Draw node points
        for p in provinces:
            px, py = int(p["x"] * scale), int(p["y"] * scale)
            dist_sq = (x - px)**2 + (y - py)**2
            if dist_sq <= 16: # Node center
                return (220, 180, 80) if p["specialFeature"] != "None" else (100, 180, 220)
            elif dist_sq <= 25: # Border
                return (10, 10, 10)
        return r, g, b

    save_simple_png(filename, size, size, pixel_color)


# -------------------------------------------------------------------
# Main Execution Flow
# -------------------------------------------------------------------
def main():
    # 1. Create Directories
    os.makedirs(ASSETS_DATA_DIR, exist_ok=True)
    os.makedirs(ASSETS_MAP_DIR, exist_ok=True)
    print(f"[+] Directoires verified:\n  - {os.path.abspath(ASSETS_DATA_DIR)}\n  - {os.path.abspath(ASSETS_MAP_DIR)}")

    # 2. Write CSV Files to assets/data
    print("\n[+] Generating CSV Assets...")
    for filename, content in DATA_FILES.items():
        file_path = os.path.join(ASSETS_DATA_DIR, filename)
        with open(file_path, mode="w", newline="", encoding="utf-8") as f:
            writer = csv.writer(f)
            writer.writerow(content["headers"])
            writer.writerows(content["rows"])
        print(f"  -> Generated: {file_path}")

    # 3. Write Map Assets to assets/map
    print("\n[+] Generating Map Assets...")
    map_data = generate_province_graph(num_provinces=50, seed=1337)
    
    # Json Graph layout
    json_path = os.path.join(ASSETS_MAP_DIR, "default_continent.json")
    with open(json_path, "w", encoding="utf-8") as f:
        json.dump(map_data, f, indent=2)
    print(f"  -> Generated Map JSON: {json_path}")

    # Visual map PNG preview
    png_path = os.path.join(ASSETS_MAP_DIR, "map_preview.png")
    render_map_png(map_data, png_path, size=500)
    print(f"  -> Generated Map Visual Preview: {png_path}")

    print("\n[✓] All data and map assets successfully created!")

if __name__ == "__main__":
    main()