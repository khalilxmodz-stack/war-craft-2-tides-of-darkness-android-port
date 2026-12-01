#include "engine/BuildingSystem.h"
namespace wc2 {
bool BuildingSystem::occupied(int x,int y)const{for(const auto&b:buildings_)if(b.x==x&&b.y==y)return true;return false;}
bool BuildingSystem::place(int x,int y,BuildingType type,Map&m,Economy&e){if(x<0||y<0||x>=m.width()||y>=m.height()||!m.isWalkable(x,y)||occupied(x,y))return false;int gold=0,wood=0,hp=0;switch(type){case BuildingType::TownHall:gold=300;wood=200;hp=500;break;case BuildingType::Barracks:gold=150;wood=120;hp=300;break;case BuildingType::Farm:gold=80;wood=60;hp=150;break;}if(!e.spend(gold,wood))return false;buildings_.push_back({nextId_++,x,y,type,hp,hp});m.set(x,y,TileType::Rock);return true;}
}