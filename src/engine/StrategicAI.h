#pragma once
#include "engine/BuildingSystem.h"
#include "engine/UnitSystem.h"
#include "engine/ResourceSystem.h"
namespace wc2 {
// Deterministic, tick-based computer player. It deliberately reuses the same
// economy, pathfinding, gathering, construction and production rules as humans.
class StrategicAI {
public:
 void update(Map& map, UnitSystem& units, ResourceSystem& resources,
             Economy& economy, BuildingSystem& buildings);
private:
 unsigned tick_{};
 bool initialized_{};
 int baseX_{18}, baseY_{10};
 void bootstrap(Map&, UnitSystem&, Economy&, BuildingSystem&);
 void manageEconomy(Map&, UnitSystem&, ResourceSystem&, Economy&);
 void manageBase(Map&, UnitSystem&, Economy&, BuildingSystem&);
 void manageArmy(Map&, UnitSystem&, BuildingSystem&);
 bool issueGather(UnitSystem&, int unitId, int x, int y, Map&, ResourceSystem&, Economy&);
 bool issueAttack(UnitSystem&, int unitId, int targetId, Map&);
};
}