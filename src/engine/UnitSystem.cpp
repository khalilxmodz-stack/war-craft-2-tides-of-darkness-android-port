#include "engine/UnitSystem.h"
#include <queue>
#include <algorithm>
namespace wc2 {
UnitSystem::UnitSystem(){units_.push_back({1,5,5,5,5,false,false});units_.push_back({2,7,5,7,5,false,false});units_.push_back({3,6,7,6,7,false,false});}
Unit* UnitSystem::at(int x,int y){for(auto&u:units_)if(u.x==x&&u.y==y)return &u;return nullptr;}
Unit* UnitSystem::selected(){for(auto&u:units_)if(u.selected)return &u;return nullptr;}
bool UnitSystem::selectAt(int x,int y){for(auto&u:units_)u.selected=false;if(auto*u=at(x,y)){u->selected=true;return true;}return false;}
bool UnitSystem::orderMove(int x,int y,const Map& map){auto*u=selected();if(!u||x<0||y<0||x>=map.width()||y>=map.height()||!map.isWalkable(x,y)||at(x,y))return false;u->targetX=x;u->targetY=y;u->moving=true;return true;}
void UnitSystem::update(const Map&map){for(auto&u:units_){if(!u.moving)continue;if(u.x==u.targetX&&u.y==u.targetY){u.moving=false;continue;}int dx=u.targetX-u.x,dy=u.targetY-u.y;int nx=u.x,ny=u.y;if(dx!=0)nx+=dx>0?1:-1;else if(dy!=0)ny+=dy>0?1:-1;if(map.isWalkable(nx,ny)&&!at(nx,ny)){u.x=nx;u.y=ny;}else u.moving=false;if(u.x==u.targetX&&u.y==u.targetY)u.moving=false;}}
}