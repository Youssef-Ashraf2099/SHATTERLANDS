class Unit { //all attributes are read-only except for currentStrength
    int baseAttack, baseDefense, baseMobility;
    int grainUpkeep, ironCost;
    int currentStrength; // READ+WRITE

Unit(int atk, int def, int mob, int grainUpkeep, int ironCost, int startingStrength);
virtual ~Unit() = default;


virtual int getUnitCode() const = 0;      // pure virtual — mirrors your TITAN_CODE pattern
virtual std::string getUnitName() const = 0;
int  getEffectiveAttack() const;           // baseAttack * currentStrength, used by CombatResolver
int  getEffectiveDefense() const;
bool isDestroyed() const;                   // currentStrength <= 0
}