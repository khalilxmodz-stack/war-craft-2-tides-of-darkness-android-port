#include "engine/UnitSystem.h"
#include "engine/ProjectileGeometry.h"
#include "engine/BlastTerrain.h"
#include <queue>
#include <algorithm>
#include <array>
#include <cstdlib>
#include <cmath>
#include <limits>
namespace wc2 {
UnitSystem::UnitSystem(){units_.push_back({1,5,5,5,5,false,false,60,60,{},0,UnitRole::Worker,4,1,0});units_.push_back({2,7,5,7,5,false,false,80,80,{},0,UnitRole::Soldier,12,1,0});units_.push_back({3,6,7,6,7,false,false,80,80,{},0,UnitRole::Soldier,12,1,0});units_.push_back({4,15,10,15,10,false,false,80,80,{},1,UnitRole::Soldier,10,1,0});}
bool UnitSystem::hasLineOfSight(const Map&m,int x0,int y0,int x1,int y1)const{return hasProjectileLineOfSight(m,x0,y0,x1,y1);}
Unit* UnitSystem::at(int x,int y){for(auto&u:units_)if(u.hp>0&&u.x==x&&u.y==y)return &u;return nullptr;}
Unit* UnitSystem::selected(){for(auto&u:units_)if(u.selected)return &u;return nullptr;}
bool UnitSystem::occupied(int x,int y,int ignoreId)const{for(const auto&u:units_)if(u.hp>0&&u.id!=ignoreId&&u.x==x&&u.y==y)return true;return false;}
void UnitSystem::clearSelection()noexcept{for(auto&u:units_)u.selected=false;}
int UnitSystem::selectedCount()const noexcept{return int(std::count_if(units_.begin(),units_.end(),[](const Unit&u){return u.hp>0&&u.team==0&&u.selected;}));}
bool UnitSystem::selectAt(int x,int y,bool additive){if(!additive)clearSelection();if(auto*u=at(x,y)){if(u->team==0){u->selected=true;return true;}return false;}return false;}
int UnitSystem::selectInRect(int x0,int y0,int x1,int y1,bool additive){
 if(!additive)clearSelection();if(x0>x1)std::swap(x0,x1);if(y0>y1)std::swap(y0,y1);int count=0;
 for(auto&u:units_)if(u.hp>0&&u.team==0&&u.x>=x0&&u.x<=x1&&u.y>=y0&&u.y<=y1){u.selected=true;++count;}
 return count;
}
bool UnitSystem::findPath(const Unit&u,int tx,int ty,const Map&m,std::vector<std::pair<int,int>>&out)const{
 if(tx<0||ty<0||tx>=m.width()||ty>=m.height()||!m.isWalkable(tx,ty)||occupied(tx,ty,u.id))return false;
 const int w=m.width(),h=m.height(),inf=std::numeric_limits<int>::max()/4;
 std::vector<int>cost(static_cast<std::size_t>(w*h),inf),prev(static_cast<std::size_t>(w*h),-1);
 using Node=std::pair<int,int>;std::priority_queue<Node,std::vector<Node>,std::greater<Node>>q;
 auto idx=[w](int x,int y){return y*w+x;};int start=idx(u.x,u.y),goal=idx(tx,ty);cost[start]=0;q.push({0,start});
 constexpr std::array<std::pair<int,int>,4>dirs{{{1,0},{-1,0},{0,1},{0,-1}}};
 while(!q.empty()){auto[dist,cur]=q.top();q.pop();if(dist!=cost[cur])continue;if(cur==goal)break;int x=cur%w,y=cur/w;
  for(auto[dx,dy]:dirs){int nx=x+dx,ny=y+dy;if(nx<0||ny<0||nx>=w||ny>=h||!m.isWalkable(nx,ny)||occupied(nx,ny,u.id))continue;
   int step=10;switch(m.at(nx,ny).type){case TileType::Grass:step=10;break;case TileType::Dirt:step=8;break;case TileType::Forest:step=20;break;case TileType::Gold:step=12;break;default:break;}
   int ni=idx(nx,ny),next=dist+step;if(next<cost[ni]){cost[ni]=next;prev[ni]=cur;q.push({next,ni});}
  }
 }
 if(cost[goal]==inf)return false;out.clear();for(int cur=goal;cur!=start;cur=prev[cur])out.emplace_back(cur%w,cur/w);std::reverse(out.begin(),out.end());return true;
}
int UnitSystem::pathCost(const Unit&u,int x,int y,const Map&m)const{std::vector<std::pair<int,int>>p;if(!findPath(u,x,y,m,p))return std::numeric_limits<int>::max()/4;int total=0;for(const auto&v:p){switch(m.at(v.first,v.second).type){case TileType::Dirt:total+=8;break;case TileType::Forest:total+=20;break;case TileType::Gold:total+=12;break;default:total+=10;break;}}return total;}
bool UnitSystem::orderMove(int x,int y,const Map&m){auto*u=selected();if(!u||x<0||y<0||x>=m.width()||y>=m.height())return false;std::vector<std::pair<int,int>>p;if(!findPath(*u,x,y,m,p))return false;u->task=WorkerTask::Move;u->targetX=x;u->targetY=y;u->path=std::move(p);u->moving=!u->path.empty();return true;}
bool UnitSystem::orderFormationSelected(int x,int y,int formation,const Map&m){
 std::vector<int>ids;for(const auto&u:units_)if(u.hp>0&&u.team==0&&u.selected&&isCombatRole(u.role))ids.push_back(u.id);
 if(ids.empty())return false;bool issued=false;std::vector<std::pair<int,int>>reserved;const int count=int(ids.size());
 for(int i=0;i<count;++i){Unit*unit=nullptr;for(auto&v:units_)if(v.id==ids[i]&&v.hp>0){unit=&v;break;}if(!unit)continue;
 int ox=0,oy=0;const int row=i/4,col=i%4;
 if(formation==0){ox=i-(count-1)/2;oy=0;}else if(formation==1){ox=(i%2==0?0:1);oy=row;}else{ox=col-row;oy=row;}
 int tx=std::clamp(x+ox,0,m.width()-1),ty=std::clamp(y+oy,0,m.height()-1);
 if(std::find(reserved.begin(),reserved.end(),std::pair<int,int>{tx,ty})!=reserved.end())continue;
 std::vector<std::pair<int,int>>path;if(!findPath(*unit,tx,ty,m,path))continue;
 unit->task=WorkerTask::Move;unit->attackTargetId=-1;unit->resourceX=unit->resourceY=-1;unit->targetX=tx;unit->targetY=ty;unit->path=std::move(path);unit->moving=!unit->path.empty();reserved.emplace_back(tx,ty);issued=true;
 }return issued;
}
bool UnitSystem::orderMoveSelected(int x,int y,const Map&m){
 if(x<0||y<0||x>=m.width()||y>=m.height())return false;
 std::vector<int>ids;for(const auto&u:units_)if(u.hp>0&&u.team==0&&u.selected)ids.push_back(u.id);
 std::vector<std::pair<int,int>>reserved;bool issued=false;
 for(int id:ids){Unit*unit=nullptr;for(auto&candidate:units_)if(candidate.id==id&&candidate.hp>0){unit=&candidate;break;}if(!unit)continue;
  int bx=-1,by=-1,best=std::numeric_limits<int>::max();std::vector<std::pair<int,int>>bestPath;
  for(int radius=0;radius<=3;++radius){for(int cy=std::max(0,y-radius);cy<=std::min(m.height()-1,y+radius);++cy)for(int cx=std::max(0,x-radius);cx<=std::min(m.width()-1,x+radius);++cx){
   if(std::abs(cx-x)+std::abs(cy-y)!=radius||!m.isWalkable(cx,cy)||occupied(cx,cy,id))continue;
   if(std::find(reserved.begin(),reserved.end(),std::pair<int,int>{cx,cy})!=reserved.end())continue;
   std::vector<std::pair<int,int>>path;if(!findPath(*unit,cx,cy,m,path))continue;
   int score=pathCost(*unit,cx,cy,m)+radius*6;if(score<best){best=score;bx=cx;by=cy;bestPath=std::move(path);}
  }if(bx>=0)break;}
  if(bx<0)continue;unit->task=WorkerTask::Move;unit->attackTargetId=-1;unit->resourceX=unit->resourceY=-1;unit->targetX=bx;unit->targetY=by;unit->path=std::move(bestPath);unit->moving=!unit->path.empty();reserved.emplace_back(bx,by);issued=true;
 }
 return issued;
}
bool UnitSystem::orderGatherSelected(int x,int y,Map&m,ResourceSystem&rs,Economy&e){
 std::vector<int>ids;std::vector<bool>old;for(const auto&u:units_){old.push_back(u.selected);if(u.hp>0&&u.team==0&&u.selected&&u.role==UnitRole::Worker)ids.push_back(u.id);}
 bool issued=false;for(int id:ids){for(auto&u:units_)u.selected=false;Unit*current=nullptr;for(auto&u:units_)if(u.id==id&&u.hp>0){current=&u;break;}if(current){current->selected=true;issued=orderGather(x,y,m,rs,e)||issued;}}
 for(std::size_t i=0;i<units_.size()&&i<old.size();++i)units_[i].selected=old[i];return issued;
}
bool UnitSystem::orderGather(int x,int y,Map&m,ResourceSystem&,Economy&){auto*u=selected();if(!u||u->role!=UnitRole::Worker||x<0||y<0||x>=m.width()||y>=m.height())return false;auto type=m.at(x,y).type;if(type!=TileType::Forest&&type!=TileType::Gold)return false;int bx=-1,by=-1,best=std::numeric_limits<int>::max();std::vector<std::pair<int,int>>bp;for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy){if(std::abs(dx)+std::abs(dy)!=1)continue;int ax=x+dx,ay=y+dy;std::vector<std::pair<int,int>>candidate;if(ax<0||ay<0||ax>=m.width()||ay>=m.height()||!m.isWalkable(ax,ay)||occupied(ax,ay,u->id))continue;if(findPath(*u,ax,ay,m,candidate)&&int(candidate.size())<best){best=int(candidate.size());bx=ax;by=ay;bp=std::move(candidate);}}if(bx<0)return false;u->resourceX=x;u->resourceY=y;u->task=type==TileType::Forest?WorkerTask::GatherWood:WorkerTask::GatherGold;u->path=std::move(bp);u->moving=!u->path.empty();u->targetX=bx;u->targetY=by;u->gatherTimer=0;return true;}
bool UnitSystem::orderAttackSelected(int enemyId,const Map&m){
 std::vector<int>ids;std::vector<bool>old;for(const auto&u:units_){old.push_back(u.selected);if(u.hp>0&&u.team==0&&u.selected&&isCombatRole(u.role))ids.push_back(u.id);}
 bool issued=false;for(int id:ids){for(auto&u:units_)u.selected=false;Unit*current=nullptr;for(auto&u:units_)if(u.id==id&&u.hp>0){current=&u;break;}if(current){current->selected=true;issued=orderAttack(enemyId,m)||issued;}}
 for(std::size_t i=0;i<units_.size()&&i<old.size();++i)units_[i].selected=old[i];return issued;
}
bool UnitSystem::orderAttack(int enemyId,const Map&m){auto*u=selected();if(!u||!isCombatRole(u->role))return false;auto it=std::find_if(units_.begin(),units_.end(),[&](const Unit&e){return e.id==enemyId&&e.hp>0&&e.team!=u->team;});if(it==units_.end())return false;int d=std::abs(u->x-it->x)+std::abs(u->y-it->y);if(d<=u->range&&hasLineOfSight(m,u->x,u->y,it->x,it->y)){u->task=WorkerTask::Attack;u->attackTargetId=enemyId;u->targetX=u->x;u->targetY=u->y;u->path.clear();u->moving=false;return true;}int bx=-1,by=-1,best=std::numeric_limits<int>::max();std::vector<std::pair<int,int>>bp;for(int ax=it->x-u->range;ax<=it->x+u->range;++ax)for(int ay=it->y-u->range;ay<=it->y+u->range;++ay){if(std::abs(ax-it->x)+std::abs(ay-it->y)>u->range||!hasLineOfSight(m,ax,ay,it->x,it->y)||ax<0||ay<0||ax>=m.width()||ay>=m.height()||occupied(ax,ay,u->id)||!m.isWalkable(ax,ay))continue;std::vector<std::pair<int,int>>p;if(findPath(*u,ax,ay,m,p)){int route=pathCost(*u,ax,ay,m);if(route<best){best=route;bx=ax;by=ay;bp=std::move(p);}}}if(bx<0)return false;u->task=WorkerTask::Attack;u->attackTargetId=enemyId;u->targetX=bx;u->targetY=by;u->path=std::move(bp);u->moving=!u->path.empty();return true;}
void UnitSystem::update(Map&m,ResourceSystem&rs,Economy&e){update(m,rs,e,e);}
void UnitSystem::update(Map&m,ResourceSystem&rs,Economy&playerEconomy,Economy&enemyEconomy){
 // Combat orders persist: pursue the assigned enemy, reacquire a route as it moves,
 // and stop cleanly when the target dies or becomes unreachable.
 for(auto&u:units_)if(u.hp>0&&isCombatRole(u.role)){
  if(u.cooldown>0)--u.cooldown;
  Unit*target=nullptr;
  if(u.task==WorkerTask::Attack)for(auto&v:units_)if(v.id==u.attackTargetId&&v.hp>0&&v.team!=u.team){target=&v;break;}
  if(!target&&u.task==WorkerTask::Attack){u.task=WorkerTask::Idle;u.attackTargetId=-1;u.path.clear();u.moving=false;}
  if(target){
   int d=std::abs(u.x-target->x)+std::abs(u.y-target->y);
   if(d<=u.range&&hasLineOfSight(m,u.x,u.y,target->x,target->y)){u.path.clear();u.moving=false;if(!u.cooldown){projectiles_.push_back({float(u.x),float(u.y),float(target->x),float(target->y),u.role==UnitRole::Siege?0.22f:0.42f,u.id,target->id,u.attack,u.team,false,u.role==UnitRole::Siege?2.25f:0.0f,u.role==UnitRole::Siege});u.cooldown=u.role==UnitRole::Siege?24:12;}}
   else if(!hasLineOfSight(m,u.x,u.y,target->x,target->y)||!u.moving||u.path.empty()||std::abs(u.targetX-target->x)+std::abs(u.targetY-target->y)>u.range){
    int bx=-1,by=-1,best=std::numeric_limits<int>::max();std::vector<std::pair<int,int>>bp;
    for(int ax=target->x-u.range;ax<=target->x+u.range;++ax)for(int ay=target->y-u.range;ay<=target->y+u.range;++ay){
     if(std::abs(ax-target->x)+std::abs(ay-target->y)>u.range||!hasLineOfSight(m,ax,ay,target->x,target->y)||ax<0||ay<0||ax>=m.width()||ay>=m.height()||!m.isWalkable(ax,ay)||occupied(ax,ay,u.id))continue;
     std::vector<std::pair<int,int>>p;if(findPath(u,ax,ay,m,p)){int route=pathCost(u,ax,ay,m);if(route<best){best=route;bx=ax;by=ay;bp=std::move(p);}}
    }
    if(bx<0){u.moving=false;u.path.clear();}else{u.targetX=bx;u.targetY=by;u.path=std::move(bp);u.moving=!u.path.empty();}
   }
  }else if(u.task==WorkerTask::Idle&&!u.moving){
   // Acquire only targets that can actually be reached. Prefer enemy soldiers
   // over workers at equal distance so defenders react to immediate threats.
   Unit*near=nullptr;int bestScore=999,bestRoute=std::numeric_limits<int>::max();int bestX=-1,bestY=-1;
   std::vector<std::pair<int,int>>bestPath;
   for(auto&v:units_)if(v.hp>0&&v.team!=u.team){
    int distance=std::abs(u.x-v.x)+std::abs(u.y-v.y);
    if(distance>u.range+4)continue;
    int rolePenalty=v.role==UnitRole::Worker?3:0;
    int score=distance+rolePenalty;
    if(score>=bestScore)continue;
    for(int ax=v.x-u.range;ax<=v.x+u.range;++ax)for(int ay=v.y-u.range;ay<=v.y+u.range;++ay){
     if(std::abs(ax-v.x)+std::abs(ay-v.y)>u.range||ax<0||ay<0||ax>=m.width()||ay>=m.height()||!m.isWalkable(ax,ay)||occupied(ax,ay,u.id))continue;
     std::vector<std::pair<int,int>>candidate;
     if(findPath(u,ax,ay,m,candidate)){int route=pathCost(u,ax,ay,m);if(route<bestRoute){near=&v;bestScore=score;bestRoute=route;bestX=ax;bestY=ay;bestPath=std::move(candidate);}}
    }
   }
   if(near){u.task=WorkerTask::Attack;u.attackTargetId=near->id;u.targetX=bestX;u.targetY=bestY;u.path=std::move(bestPath);u.moving=!u.path.empty();}
  }
 }
 // Advance projectiles independently from firing units. Terrain can intercept a shot.
 for(std::size_t i=0;i<projectiles_.size();) {
  auto&p=projectiles_[i];float dx=p.targetX-p.x,dy=p.targetY-p.y;
  float distance=std::sqrt(dx*dx+dy*dy);float nx=p.x,ny=p.y;
  if(distance>0.0001f){float step=std::min(p.speed,distance);nx+=dx/distance*step;ny+=dy/distance*step;}
  const float oldX=p.x,oldY=p.y;
  if(!projectileSegmentClear(m,oldX,oldY,nx,ny)){projectiles_.erase(projectiles_.begin()+static_cast<std::ptrdiff_t>(i));continue;}
  // Swept collision: a unit crossing the shot lane is hit even if it was not
  // standing at the projectile's original destination when the shot was fired.
  const float sx=nx-oldX,sy=ny-oldY;
  const float lengthSq=sx*sx+sy*sy;
  Unit*impact=nullptr;float impactT=2.0f;
  for(auto&victim:units_)if(victim.hp>0&&victim.id!=p.sourceId){
   const float vx=float(victim.x)-oldX,vy=float(victim.y)-oldY;
   const float t=lengthSq>0.000001f?std::clamp((vx*sx+vy*sy)/lengthSq,0.0f,1.0f):0.0f;
   const float ex=oldX+t*sx-float(victim.x),ey=oldY+t*sy-float(victim.y);
   if(ex*ex+ey*ey<=0.30f*0.30f&&t<impactT){impact=&victim;impactT=t;}
  }
  if(impact){
   if(p.explosive){
    const float impactX=oldX+impactT*sx,impactY=oldY+impactT*sy;
    applyBlastTerrain(m,impactX,impactY,p.splashRadius);
    for(auto&v:units_)if(v.hp>0&&v.team!=p.team){
     const float rx=float(v.x)-impactX,ry=float(v.y)-impactY;
     const int splash=calculateSplashDamage(p.damage,rx*rx+ry*ry,p.splashRadius);
     if(splash>0)v.hp=std::max(0,v.hp-splash);
    }
   }else if(impact->team!=p.team)impact->hp=std::max(0,impact->hp-p.damage);
   projectiles_.erase(projectiles_.begin()+static_cast<std::ptrdiff_t>(i));continue;
  }
  p.x=nx;p.y=ny;
  if(distance<=p.speed+0.0001f){
   if(p.explosive){applyBlastTerrain(m,p.targetX,p.targetY,p.splashRadius);for(auto&v:units_)if(v.hp>0&&v.team!=p.team){float rx=float(v.x)-p.targetX,ry=float(v.y)-p.targetY;int splash=calculateSplashDamage(p.damage,rx*rx+ry*ry,p.splashRadius);if(splash>0)v.hp=std::max(0,v.hp-splash);}}
   projectiles_.erase(projectiles_.begin()+static_cast<std::ptrdiff_t>(i));continue;}
  ++i;
 }
 // Workers and other non-combat tasks retain their behavior.
 for(auto&u:units_)if(u.hp>0&&(u.task==WorkerTask::GatherWood||u.task==WorkerTask::GatherGold)&&!u.moving){
  if(u.resourceX<0||u.resourceY<0||u.resourceX>=m.width()||u.resourceY>=m.height()){u.task=WorkerTask::Idle;continue;}
  auto t=m.at(u.resourceX,u.resourceY).type;if((u.task==WorkerTask::GatherWood&&t!=TileType::Forest)||(u.task==WorkerTask::GatherGold&&t!=TileType::Gold)){u.task=WorkerTask::Idle;continue;}
  if(++u.gatherTimer>=45){Economy&teamEconomy=u.team==0?playerEconomy:enemyEconomy;bool ok=u.task==WorkerTask::GatherWood?rs.gatherWood(u.resourceX,u.resourceY,m,teamEconomy):rs.gatherGold(u.resourceX,u.resourceY,m,teamEconomy);u.gatherTimer=0;if(!ok)u.task=WorkerTask::Idle;}
 }
 // Move one tile per update and reroute around temporary blockers.
 for(auto&u:units_)if(u.hp>0&&u.moving&&!u.path.empty()){
  auto[nx,ny]=u.path.front();if(occupied(nx,ny,u.id)){std::vector<std::pair<int,int>>retry;if(findPath(u,u.targetX,u.targetY,m,retry)){u.path=std::move(retry);if(u.path.empty())u.moving=false;}else{u.moving=false;u.path.clear();if(u.task==WorkerTask::Move)u.task=WorkerTask::Idle;}continue;}
  if(!m.isWalkable(nx,ny)){u.moving=false;u.path.clear();if(u.task==WorkerTask::Move)u.task=WorkerTask::Idle;continue;}
  u.x=nx;u.y=ny;u.path.erase(u.path.begin());if(u.path.empty()){u.moving=false;if(u.task==WorkerTask::Move)u.task=WorkerTask::Idle;}
 }
}
}
