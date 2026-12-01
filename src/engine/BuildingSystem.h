#pragma once
#include "engine/Map.h"
#include "engine/Economy.h"
#include "engine/Unit.h"
#include <vector>
namespace wc2 {
enum class BuildingType { TownHall, Barracks, Farm };
struct Building { int id,x,y; BuildingType type; int hp,maxHp; int constructionProgress{100}; int queueCount{}; int productionProgress{}; };
class BuildingSystem {
public:
 bool place(int x,int y,BuildingType type,Map& map,Economy& economy);
 bool trainUnit(int buildingId,UnitRole role,Economy& economy);
 bool updateProduction(std::vector<Unit>& units,Map& map);
 const std::vector<Building>& buildings()const noexcept{return buildings_;}
 bool occupied(int x,int y)const;
private: std::vector<Building> buildings_; int nextId_{1};
};
}