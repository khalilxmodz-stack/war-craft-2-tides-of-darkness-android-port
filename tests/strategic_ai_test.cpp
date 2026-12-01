#include "engine/StrategicAI.h"
#include <cassert>
int main(){
 wc2::Map map(40,30);
 for(int y=0;y<map.height();++y)for(int x=0;x<map.width();++x)map.set(x,y,wc2::TileType::Grass);
 map.set(25,15,wc2::TileType::Gold);
 map.set(24,15,wc2::TileType::Forest);
 wc2::UnitSystem units;wc2::ResourceSystem resources;wc2::Economy playerEconomy,aiEconomy;wc2::BuildingSystem buildings;wc2::StrategicAI ai;
 ai.update(map,units,resources,aiEconomy,buildings);
 bool hasWorker=false,hasTownHall=false;
 for(const auto&u:units.units())if(u.team==1&&u.role==wc2::UnitRole::Worker)hasWorker=true;
 for(const auto&b:buildings.buildings())if(b.team==1&&b.type==wc2::BuildingType::TownHall)hasTownHall=true;
 assert(hasWorker&&hasTownHall);
 for(int i=0;i<220;++i){
  ai.update(map,units,resources,aiEconomy,buildings);
  units.update(map,resources,playerEconomy,aiEconomy);
  buildings.updateConstruction(units.mutableUnits(),map);
  buildings.updateProduction(units.mutableUnits(),map);
 }
 int enemySoldiers=0,enemyWorkers=0;
 for(const auto&u:units.units())if(u.hp>0&&u.team==1){if(u.role==wc2::UnitRole::Soldier)++enemySoldiers;else ++enemyWorkers;}
 assert(enemyWorkers>=1);
 assert(enemySoldiers>=1);
 assert(buildings.buildings().size()>=1);
 assert(playerEconomy.stock().gold==500&&playerEconomy.stock().wood==300);
}
