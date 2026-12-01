#include "engine/ResourceSystem.h"
namespace wc2 {
bool ResourceSystem::gatherWood(int x,int y,Map&m,Economy&e){if(x<0||y<0||x>=m.width()||y>=m.height()||m.at(x,y).type!=TileType::Forest)return false;m.set(x,y,TileType::Grass);e.add(0,25);return true;}
bool ResourceSystem::gatherGold(int x,int y,Map&m,Economy&e,int amount){if(x<0||y<0||x>=m.width()||y>=m.height()||amount<=0||m.at(x,y).type!=TileType::Gold)return false;m.set(x,y,TileType::Dirt);e.add(amount,0);return true;}
}