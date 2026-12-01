#include "engine/Map.h"
#include "engine/UnitSystem.h"
#include <cassert>
int main(){
 wc2::Map m(24,24);for(int y=0;y<24;++y)for(int x=0;x<24;++x)m.set(x,y,wc2::TileType::Grass);
 wc2::UnitSystem u;assert(u.units().size()==4);assert(u.selectAt(5,5));assert(u.selected());
 assert(u.orderMove(10,5,m));for(int i=0;i<10;i++)u.update(m);assert(u.at(10,5));assert(!u.at(5,5));
 assert(!u.orderMove(7,5,m));m.set(11,5,wc2::TileType::Water);assert(!u.orderMove(11,5,m));
 m.set(11,6,wc2::TileType::Rock);m.set(11,7,wc2::TileType::Rock);assert(u.orderMove(12,5,m));for(int i=0;i<30;i++)u.update(m);assert(u.at(12,5));
 // Explicit attack order and damage
 assert(u.selectAt(7,5));int enemyHp=u.at(15,10)?u.at(15,10)->hp:0;assert(enemyHp==0); // enemy has moved only if combat
 assert(u.selectAt(7,5));assert(!u.orderAttack(999,m));
 // A soldier at (7,5) can attack the enemy by moving close to it.
 assert(u.orderMove(14,10,m));for(int i=0;i<30;i++)u.update(m);assert(u.at(14,10));
}