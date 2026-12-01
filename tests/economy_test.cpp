#include "engine/Economy.h"
#include "engine/ResourceSystem.h"
#include "engine/BuildingSystem.h"
#include "engine/Map.h"
#include "engine/UnitSystem.h"
#include <cassert>
#include <cstdio>
int main(){
 std::fprintf(stderr,"stage0\\n");wc2::Map m(12,12);for(int y=0;y<12;y++)for(int x=0;x<12;x++)m.set(x,y,wc2::TileType::Grass);
 std::fprintf(stderr,"stage1\\n");wc2::Economy e;wc2::ResourceSystem rs;wc2::BuildingSystem bs;wc2::UnitSystem us;
 m.set(2,2,wc2::TileType::Forest);assert(rs.gatherWood(2,2,m,e));assert(e.stock().wood==325);assert(m.at(2,2).type==wc2::TileType::Grass);assert(!rs.gatherWood(2,2,m,e));
 m.set(3,3,wc2::TileType::Gold);assert(rs.gatherGold(3,3,m,e));assert(e.stock().gold==525);assert(!rs.gatherGold(3,3,m,e));
 assert(bs.place(8,8,wc2::BuildingType::Farm,m,e));assert(e.stock().gold==445&&e.stock().wood==265);assert(bs.occupied(8,8));assert(!bs.place(8,8,wc2::BuildingType::Farm,m,e));
 std::fprintf(stderr,"stage2\\n"); // Assign worker, route to adjacent tile, and let construction finish.
 auto bid=bs.buildings().back().id;assert(bs.assignBuilder(bid,us.mutableUnits(),m));
 for(int i=0;i<160;i++){us.update(m,rs,e);bs.updateConstruction(us.mutableUnits(),m);} std::fprintf(stderr,"stage3\\n");
 assert(bs.buildings().back().constructionProgress==100);
 // Completed barracks queues a soldier and safely searches spawn tiles.
 std::fprintf(stderr,"stage4\\n");wc2::BuildingSystem production;wc2::Economy pe;wc2::Map pm(12,12);for(int y=0;y<12;y++)for(int x=0;x<12;x++)pm.set(x,y,wc2::TileType::Grass);
 assert(production.place(5,5,wc2::BuildingType::Barracks,pm,pe));auto barracks=production.buildings().back().id;
 auto& list=production.mutableBuildings();list.back().constructionProgress=100;
 std::fprintf(stderr,"stage5\\n");assert(production.trainUnit(barracks,wc2::UnitRole::Soldier,pe));std::vector<wc2::Unit> units;for(int i=0;i<100;i++)production.updateProduction(units,pm);std::fprintf(stderr,"stage6\\n");assert(units.size()==1&&units[0].role==wc2::UnitRole::Soldier);
 // Barracks supports three specialist combat roles with distinct stats and ranges.
 wc2::Economy specialistEconomy;specialistEconomy.add(1500,1200);wc2::Map specialistMap(20,20);for(int y=0;y<20;++y)for(int x=0;x<20;++x)specialistMap.set(x,y,wc2::TileType::Grass);
 wc2::BuildingSystem specialistBuildings;assert(specialistBuildings.place(8,8,wc2::BuildingType::Barracks,specialistMap,specialistEconomy));int specialistBarracks=specialistBuildings.buildings().back().id;specialistBuildings.mutableBuildings().back().constructionProgress=100;
 assert(!specialistBuildings.trainUnit(specialistBarracks,wc2::UnitRole::Siege,specialistEconomy));
 assert(specialistBuildings.place(12,8,wc2::BuildingType::TechCenter,specialistMap,specialistEconomy));specialistBuildings.mutableBuildings().back().constructionProgress=100;
 assert(specialistBuildings.trainUnit(specialistBarracks,wc2::UnitRole::Archer,specialistEconomy));
 assert(specialistBuildings.trainUnit(specialistBarracks,wc2::UnitRole::Scout,specialistEconomy));
 assert(specialistBuildings.trainUnit(specialistBarracks,wc2::UnitRole::Siege,specialistEconomy));
 assert(specialistBuildings.buildings().back().productionQueue.empty()==false || specialistBuildings.buildings().front().productionQueue.size()==3);
 std::vector<wc2::Unit> specialists;for(int i=0;i<300;++i)specialistBuildings.updateProduction(specialists,specialistMap);
 assert(specialists.size()==3);
 assert(specialists[0].role==wc2::UnitRole::Archer&&specialists[0].range==4&&specialists[0].attack<specialists[2].attack);
 assert(specialists[1].role==wc2::UnitRole::Scout&&specialists[1].range==2);
 assert(specialists[2].role==wc2::UnitRole::Siege&&specialists[2].range==5&&specialists[2].attack>=30);
 // Siege weapons can bombard structures from range and deal dedicated bonus damage.
 auto&targetBuilding=specialistBuildings.mutableBuildings().front();targetBuilding.team=1;int structureHp=targetBuilding.hp;
 wc2::Unit siegeAttacker{};siegeAttacker.id=99;siegeAttacker.team=0;siegeAttacker.role=wc2::UnitRole::Siege;siegeAttacker.x=8;siegeAttacker.y=13;siegeAttacker.range=5;siegeAttacker.attack=34;siegeAttacker.task=wc2::WorkerTask::AttackBuilding;siegeAttacker.attackTargetId=targetBuilding.id;
 std::vector<wc2::Unit> siegeGroup{siegeAttacker};
 // A rock wall blocks siege line-of-fire before a projectile is created.
 specialistMap.set(8,10,wc2::TileType::Rock);
 assert(!specialistBuildings.updateCombat(siegeGroup,specialistMap));
 assert(specialistBuildings.projectiles().empty()&&targetBuilding.hp==structureHp);
 specialistMap.set(8,10,wc2::TileType::Grass);
 // A unit that steps into a launched siege shot physically intercepts it.
 wc2::Unit interceptor{};interceptor.id=100;interceptor.team=1;interceptor.role=wc2::UnitRole::Worker;interceptor.x=7;interceptor.y=11;interceptor.hp=interceptor.maxHp=100;
 siegeGroup.push_back(interceptor);
 assert(specialistBuildings.updateCombat(siegeGroup,specialistMap));
 assert(!specialistBuildings.projectiles().empty()&&targetBuilding.hp==structureHp);
 siegeGroup.back().x=8;siegeGroup.back().y=11;
 for(int i=0;i<16;++i){specialistBuildings.updateCombat(siegeGroup,specialistMap);if(siegeGroup[0].cooldown>0)--siegeGroup[0].cooldown;}
 assert(siegeGroup.back().hp<100&&targetBuilding.hp==structureHp);

}