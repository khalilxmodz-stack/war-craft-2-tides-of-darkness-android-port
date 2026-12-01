#include "engine/BuildingSystem.h"
#include <algorithm>
#include <array>
#include <queue>
#include <cmath>
namespace wc2 {
bool BuildingSystem::occupied(int x,int y)const{for(const auto&b:buildings_)if(b.x==x&&b.y==y)return true;return false;}
bool BuildingSystem::place(int x,int y,BuildingType type,Map&m,Economy&e){if(x<0||y<0||x>=m.width()||y>=m.height()||!m.isWalkable(x,y)||occupied(x,y))return false;int gold=0,wood=0,hp=0;switch(type){case BuildingType::TownHall:gold=300;wood=200;hp=500;break;case BuildingType::Barracks:gold=150;wood=120;hp=300;break;case BuildingType::Farm:gold=80;wood=60;hp=150;break;}if(!e.spend(gold,wood))return false;buildings_.push_back({nextId_++,x,y,type,hp,hp,0,0,0});m.set(x,y,TileType::Rock);return true;}
bool BuildingSystem::assignBuilder(int id,std::vector<Unit>&units,const Map&map){for(auto&b:buildings_)if(b.id==id&&b.constructionProgress<100){Unit*worker=nullptr;for(auto&u:units)if(u.hp>0&&u.role==UnitRole::Worker&&u.team==b.team&&(u.task==WorkerTask::Idle||u.task==WorkerTask::Move)){worker=&u;break;}if(!worker)return false;int w=map.width(),h=map.height();std::array<std::pair<int,int>,4>dirs{{{1,0},{-1,0},{0,1},{0,-1}}};int best=100000;std::vector<std::pair<int,int>>bestPath;int bx=-1,by=-1;for(auto[dx,dy]:dirs){int tx=b.x+dx,ty=b.y+dy;if(tx<0||ty<0||tx>=w||ty>=h||!map.isWalkable(tx,ty))continue;std::vector<int>prev(w*h,-1);std::queue<int>q;auto idx=[w](int x,int y){return y*w+x;};int start=idx(worker->x,worker->y),goal=idx(tx,ty);prev[start]=start;q.push(start);while(!q.empty()){int cur=q.front();q.pop();if(cur==goal)break;int cx=cur%w,cy=cur/w;for(auto[ddx,ddy]:dirs){int nx=cx+ddx,ny=cy+ddy;if(nx<0||ny<0||nx>=w||ny>=h||!map.isWalkable(nx,ny))continue;bool blocked=false;for(const auto&u:units)if(u.hp>0&&u.id!=worker->id&&u.x==nx&&u.y==ny){blocked=true;break;}int ni=idx(nx,ny);if(blocked||prev[ni]!=-1)continue;prev[ni]=cur;q.push(ni);}}if(prev[goal]==-1)continue;std::vector<std::pair<int,int>>p;for(int cur=goal;cur!=start;cur=prev[cur])p.emplace_back(cur%w,cur/w);std::reverse(p.begin(),p.end());if(int(p.size())<best){best=int(p.size());bestPath=std::move(p);bx=tx;by=ty;}}if(bx<0)return false;worker->path=std::move(bestPath);worker->targetX=bx;worker->targetY=by;worker->moving=!worker->path.empty();worker->task=WorkerTask::Build;worker->resourceX=b.x;worker->resourceY=b.y;return true;}return false;}
bool BuildingSystem::updateConstruction(std::vector<Unit>&units,Map&){bool changed=false;for(auto&b:buildings_)if(b.constructionProgress<100){Unit*builder=nullptr;for(auto&u:units)if(u.hp>0&&u.role==UnitRole::Worker&&u.team==b.team&&u.task==WorkerTask::Build&&u.resourceX==b.x&&u.resourceY==b.y){builder=&u;break;}if(!builder||builder->moving)continue;if(std::abs(builder->x-b.x)+std::abs(builder->y-b.y)!=1)continue;b.constructionProgress=std::min(100,b.constructionProgress+1);changed=true;if(b.constructionProgress>=100){builder->task=WorkerTask::Idle;builder->resourceX=builder->resourceY=-1;}}return changed;}
bool BuildingSystem::trainUnit(int id,UnitRole role,Economy&e){for(auto&b:buildings_)if(b.id==id&&b.constructionProgress>=100){if(b.type==BuildingType::Barracks&&role==UnitRole::Soldier){if(!e.spend(100,50))return false;++b.queueCount;return true;}if(b.type==BuildingType::TownHall&&role==UnitRole::Worker){if(!e.spend(75,0))return false;++b.queueCount;return true;}}return false;}
bool BuildingSystem::updateProduction(std::vector<Unit>&units,Map&map){
 bool changed=false;
 std::vector<Unit> spawned;
 for(auto&b:buildings_)if((b.type==BuildingType::Barracks||b.type==BuildingType::TownHall)&&b.constructionProgress>=100&&b.queueCount>0){
  if(++b.productionProgress<100)continue;
  b.productionProgress=0;
  int sx=-1,sy=-1;
  for(int radius=1;radius<=2&&sx<0;++radius){
   for(int dx=-radius;dx<=radius&&sx<0;++dx){
    for(int dy=-radius;dy<=radius&&sx<0;++dy){
     if(std::abs(dx)+std::abs(dy)!=radius)continue;
     int x=b.x+dx,y=b.y+dy;
     if(x<0||y<0||x>=map.width()||y>=map.height()||!map.isWalkable(x,y))continue;
     bool blocked=std::any_of(units.begin(),units.end(),[&](const Unit&u){return u.hp>0&&u.x==x&&u.y==y;});
     blocked=blocked||std::any_of(spawned.begin(),spawned.end(),[&](const Unit&u){return u.x==x&&u.y==y;});
     if(blocked)continue;
     sx=x;sy=y;
    }
   }
  }
  if(sx>=0){
   int id=1;
   for(const auto&u:units)id=std::max(id,u.id+1);
   for(const auto&u:spawned)id=std::max(id,u.id+1);
   Unit unit{};unit.id=id;unit.x=unit.targetX=sx;unit.y=unit.targetY=sy;
   unit.team=b.team;if(b.type==BuildingType::TownHall){unit.role=UnitRole::Worker;unit.hp=unit.maxHp=60;unit.attack=4;unit.range=1;}else{unit.role=UnitRole::Soldier;unit.hp=unit.maxHp=80;unit.attack=12;unit.range=1;}
   spawned.push_back(unit);--b.queueCount;changed=true;
  }else b.productionProgress=99;
 }
 if(!spawned.empty())units.insert(units.end(),spawned.begin(),spawned.end());
 return changed;
}
} // namespace wc2
