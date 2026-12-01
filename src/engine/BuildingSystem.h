#pragma once
#include "engine/Map.h"
#include "engine/Economy.h"
#include "engine/Unit.h"
#include <vector>
#include <deque>
#include <cstddef>
namespace wc2 {
enum class BuildingType { TownHall, Barracks, Farm, GuardTower, Wall, TechCenter };
struct Building { int id,x,y; BuildingType type; int hp,maxHp; int constructionProgress{100}; int queueCount{}; int productionProgress{}; int team{0}; int cooldown{}; std::deque<UnitRole> productionQueue; bool destroyedTileCleared{}; };
class BuildingSystem {
public:
 bool place(int x,int y,BuildingType type,Map&m,Economy&e);
 bool trainUnit(int buildingId,UnitRole role,Economy&e);
 bool cancelTraining(int buildingId,std::size_t queueIndex,Economy&e,int refundPercent=50);
 int productionProgressPercent(int buildingId)const noexcept;
 bool updateProduction(std::vector<Unit>&units,Map&map);
 bool updateConstruction(std::vector<Unit>&units,Map&map);
 bool assignBuilder(int buildingId,std::vector<Unit>&units,const Map&map);
 bool updateCombat(std::vector<Unit>&units,Map&map);
 const std::vector<Projectile>& projectiles()const noexcept{return projectiles_;}
 bool researchUpgrade(int team,std::vector<Unit>&units,Economy&e);
 int techLevel(int team)const noexcept;
 bool damage(int buildingId,int amount);
 const std::vector<Building>&buildings()const noexcept{return buildings_;}
 std::vector<Building>&mutableBuildings()noexcept{return buildings_;}
 bool occupied(int x,int y)const;
private:std::vector<Building>buildings_;std::vector<Projectile>projectiles_;int nextId_{1};int techLevels_[2]{1,1};
};
}