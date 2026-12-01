#include "engine/BuildingSystem.h"
#include "engine/ProjectileGeometry.h"
#include "engine/BlastTerrain.h"
#include <algorithm>
#include <array>
#include <queue>
#include <cmath>
#include <utility>
namespace wc2 {
namespace {
std::pair<int,int> trainingCost(UnitRole role) {
 switch(role){
  case UnitRole::Worker:return {75,0};
  case UnitRole::Soldier:return {100,50};
  case UnitRole::Archer:return {125,75};
  case UnitRole::Siege:return {220,180};
  case UnitRole::Scout:return {90,35};
 }
 return {0,0};
}
int trainingDuration(UnitRole role) {
 switch(role){
  case UnitRole::Worker:return 70;
  case UnitRole::Soldier:return 100;
  case UnitRole::Archer:return 110;
  case UnitRole::Siege:return 150;
  case UnitRole::Scout:return 75;
 }
 return 100;
}
}
bool BuildingSystem::occupied(int x,int y)const{for(const auto&b:buildings_)if(b.hp>0&&b.x==x&&b.y==y)return true;return false;}
bool BuildingSystem::place(int x,int y,BuildingType type,Map&m,Economy&e){
 if(x<0||y<0||x>=m.width()||y>=m.height()||!m.isWalkable(x,y)||occupied(x,y))return false;
 int gold=0,wood=0,hp=0;switch(type){case BuildingType::TownHall:gold=300;wood=200;hp=500;break;case BuildingType::Barracks:gold=150;wood=120;hp=300;break;case BuildingType::Farm:gold=80;wood=60;hp=150;break;case BuildingType::GuardTower:gold=125;wood=100;hp=260;break;case BuildingType::Wall:gold=12;wood=18;hp=220;break;case BuildingType::TechCenter:gold=220;wood=180;hp=350;break;}
 if(!e.spend(gold,wood))return false;buildings_.push_back({nextId_++,x,y,type,hp,hp,0,0,0});m.set(x,y,TileType::Rock);return true;
}
bool BuildingSystem::assignBuilder(int id,std::vector<Unit>&units,const Map&map){
 for(auto&b:buildings_)if(b.id==id&&b.constructionProgress<100){Unit*worker=nullptr;for(auto&u:units)if(u.hp>0&&u.role==UnitRole::Worker&&u.team==b.team&&(u.task==WorkerTask::Idle||u.task==WorkerTask::Move)){worker=&u;break;}if(!worker)return false;
  int w=map.width(),h=map.height();std::array<std::pair<int,int>,4>dirs{{{1,0},{-1,0},{0,1},{0,-1}}};int best=100000,bx=-1,by=-1;std::vector<std::pair<int,int>>bestPath;
  for(auto[dx,dy]:dirs){int tx=b.x+dx,ty=b.y+dy;if(tx<0||ty<0||tx>=w||ty>=h||!map.isWalkable(tx,ty))continue;std::vector<int>prev(w*h,-1);std::queue<int>q;auto idx=[w](int x,int y){return y*w+x;};int start=idx(worker->x,worker->y),goal=idx(tx,ty);prev[start]=start;q.push(start);
   while(!q.empty()){int cur=q.front();q.pop();if(cur==goal)break;int cx=cur%w,cy=cur/w;for(auto[ddx,ddy]:dirs){int nx=cx+ddx,ny=cy+ddy;if(nx<0||ny<0||nx>=w||ny>=h||!map.isWalkable(nx,ny))continue;bool blocked=false;for(const auto&u:units)if(u.hp>0&&u.id!=worker->id&&u.x==nx&&u.y==ny){blocked=true;break;}int ni=idx(nx,ny);if(blocked||prev[ni]!=-1)continue;prev[ni]=cur;q.push(ni);}}
   if(prev[goal]==-1)continue;std::vector<std::pair<int,int>>p;for(int cur=goal;cur!=start;cur=prev[cur])p.emplace_back(cur%w,cur/w);std::reverse(p.begin(),p.end());if(int(p.size())<best){best=int(p.size());bestPath=std::move(p);bx=tx;by=ty;}
  }
  if(bx<0)return false;worker->path=std::move(bestPath);worker->targetX=bx;worker->targetY=by;worker->moving=!worker->path.empty();worker->task=WorkerTask::Build;worker->resourceX=b.x;worker->resourceY=b.y;return true;
 }return false;
}
bool BuildingSystem::updateConstruction(std::vector<Unit>&units,Map&){
 bool changed=false;
 for(auto&b:buildings_)if(b.hp>0&&b.constructionProgress<100){
  int builders=0;
  for(const auto&u:units)if(u.hp>0&&u.role==UnitRole::Worker&&u.team==b.team&&u.task==WorkerTask::Build&&u.resourceX==b.x&&u.resourceY==b.y&&!u.moving&&std::abs(u.x-b.x)+std::abs(u.y-b.y)==1)++builders;
  if(builders==0)continue;
  const int workRate=std::min(3,1+(builders-1)/2);
  b.constructionProgress=std::min(100,b.constructionProgress+workRate);changed=true;
  if(b.constructionProgress>=100)for(auto&u:units)if(u.task==WorkerTask::Build&&u.resourceX==b.x&&u.resourceY==b.y){u.task=WorkerTask::Idle;u.resourceX=u.resourceY=-1;u.path.clear();u.moving=false;}
 }
 for(auto&u:units)if(u.hp>0&&u.task==WorkerTask::Build){
  const bool active=std::any_of(buildings_.begin(),buildings_.end(),[&](const Building&b){return b.hp>0&&b.constructionProgress<100&&b.team==u.team&&b.x==u.resourceX&&b.y==u.resourceY;});
  if(!active){u.task=WorkerTask::Idle;u.resourceX=u.resourceY=-1;u.path.clear();u.moving=false;}
 }
 return changed;
}
bool BuildingSystem::trainUnit(int id,UnitRole role,Economy&e){
 for(auto&b:buildings_)if(b.id==id&&b.hp>0&&b.constructionProgress>=100){
  if(b.productionQueue.size()>=8)return false;
  bool allowed=false;
  if(b.type==BuildingType::TownHall&&role==UnitRole::Worker)allowed=true;
  if(b.type==BuildingType::Barracks){
   if(role==UnitRole::Soldier||role==UnitRole::Archer||role==UnitRole::Scout)allowed=true;
   if(role==UnitRole::Siege)for(const auto&tech:buildings_)if(tech.hp>0&&tech.team==b.team&&tech.type==BuildingType::TechCenter&&tech.constructionProgress>=100){allowed=true;break;}
  }
  if(!allowed)return false;
  const auto[gold,wood]=trainingCost(role);
  if(!e.spend(gold,wood))return false;
  b.productionQueue.push_back(role);b.queueCount=int(b.productionQueue.size());return true;
 }
 return false;
}
bool BuildingSystem::cancelTraining(int id,std::size_t queueIndex,Economy&e,int refundPercent){
 if(refundPercent<0||refundPercent>100)return false;
 for(auto&b:buildings_)if(b.id==id&&b.hp>0){
  if(queueIndex>=b.productionQueue.size())return false;
  auto it=b.productionQueue.begin()+static_cast<std::ptrdiff_t>(queueIndex);
  const auto[gold,wood]=trainingCost(*it);
  b.productionQueue.erase(it);
  e.add(gold*refundPercent/100,wood*refundPercent/100);
  if(queueIndex==0)b.productionProgress=0;
  b.queueCount=int(b.productionQueue.size());
  return true;
 }
 return false;
}
int BuildingSystem::productionProgressPercent(int id)const noexcept{
 for(const auto&b:buildings_)if(b.id==id){
  if(b.productionQueue.empty())return 0;
  const int duration=trainingDuration(b.productionQueue.front());
  return std::clamp(b.productionProgress*100/duration,0,100);
 }
 return -1;
}
bool BuildingSystem::updateProduction(std::vector<Unit>&units,Map&map){
 bool changed=false;std::vector<Unit>spawned;
 for(auto&b:buildings_)if(b.hp>0&&(b.type==BuildingType::Barracks||b.type==BuildingType::TownHall)&&b.constructionProgress>=100&&!b.productionQueue.empty()){
  const int duration=trainingDuration(b.productionQueue.front());
  if(++b.productionProgress<duration)continue;
  int sx=-1,sy=-1;
  for(int radius=1;radius<=3&&sx<0;++radius){
   for(int dx=-radius;dx<=radius&&sx<0;++dx)for(int dy=-radius;dy<=radius&&sx<0;++dy){
    if(std::abs(dx)+std::abs(dy)!=radius)continue;
    const int x=b.x+dx,y=b.y+dy;
    if(x<0||y<0||x>=map.width()||y>=map.height()||!map.isWalkable(x,y)||occupied(x,y))continue;
    const bool unitBlocked=std::any_of(units.begin(),units.end(),[&](const Unit&u){return u.hp>0&&u.x==x&&u.y==y;});
    const bool reserved=std::any_of(spawned.begin(),spawned.end(),[&](const Unit&u){return u.x==x&&u.y==y;});
    if(!unitBlocked&&!reserved){sx=x;sy=y;}
   }
  }
  if(sx<0){b.productionProgress=duration-1;continue;}
  int nextId=1;
  for(const auto&u:units)nextId=std::max(nextId,u.id+1);
  for(const auto&u:spawned)nextId=std::max(nextId,u.id+1);
  Unit unit{};unit.id=nextId;unit.x=unit.targetX=sx;unit.y=unit.targetY=sy;unit.team=b.team;unit.role=b.productionQueue.front();
  const int level=techLevel(b.team);
  switch(unit.role){
   case UnitRole::Worker:unit.hp=unit.maxHp=60+level*5;unit.attack=4+level;unit.range=1;break;
   case UnitRole::Soldier:unit.hp=unit.maxHp=80+level*10;unit.attack=12+level*2;unit.range=1;break;
   case UnitRole::Archer:unit.hp=unit.maxHp=58+level*5;unit.attack=10+level*2;unit.range=4;break;
   case UnitRole::Siege:unit.hp=unit.maxHp=125+level*8;unit.attack=34+level*4;unit.range=5;break;
   case UnitRole::Scout:unit.hp=unit.maxHp=68+level*5;unit.attack=8+level;unit.range=2;break;
  }
  spawned.push_back(unit);b.productionQueue.pop_front();b.queueCount=int(b.productionQueue.size());b.productionProgress=0;changed=true;
 }
 if(!spawned.empty())units.insert(units.end(),spawned.begin(),spawned.end());
 return changed;
}
bool BuildingSystem::updateCombat(std::vector<Unit>&units,Map&map){
 bool changed=false;
 // Siege engines and other units fire physical shots at structures only with a clear firing lane.
 for(auto&u:units)if(u.hp>0&&u.task==WorkerTask::AttackBuilding){
  auto target=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&v){return v.id==u.attackTargetId&&v.hp>0&&v.team!=u.team;});
  if(target==buildings_.end()){u.task=WorkerTask::Idle;u.attackTargetId=-1;continue;}
  int distance=std::abs(u.x-target->x)+std::abs(u.y-target->y);
  if(distance<=u.range&&u.cooldown<=0&&hasProjectileLineOfSight(map,u.x,u.y,target->x,target->y)){
   int damage=u.role==UnitRole::Siege?(u.attack+2)*2:u.attack+2;
   projectiles_.push_back({float(u.x),float(u.y),float(target->x),float(target->y),u.role==UnitRole::Siege?0.18f:0.32f,u.id,target->id,damage,u.team,true,u.role==UnitRole::Siege?2.0f:0.0f,u.role==UnitRole::Siege});
   u.cooldown=u.role==UnitRole::Siege?28:16;changed=true;
  }
 }
 // Guard towers use the same projectile and obstruction rules as mobile ranged units.
 for(auto&b:buildings_)if(b.hp>0&&b.type==BuildingType::GuardTower&&b.constructionProgress>=100){
  if(b.cooldown>0){--b.cooldown;continue;}
  Unit*target=nullptr;int best=7;
  for(auto&u:units)if(u.hp>0&&u.team!=b.team){
   int d=std::abs(u.x-b.x)+std::abs(u.y-b.y);
   if(d<best&&hasProjectileLineOfSight(map,b.x,b.y,u.x,u.y)){best=d;target=&u;}
  }
  if(target){projectiles_.push_back({float(b.x),float(b.y),float(target->x),float(target->y),0.38f,b.id,target->id,18+techLevel(b.team)*2,b.team,false});b.cooldown=18;changed=true;}
 }
 // Advance, collide with terrain, then resolve damage only if the intended target is still present.
 for(std::size_t i=0;i<projectiles_.size();){
  auto&p=projectiles_[i];float dx=p.targetX-p.x,dy=p.targetY-p.y;
  float distance=std::sqrt(dx*dx+dy*dy);float nx=p.x,ny=p.y;
  if(distance>0.0001f){float step=std::min(p.speed,distance);nx+=dx/distance*step;ny+=dy/distance*step;}
  const float oldX=p.x,oldY=p.y;
  if(!projectileSegmentClear(map,oldX,oldY,nx,ny)){projectiles_.erase(projectiles_.begin()+static_cast<std::ptrdiff_t>(i));continue;}
  // Siege shots are physical: units entering the flight lane can intercept them.
  if(p.targetsBuilding){
   const float sx=nx-oldX,sy=ny-oldY,lengthSq=sx*sx+sy*sy;
   Unit*impact=nullptr;float impactT=2.0f;
   for(auto&victim:units)if(victim.hp>0&&victim.id!=p.sourceId){
    const float vx=float(victim.x)-oldX,vy=float(victim.y)-oldY;
    const float t=lengthSq>0.000001f?std::clamp((vx*sx+vy*sy)/lengthSq,0.0f,1.0f):0.0f;
    const float ex=oldX+t*sx-float(victim.x),ey=oldY+t*sy-float(victim.y);
    if(ex*ex+ey*ey<=0.30f*0.30f&&t<impactT){impact=&victim;impactT=t;}
   }
   if(impact){
    if(p.explosive){
     const float impactX=oldX+impactT*sx,impactY=oldY+impactT*sy;
     applyBlastTerrain(map,impactX,impactY,p.splashRadius);
     for(auto&v:units)if(v.hp>0&&v.team!=p.team){
      const float rx=float(v.x)-impactX,ry=float(v.y)-impactY;
      const int dmg=calculateSplashDamage(p.damage,rx*rx+ry*ry,p.splashRadius);
      if(dmg>0){v.hp=std::max(0,v.hp-dmg);changed=true;}
     }
     for(auto&bld:buildings_)if(bld.hp>0&&bld.team!=p.team){
      const float rx=float(bld.x)-impactX,ry=float(bld.y)-impactY;
      const int dmg=calculateSplashDamage(p.damage,rx*rx+ry*ry,p.splashRadius);
      if(dmg>0){bld.hp=std::max(0,bld.hp-dmg);changed=true;}
     }
    }else if(impact->team!=p.team){impact->hp=std::max(0,impact->hp-p.damage);changed=true;}
    projectiles_.erase(projectiles_.begin()+static_cast<std::ptrdiff_t>(i));continue;
   }
  }
  p.x=nx;p.y=ny;
  if(distance<=p.speed+0.0001f){
   if(p.targetsBuilding){
    auto target=std::find_if(buildings_.begin(),buildings_.end(),[&](const Building&v){return v.id==p.targetId&&v.hp>0&&v.team!=p.team;});
    if(target!=buildings_.end()&&std::abs(target->x-p.targetX)<=0.6f&&std::abs(target->y-p.targetY)<=0.6f){
     const int impactX=target->x,impactY=target->y;
     if(p.explosive)applyBlastTerrain(map,float(impactX),float(impactY),p.splashRadius);
     target->hp=std::max(0,target->hp-p.damage);changed=true;
     if(p.explosive){
      for(auto&bld:buildings_)if(bld.hp>0&&bld.team!=p.team&&bld.id!=target->id){
       const float rx=float(bld.x-impactX),ry=float(bld.y-impactY);
       const int splash=calculateSplashDamage(p.damage,rx*rx+ry*ry,p.splashRadius);
       if(splash>0)bld.hp=std::max(0,bld.hp-splash);
      }
      for(auto&v:units)if(v.hp>0&&v.team!=p.team){
       const float rx=float(v.x-impactX),ry=float(v.y-impactY);
       const int splash=calculateSplashDamage(p.damage,rx*rx+ry*ry,p.splashRadius);
       if(splash>0)v.hp=std::max(0,v.hp-splash);
      }
     }
     for(auto&bld:buildings_)if(bld.hp==0){map.set(bld.x,bld.y,TileType::Grass);for(auto&u:units)if(u.task==WorkerTask::AttackBuilding&&u.attackTargetId==bld.id){u.task=WorkerTask::Idle;u.attackTargetId=-1;}}
    }
   }else{
    for(auto&victim:units)if(victim.id==p.targetId&&victim.hp>0&&victim.team!=p.team&&std::abs(victim.x-p.targetX)<=1&&std::abs(victim.y-p.targetY)<=1){victim.hp=std::max(0,victim.hp-p.damage);changed=true;break;}
   }
   projectiles_.erase(projectiles_.begin()+static_cast<std::ptrdiff_t>(i));continue;
  }
  ++i;
 }
 for(auto&bld:buildings_)if(bld.hp<=0&&!bld.destroyedTileCleared){
  if(bld.x>=0&&bld.y>=0&&bld.x<map.width()&&bld.y<map.height())map.set(bld.x,bld.y,TileType::Grass);
  bld.destroyedTileCleared=true;
  for(auto&u:units)if(u.task==WorkerTask::AttackBuilding&&u.attackTargetId==bld.id){u.task=WorkerTask::Idle;u.attackTargetId=-1;u.path.clear();u.moving=false;}
 }
 return changed;
}
bool BuildingSystem::researchUpgrade(int team,std::vector<Unit>&units,Economy&e){if(team<0||team>1)return false;bool ready=false;for(const auto&b:buildings_)if(b.hp>0&&b.team==team&&b.type==BuildingType::TechCenter&&b.constructionProgress>=100)ready=true;if(!ready||techLevels_[team]>=4||!e.spend(180+techLevels_[team]*80,140+techLevels_[team]*50))return false;++techLevels_[team];for(auto&u:units)if(u.hp>0&&u.team==team){u.maxHp+=10;u.hp=std::min(u.maxHp,u.hp+10);u.attack+=2;}return true;}
int BuildingSystem::techLevel(int team)const noexcept{return team>=0&&team<2?techLevels_[team]:1;}
bool BuildingSystem::damage(int id,int amount){for(auto&b:buildings_)if(b.id==id&&b.hp>0){b.hp=std::max(0,b.hp-std::max(0,amount));return true;}return false;}
} // namespace wc2
