#include "engine/Map.h"
#include "engine/UnitSystem.h"
#include <cassert>
int main(){
 wc2::Map m(20,20);for(int y=0;y<20;++y)for(int x=0;x<20;++x)m.set(x,y,wc2::TileType::Grass);
 wc2::UnitSystem u;assert(u.units().size()==3);assert(u.selectAt(5,5));assert(u.selected());
 assert(u.orderMove(10,5,m));for(int i=0;i<10;i++)u.update(m);assert(u.at(10,5));assert(!u.at(5,5));
 assert(!u.orderMove(7,5,m)); // occupied by another unit
 m.set(11,5,wc2::TileType::Water);assert(!u.orderMove(11,5,m)); // blocked target
 m.set(11,6,wc2::TileType::Rock);m.set(11,7,wc2::TileType::Rock);
 assert(u.orderMove(12,5,m));for(int i=0;i<30;i++)u.update(m);assert(u.at(12,5));
 m.set(13,5,wc2::TileType::Rock);m.set(14,4,wc2::TileType::Rock);m.set(14,6,wc2::TileType::Rock);m.set(15,5,wc2::TileType::Rock);
 assert(!u.orderMove(14,5,m)); // goal is enclosed
}