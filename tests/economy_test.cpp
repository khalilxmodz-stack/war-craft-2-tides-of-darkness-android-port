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
}