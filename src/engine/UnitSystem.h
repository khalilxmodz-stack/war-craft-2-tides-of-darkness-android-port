#pragma once
#include "engine/Map.h"
#include "engine/Unit.h"
#include <vector>
namespace wc2 {
class UnitSystem {
public:
 UnitSystem();
 const std::vector<Unit>& units() const noexcept{return units_;}
 Unit* at(int x,int y);
 Unit* selected();
 bool selectAt(int x,int y);
 bool orderMove(int x,int y,const Map& map);
 void update(const Map& map);
private:
 std::vector<Unit> units_;
};
}