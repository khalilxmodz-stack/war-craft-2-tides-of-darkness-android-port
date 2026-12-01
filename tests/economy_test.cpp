#include "engine/Economy.h"
#include "engine/ResourceSystem.h"
#include "engine/BuildingSystem.h"
#include "engine/Map.h"
#include <cassert>
int main(){
 wc2::Map m(8,8);for(int y=0;y<8;y++)for(int x=0;x<8;x++)m.set(x,y,wc2::TileType::Grass);
 wc2::Economy e;wc2::ResourceSystem rs;wc2::BuildingSystem bs;
 m.set(2,2,wc2::TileType::Forest);assert(rs.gatherWood(2,2,m,e));assert(e.stock().wood==325);assert(m.at(2,2).type==wc2::TileType::Grass);assert(!rs.gatherWood(2,2,m,e));
 m.set(3,3,wc2::TileType::Gold);assert(rs.gatherGold(3,3,m,e));assert(e.stock().gold==525);assert(!rs.gatherGold(3,3,m,e));
 assert(bs.place(4,4,wc2::BuildingType::Farm,m,e));assert(e.stock().gold==445&&e.stock().wood==265);assert(bs.occupied(4,4));assert(!bs.place(4,4,wc2::BuildingType::Farm,m,e));assert(bs.place(5,5,wc2::BuildingType::TownHall,m,e));assert(!bs.place(6,6,wc2::BuildingType::Barracks,m,e)); // insufficient remaining resources
}