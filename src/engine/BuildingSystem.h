#pragma once
#include "engine/Map.h"
#include "engine/Economy.h"
#include <vector>
namespace wc2 {
enum class BuildingType { TownHall, Barracks, Farm };
struct Building { int id,x,y; BuildingType type; int hp,maxHp; };
class BuildingSystem {
public:
 bool place(int x,int y,BuildingType type,Map& map,Economy& economy);
 const std::vector<Building>& buildings()const noexcept{return buildings_;}
 bool occupied(int x,int y)const;
private: std::vector<Building> buildings_; int nextId_{1};
};
}