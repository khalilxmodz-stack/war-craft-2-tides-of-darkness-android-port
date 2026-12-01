#pragma once
#include "engine/Map.h"
#include "engine/Unit.h"
#include <vector>
namespace wc2 {
class UnitSystem {
public:
 UnitSystem();
 const std::vector<Unit>& units() const noexcept{return units_;}
 Unit* at(int x,int y); Unit* selected(); bool selectAt(int x,int y);
 bool orderMove(int x,int y,const Map& map); bool orderAttack(int enemyId,const Map& map);
 void update(const Map& map);
private:
 bool occupied(int x,int y,int ignoreId=-1) const;
 bool findPath(const Unit& unit,int tx,int ty,const Map& map,std::vector<std::pair<int,int>>& path) const;
 std::vector<Unit> units_;
};
}