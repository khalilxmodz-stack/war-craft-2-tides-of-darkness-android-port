#include "engine/StrategicAI.h"
#include <algorithm>
#include <cstdlib>
#include <cmath>
#include <limits>
namespace wc2 {
namespace {
Unit* byId(UnitSystem&s,int id){for(auto&u:s.mutableUnits())if(u.id==id&&u.hp>0)return &u;return nullptr;}
int roleCount(const UnitSystem&s,int team,UnitRole role){return int(std::count_if(s.units().begin(),s.units().end(),[&](const Unit&u){return u.hp>0&&u.team==team&&u.role==role;}));}
int buildingCount(const BuildingSystem&s,int team,BuildingType type){return int(std::count_if(s.buildings().begin(),s.buildings().end(),[&](const Building&b){return b.hp>0&&b.team==team&&b.type==type;}));}
int power(const UnitSystem&u,const BuildingSystem&b,int team){int p=0;for(const auto&v:u.units())if(v.hp>0&&v.team==team)p+=v.role==UnitRole::Soldier?4:1;for(const auto&v:b.buildings())if(v.hp>0&&v.team==team)p+=v.type==BuildingType::TownHall?12:v.type==BuildingType::Barracks?7:v.type==BuildingType::GuardTower?6:3;return p;}
}
int StrategicAI::exploredTiles()const noexcept{return int(std::count(explored_.begin(),explored_.end(),static_cast<unsigned char>(1)));}
int StrategicAI::knownEnemyContacts()const noexcept{return int(contacts_.size());}
void StrategicAI::update(Map&m,UnitSystem&u,ResourceSystem&r,Economy&e,BuildingSystem&b){
 ++tick_;if(!initialized_)bootstrap(m,u,e,b);updateIntel(m,u,b);adaptStrategy(u,b,e);
 if(tick_%10==0)manageEconomy(m,u,r,e);
 if(tick_%24==0)manageBase(m,u,e,b);
 if(tick_%8==0)manageArmy(m,u,b);
 if(tick_%360==0&&tick_>lastResearchTick_){if(b.researchUpgrade(1,u.mutableUnits(),e))lastResearchTick_=tick_;}
}
void StrategicAI::bootstrap(Map&m,UnitSystem&u,Economy&e,BuildingSystem&b){
 Unit*anchor=nullptr;for(auto&v:u.mutableUnits())if(v.hp>0&&v.team==1){anchor=&v;break;}if(!anchor)return;
 baseX_=std::clamp(anchor->x+3,1,m.width()-2);baseY_=std::clamp(anchor->y,1,m.height()-2);
 if(roleCount(u,1,UnitRole::Worker)==0){Unit w{};w.id=1;for(const auto&v:u.units())w.id=std::max(w.id,v.id+1);w.team=1;w.role=UnitRole::Worker;w.hp=w.maxHp=60;w.attack=4;w.x=w.targetX=anchor->x;w.y=w.targetY=std::min(m.height()-1,anchor->y+1);if(m.isWalkable(w.x,w.y))u.mutableUnits().push_back(w);}
 if(!buildingCount(b,1,BuildingType::TownHall))for(int radius=0;radius<6;++radius){bool done=false;for(int dx=-radius;dx<=radius&&!done;++dx)for(int dy=-radius;dy<=radius&&!done;++dy){int x=baseX_+dx,y=baseY_+dy;if(x<0||y<0||x>=m.width()||y>=m.height()||!m.isWalkable(x,y)||b.occupied(x,y))continue;if(b.place(x,y,BuildingType::TownHall,m,e)){auto&hall=b.mutableBuildings().back();hall.team=1;baseX_=x;baseY_=y;b.assignBuilder(hall.id,u.mutableUnits(),m);done=true;}}if(done)break;}
 initialized_=true;
}
void StrategicAI::updateIntel(const Map&m,const UnitSystem&u,const BuildingSystem&b){
 const int w=m.width(),h=m.height();if(int(explored_.size())!=w*h){explored_.assign(w*h,0);visible_.assign(w*h,0);}
 std::fill(visible_.begin(),visible_.end(),0);
 for(const auto&v:u.units())if(v.hp>0&&v.team==1){int radius=v.role==UnitRole::Worker?4:6;for(int y=std::max(0,v.y-radius);y<=std::min(h-1,v.y+radius);++y)for(int x=std::max(0,v.x-radius);x<=std::min(w-1,v.x+radius);++x)if(std::abs(x-v.x)+std::abs(y-v.y)<=radius){int i=y*w+x;visible_[i]=1;explored_[i]=1;}}
 auto remember=[&](int id,int x,int y,bool building){int i=y*w+x;if(i<0||i>=int(visible_.size())||!visible_[i])return;auto it=std::find_if(contacts_.begin(),contacts_.end(),[&](const Contact&c){return c.id==id&&c.building==building;});if(it==contacts_.end())contacts_.push_back({id,x,y,int(tick_),building});else{it->x=x;it->y=y;it->lastSeen=int(tick_);}};
 for(const auto&v:u.units())if(v.hp>0&&v.team==0)remember(v.id,v.x,v.y,false);
 for(const auto&v:b.buildings())if(v.hp>0&&v.team==0)remember(v.id,v.x,v.y,true);
 contacts_.erase(std::remove_if(contacts_.begin(),contacts_.end(),[&](const Contact&c){return int(tick_)-c.lastSeen>360;}),contacts_.end());
}
void StrategicAI::adaptStrategy(const UnitSystem&u,const BuildingSystem&b,const Economy&e){
 playerPower_=power(u,b,0);aiPower_=power(u,b,1);
 int soldiers=roleCount(u,1,UnitRole::Soldier);bool threatened=false;
 for(const auto&v:u.units())if(v.hp>0&&v.team==0&&std::abs(v.x-baseX_)+std::abs(v.y-baseY_)<9)threatened=true;
 if(threatened)strategy_=AIStrategy::Defend;
 else if(aiPower_<playerPower_/2&&e.stock().gold<220)strategy_=AIStrategy::Recover;
 else if(playerPower_>aiPower_+12)strategy_=AIStrategy::Fortify;
 else if(soldiers>=std::max(4,2+playerPower_/8)&&tick_-lastWaveTick_>240)strategy_=AIStrategy::Assault;
 else if(soldiers>=3)strategy_=AIStrategy::PrepareAttack;
 else strategy_=AIStrategy::Economy;
}
bool StrategicAI::issueGather(UnitSystem&u,int id,int x,int y,Map&m,ResourceSystem&r,Economy&e){
 auto&all=u.mutableUnits();std::vector<bool>old;for(auto&v:all){old.push_back(v.selected);v.selected=false;}Unit*w=byId(u,id);if(!w||w->role!=UnitRole::Worker){for(std::size_t i=0;i<all.size();++i)all[i].selected=old[i];return false;}w->selected=true;bool ok=u.orderGather(x,y,m,r,e);for(std::size_t i=0;i<all.size();++i)all[i].selected=old[i];return ok;
}
bool StrategicAI::issueMove(UnitSystem&u,int id,int x,int y,const Map&m){
 auto&all=u.mutableUnits();std::vector<bool>old;for(auto&v:all){old.push_back(v.selected);v.selected=false;}Unit*s=byId(u,id);if(!s){for(std::size_t i=0;i<all.size();++i)all[i].selected=old[i];return false;}s->selected=true;bool ok=u.orderMove(x,y,m);for(std::size_t i=0;i<all.size();++i)all[i].selected=old[i];return ok;
}
bool StrategicAI::issueAttack(UnitSystem&u,int id,int target,Map&m){
 auto&all=u.mutableUnits();std::vector<bool>old;for(auto&v:all){old.push_back(v.selected);v.selected=false;}Unit*s=byId(u,id);if(!s){for(std::size_t i=0;i<all.size();++i)all[i].selected=old[i];return false;}s->selected=true;bool ok=u.orderAttack(target,m);for(std::size_t i=0;i<all.size();++i)all[i].selected=old[i];return ok;
}
bool StrategicAI::issueBuildingAttack(UnitSystem&u,int id,int buildingId,int x,int y,const Map&m,BuildingSystem&b){
 Unit*s=byId(u,id);if(!s)return false;int bx=-1,by=-1,best=999;for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy){if(std::abs(dx)+std::abs(dy)!=1)continue;int tx=x+dx,ty=y+dy;if(tx<0||ty<0||tx>=m.width()||ty>=m.height()||!m.isWalkable(tx,ty))continue;int d=std::abs(s->x-tx)+std::abs(s->y-ty);if(d<best){best=d;bx=tx;by=ty;}}
 if(bx<0)return false;if(s->x!=bx||s->y!=by){if(!issueMove(u,id,bx,by,m))return false;}s=byId(u,id);s->task=WorkerTask::AttackBuilding;s->attackTargetId=buildingId;s->targetX=bx;s->targetY=by;return true;
}
void StrategicAI::manageEconomy(Map&m,UnitSystem&u,ResourceSystem&r,Economy&e){
 int goldWorkers=0,woodWorkers=0;
 for(const auto&v:u.units())if(v.hp>0&&v.team==1){if(v.task==WorkerTask::GatherGold)++goldWorkers;if(v.task==WorkerTask::GatherWood)++woodWorkers;}
 int desiredGold=e.stock().gold<350?3:2,desiredWood=e.stock().wood<240?3:2;
 for(auto&w:u.mutableUnits())if(w.hp>0&&w.team==1&&w.role==UnitRole::Worker&&!w.moving){
  if(w.task==WorkerTask::GatherGold||w.task==WorkerTask::GatherWood){
   bool valid=w.resourceX>=0&&w.resourceY>=0&&w.resourceX<m.width()&&w.resourceY<m.height();
   if(valid){auto tile=m.at(w.resourceX,w.resourceY).type;valid=(w.task==WorkerTask::GatherGold&&tile==TileType::Gold)||(w.task==WorkerTask::GatherWood&&tile==TileType::Forest);}
   if(valid)continue;
   if(w.task==WorkerTask::GatherGold)--goldWorkers;else --woodWorkers;
   w.task=WorkerTask::Idle;w.resourceX=w.resourceY=-1;w.gatherTimer=0;
  }
  if(w.task!=WorkerTask::Idle)continue;
  bool wantGold=goldWorkers<desiredGold&&(woodWorkers>=desiredWood||e.stock().gold<e.stock().wood);
  int best=std::numeric_limits<int>::max(),bx=-1,by=-1;
  for(int y=0;y<m.height();++y)for(int x=0;x<m.width();++x){auto t=m.at(x,y).type;if((wantGold&&t!=TileType::Gold)||(!wantGold&&t!=TileType::Forest))continue;int d=std::abs(w.x-x)+std::abs(w.y-y);if(d<best){best=d;bx=x;by=y;}}
  if(bx>=0&&issueGather(u,w.id,bx,by,m,r,e)){if(wantGold)++goldWorkers;else ++woodWorkers;}
 }
}
void StrategicAI::manageBase(Map&m,UnitSystem&u,Economy&e,BuildingSystem&b){
 int workers=roleCount(u,1,UnitRole::Worker),soldiers=roleCount(u,1,UnitRole::Soldier);
 auto place=[&](BuildingType type,int x,int y){if(!m.isWalkable(x,y)||b.occupied(x,y))return false;bool builder=false;for(const auto&worker:u.units())if(worker.hp>0&&worker.team==1&&worker.role==UnitRole::Worker&&(worker.task==WorkerTask::Idle||worker.task==WorkerTask::Move)){builder=true;break;}if(!builder)return false;if(!b.place(x,y,type,m,e))return false;auto&v=b.mutableBuildings().back();v.team=1;b.assignBuilder(v.id,u.mutableUnits(),m);return true;};
 bool hallReady=false;for(const auto&v:b.buildings())if(v.hp>0&&v.team==1&&v.type==BuildingType::TownHall&&v.constructionProgress>=100)hallReady=true;if(!hallReady)return;
 int queuedW=0,queuedS=0;for(const auto&v:b.buildings())if(v.team==1){if(v.type==BuildingType::TownHall)queuedW+=v.queueCount;if(v.type==BuildingType::Barracks)queuedS+=v.queueCount;}
 int desiredWorkers=std::clamp(4+playerPower_/12,4,8);if(strategy_==AIStrategy::Recover)desiredWorkers=6;
 if(workers+queuedW<desiredWorkers)for(const auto&v:b.buildings())if(v.hp>0&&v.team==1&&v.type==BuildingType::TownHall&&v.constructionProgress>=100){b.trainUnit(v.id,UnitRole::Worker,e);break;}
 auto placeNear=[&](BuildingType type,int radius){for(int r=1;r<=radius;++r)for(int dx=-r;dx<=r;++dx)for(int dy=-r;dy<=r;++dy)if(std::abs(dx)==r||std::abs(dy)==r){int x=baseX_+dx,y=baseY_+dy;if(x>=0&&y>=0&&x<m.width()&&y<m.height()&&place(type,x,y))return true;}return false;};
 if(workers>=2&&buildingCount(b,1,BuildingType::Farm)<2)placeNear(BuildingType::Farm,7);
 if(buildingCount(b,1,BuildingType::Barracks)==0&&workers>=2)placeNear(BuildingType::Barracks,7);
 int desiredTowers=strategy_==AIStrategy::Fortify||strategy_==AIStrategy::Defend?3:2;
 if(buildingCount(b,1,BuildingType::GuardTower)<desiredTowers&&workers>=3){int r=6+buildingCount(b,1,BuildingType::GuardTower)*2;placeNear(BuildingType::GuardTower,r);}
 if(buildingCount(b,1,BuildingType::TechCenter)==0&&workers>=4&&e.stock().gold>350&&e.stock().wood>250)placeNear(BuildingType::TechCenter,8);
 // Add a broken, non-sealed perimeter: gates remain open for friendly movement.
 int walls=buildingCount(b,1,BuildingType::Wall),wallLimit=strategy_==AIStrategy::Fortify||strategy_==AIStrategy::Defend?12:6;
 if(walls<wallLimit&&workers>=3){static const int ring[][2]={{-5,-5},{-3,-5},{-1,-5},{1,-5},{3,-5},{5,-5},{-5,5},{-3,5},{-1,5},{1,5},{3,5},{5,5},{-5,-3},{-5,-1},{-5,1},{-5,3},{5,-3},{5,-1},{5,1},{5,3}};int index=(walls*3)%20;for(int n=0;n<20&&walls<wallLimit;++n){int k=(index+n)%20;int x=baseX_+ring[k][0],y=baseY_+ring[k][1];if(x>=0&&y>=0&&x<m.width()&&y<m.height()&&place(BuildingType::Wall,x,y)){++walls;if(n>=2)break;}}}
 if(soldiers+queuedS<std::clamp(5+playerPower_/8,5,12))for(const auto&v:b.buildings())if(v.hp>0&&v.team==1&&v.type==BuildingType::Barracks&&v.constructionProgress>=100){b.trainUnit(v.id,UnitRole::Soldier,e);break;}
}
void StrategicAI::manageArmy(Map&m,UnitSystem&u,BuildingSystem&b){
 int bx=baseX_,by=baseY_;for(const auto&v:b.buildings())if(v.hp>0&&v.team==1&&v.type==BuildingType::TownHall){bx=v.x;by=v.y;break;}
 Unit*threat=nullptr;int nearest=999;for(auto&v:u.mutableUnits())if(v.hp>0&&v.team==0){int d=std::abs(v.x-bx)+std::abs(v.y-by);if(d<nearest){nearest=d;threat=&v;}}
 if(threat&&nearest<=10)strategy_=AIStrategy::Defend;
 // Send idle units to the nearest unexplored frontier to build a persistent intel map.
 if(tick_%36==0){for(auto&s:u.mutableUnits())if(s.hp>0&&s.team==1&&s.role==UnitRole::Soldier&&s.task==WorkerTask::Idle&&!s.moving){int best=999,tx=-1,ty=-1,w=m.width();for(int y=1;y<m.height()-1;y+=2)for(int x=1;x<m.width()-1;x+=2){int idx=y*w+x;if(explored_[idx]||!m.isWalkable(x,y))continue;int d=std::abs(s.x-x)+std::abs(s.y-y);if(d<best){best=d;tx=x;ty=y;}}if(tx>=0){issueMove(u,s.id,tx,ty,m);s.task=WorkerTask::Scout;}break;}}
 // Scout orders return to the idle pool after reaching their destination.
 for(auto&s:u.mutableUnits())if(s.hp>0&&s.team==1&&s.task==WorkerTask::Scout&&!s.moving)s.task=WorkerTask::Idle;
 int army=roleCount(u,1,UnitRole::Soldier);bool defend=threat&&nearest<=10;
 if(defend){for(auto&s:u.mutableUnits())if(s.hp>0&&s.team==1&&s.role==UnitRole::Soldier&&(s.task==WorkerTask::Idle||s.task==WorkerTask::Scout)&&!s.moving)issueAttack(u,s.id,threat->id,m);return;}
 if(strategy_!=AIStrategy::Assault||army<3)return;
 if(tick_-lastWaveTick_<240)return;
 ++waveNumber_;lastWaveTick_=tick_;int targetId=-1;Contact*target=nullptr;int best=-9999;
 for(auto&c:contacts_){int age=int(tick_)-c.lastSeen;int score=(c.building?100:40)-age/4;if(score>best){best=score;target=&c;}}
 if(target){if(target->building){for(const auto&v:b.buildings())if(v.id==target->id&&v.hp>0&&v.team==0){targetId=v.id;break;}}
  else if(byId(u,target->id))targetId=target->id;}
 int rallyX=std::clamp(bx+ (bx<m.width()/2?5:-5),1,m.width()-2),rallyY=std::clamp(by+ (by<m.height()/2?4:-4),1,m.height()-2);
 int slot=0;for(auto&s:u.mutableUnits())if(s.hp>0&&s.team==1&&s.role==UnitRole::Soldier&&(s.task==WorkerTask::Idle||s.task==WorkerTask::Scout)&&!s.moving){
  if(targetId>=0&&target&&!target->building)issueAttack(u,s.id,targetId,m);
  else if(targetId>=0&&target&&target->building)issueBuildingAttack(u,s.id,targetId,target->x,target->y,m,b);
  else {int fx=std::clamp(rallyX+(slot%3)-1,1,m.width()-2),fy=std::clamp(rallyY+(slot/3),1,m.height()-2);issueMove(u,s.id,fx,fy,m);}++slot;
 }
 if(slot>0)strategy_=AIStrategy::PrepareAttack;
}
}