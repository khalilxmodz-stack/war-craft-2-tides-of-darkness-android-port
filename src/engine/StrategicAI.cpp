#include "engine/StrategicAI.h"
#include <algorithm>
#include <cstdlib>
namespace wc2 {
namespace {
Unit* byId(UnitSystem& s,int id){for(auto&u:s.mutableUnits())if(u.id==id&&u.hp>0)return &u;return nullptr;}
int roleCount(const UnitSystem&s,int team,UnitRole role){return int(std::count_if(s.units().begin(),s.units().end(),[&](const Unit&u){return u.hp>0&&u.team==team&&u.role==role;}));}
int buildingCount(const BuildingSystem&s,int team,BuildingType type){return int(std::count_if(s.buildings().begin(),s.buildings().end(),[&](const Building&b){return b.team==team&&b.type==type;}));}
}
void StrategicAI::update(Map&m,UnitSystem&u,ResourceSystem&r,Economy&e,BuildingSystem&b){
 ++tick_; if(!initialized_)bootstrap(m,u,e,b);
 if(tick_%12==0)manageEconomy(m,u,r,e);
 if(tick_%30==0)manageBase(m,u,e,b);
 if(tick_%8==0)manageArmy(m,u,b);
}
void StrategicAI::bootstrap(Map&m,UnitSystem&u,Economy&e,BuildingSystem&b){
 Unit* anchor=nullptr;for(auto&v:u.mutableUnits())if(v.hp>0&&v.team==1){anchor=&v;break;}if(!anchor)return;
 baseX_=std::clamp(anchor->x+3,1,m.width()-2);baseY_=std::clamp(anchor->y,1,m.height()-2);
 if(roleCount(u,1,UnitRole::Worker)==0){Unit w{};w.id=1;for(const auto&v:u.units())w.id=std::max(w.id,v.id+1);w.team=1;w.role=UnitRole::Worker;w.hp=w.maxHp=60;w.attack=4;w.x=w.targetX=anchor->x;w.y=w.targetY=anchor->y+1;if(m.isWalkable(w.x,w.y))u.mutableUnits().push_back(w);}
 if(buildingCount(b,1,BuildingType::TownHall)==0){
  for(int radius=0;radius<6;++radius){bool done=false;for(int dx=-radius;dx<=radius&&!done;++dx)for(int dy=-radius;dy<=radius&&!done;++dy){int x=baseX_+dx,y=baseY_+dy;if(x<0||y<0||x>=m.width()||y>=m.height()||!m.isWalkable(x,y)||b.occupied(x,y))continue;if(b.place(x,y,BuildingType::TownHall,m,e)){b.mutableBuildings().back().team=1;baseX_=x;baseY_=y;b.assignBuilder(b.buildings().back().id,u.mutableUnits(),m);done=true;}}if(done)break;}
 }
 initialized_=true;
}
bool StrategicAI::issueGather(UnitSystem&u,int id,int x,int y,Map&m,ResourceSystem&r,Economy&e){
 auto& all=u.mutableUnits();std::vector<bool> previous;previous.reserve(all.size());for(auto&v:all){previous.push_back(v.selected);v.selected=false;}Unit*w=byId(u,id);if(!w||w->role!=UnitRole::Worker){for(std::size_t i=0;i<all.size();++i)all[i].selected=previous[i];return false;}w->selected=true;bool ok=u.orderGather(x,y,m,r,e);for(std::size_t i=0;i<all.size();++i)all[i].selected=previous[i];return ok;
}
bool StrategicAI::issueAttack(UnitSystem&u,int id,int target,Map&m){
 auto& all=u.mutableUnits();std::vector<bool> previous;previous.reserve(all.size());for(auto&v:all){previous.push_back(v.selected);v.selected=false;}Unit*s=byId(u,id);if(!s||s->role!=UnitRole::Soldier){for(std::size_t i=0;i<all.size();++i)all[i].selected=previous[i];return false;}s->selected=true;bool ok=u.orderAttack(target,m);for(std::size_t i=0;i<all.size();++i)all[i].selected=previous[i];return ok;
}
void StrategicAI::manageEconomy(Map&m,UnitSystem&u,ResourceSystem&r,Economy&e){
 for(auto&w:u.mutableUnits())if(w.hp>0&&w.team==1&&w.role==UnitRole::Worker&&w.task==WorkerTask::Idle&&!w.moving){
  int best=100000,bx=-1,by=-1;for(int y=0;y<m.height();++y)for(int x=0;x<m.width();++x){auto t=m.at(x,y).type;if(t!=TileType::Gold&&t!=TileType::Forest)continue;int score=std::abs(w.x-x)+std::abs(w.y-y)+(t==TileType::Gold?0:2);if(score<best){best=score;bx=x;by=y;}}
  if(bx>=0)issueGather(u,w.id,bx,by,m,r,e);break;
 }
}
void StrategicAI::manageBase(Map&m,UnitSystem&u,Economy&e,BuildingSystem&b){
 int workers=roleCount(u,1,UnitRole::Worker),soldiers=roleCount(u,1,UnitRole::Soldier);
 auto place=[&](BuildingType type,int gc,int wc){if(e.stock().gold<gc||e.stock().wood<wc)return;bool builderAvailable=false;for(const auto&worker:u.units())if(worker.hp>0&&worker.team==1&&worker.role==UnitRole::Worker&&(worker.task==WorkerTask::Idle||worker.task==WorkerTask::Move)){builderAvailable=true;break;}if(!builderAvailable)return;for(int radius=1;radius<7;++radius)for(int dx=-radius;dx<=radius;++dx)for(int dy=-radius;dy<=radius;++dy){if(std::abs(dx)!=radius&&std::abs(dy)!=radius)continue;int x=baseX_+dx,y=baseY_+dy;if(x<0||y<0||x>=m.width()||y>=m.height()||!m.isWalkable(x,y)||b.occupied(x,y))continue;if(b.place(x,y,type,m,e)){int id=b.buildings().back().id;b.mutableBuildings().back().team=1;b.assignBuilder(id,u.mutableUnits(),m);return;}}};
 bool hallReady=false;for(const auto&v:b.buildings())if(v.team==1&&v.type==BuildingType::TownHall&&v.constructionProgress>=100)hallReady=true;
 if(!hallReady)return;
 int queuedWorkers=0,queuedSoldiers=0;
 for(const auto&v:b.buildings())if(v.team==1){if(v.type==BuildingType::TownHall)queuedWorkers+=v.queueCount;if(v.type==BuildingType::Barracks)queuedSoldiers+=v.queueCount;}
 if(workers+queuedWorkers<4)for(const auto&v:b.buildings())if(v.team==1&&v.type==BuildingType::TownHall&&v.constructionProgress>=100){b.trainUnit(v.id,UnitRole::Worker,e);break;}
 if(workers>=2&&buildingCount(b,1,BuildingType::Farm)==0)place(BuildingType::Farm,80,60);
 if(buildingCount(b,1,BuildingType::Barracks)==0&&workers>=2)place(BuildingType::Barracks,150,120);
 if(soldiers+queuedSoldiers<6)for(const auto&v:b.buildings())if(v.team==1&&v.type==BuildingType::Barracks&&v.constructionProgress>=100){b.trainUnit(v.id,UnitRole::Soldier,e);break;}
}
void StrategicAI::manageArmy(Map&m,UnitSystem&u,BuildingSystem&b){
 int bx=baseX_,by=baseY_;for(const auto&v:b.buildings())if(v.team==1&&v.type==BuildingType::TownHall){bx=v.x;by=v.y;break;}
 Unit*threat=nullptr;int nearest=999;for(auto&v:u.mutableUnits())if(v.hp>0&&v.team==0){int d=std::abs(v.x-bx)+std::abs(v.y-by);if(d<nearest){nearest=d;threat=&v;}}
 bool defend=threat&&nearest<=8;int army=roleCount(u,1,UnitRole::Soldier);
 for(auto&s:u.mutableUnits())if(s.hp>0&&s.team==1&&s.role==UnitRole::Soldier&&s.task==WorkerTask::Idle&&!s.moving){
  if(defend&&threat)issueAttack(u,s.id,threat->id,m);
  else if(army>=3){Unit*target=nullptr;int best=999;for(auto&v:u.mutableUnits())if(v.hp>0&&v.team==0){int d=std::abs(s.x-v.x)+std::abs(s.y-v.y);if(d<best){best=d;target=&v;}}if(target)issueAttack(u,s.id,target->id,m);}
 }
}
}