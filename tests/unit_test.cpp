#include "engine/Map.h"
#include "engine/UnitSystem.h"
#include <cassert>
int main(){
 wc2::Map m(24,24);for(int y=0;y<24;++y)for(int x=0;x<24;++x)m.set(x,y,wc2::TileType::Grass);
 wc2::UnitSystem u;assert(u.units().size()==4);assert(u.selectAt(5,5));assert(u.selected());
 assert(u.orderMove(10,5,m));wc2::Economy economy;wc2::ResourceSystem rs;for(int i=0;i<10;i++)u.update(m,rs,economy);assert(u.at(10,5));assert(!u.at(5,5));
 assert(!u.orderMove(7,5,m));m.set(11,5,wc2::TileType::Water);assert(!u.orderMove(11,5,m));
 m.set(11,6,wc2::TileType::Rock);m.set(11,7,wc2::TileType::Rock);assert(u.orderMove(12,5,m));for(int i=0;i<30;i++)u.update(m,rs,economy);assert(u.at(12,5));
 // Attack orders path to an adjacent tile and combat damage.
 assert(u.selectAt(7,5));auto*enemy=u.at(15,10);assert(enemy&&enemy->team==1);int hp=enemy->hp;
 assert(u.orderAttack(enemy->id,m));for(int i=0;i<40;i++)u.update(m,rs,economy);enemy=u.at(15,10);assert(enemy&&enemy->hp<hp);
 assert(!u.orderAttack(999,m));\n // Workers can walk to a resource and gather it over time.\n assert(u.selectAt(12,5));m.set(13,5,wc2::TileType::Forest);assert(u.orderGather(13,5,m,rs,economy));for(int i=0;i<60;i++)u.update(m,rs,economy);assert(economy.stock().wood>=325);
}