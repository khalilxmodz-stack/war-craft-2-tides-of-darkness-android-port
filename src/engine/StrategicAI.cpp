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
int power(const UnitSystem&u,const BuildingSystem&b,int team){int p=0;for(const auto&v:u.units())if(v.hp>0&&v.team==team)p+=v.role==UnitRole::Siege?7:v.role==UnitRole::Soldier?4:v.role==UnitRole::Archer?3:v.role==UnitRole::Scout?2:1;for(const auto&v:b.buildings())if(v.hp>0&&v.team==team)p+=v.type==BuildingType::TownHall?12:v.type==BuildingType::Barracks?7:v.type==BuildingType::GuardTower?6:3;return p;}
}
int StrategicAI::exploredTiles()const noexcept{return int(std::count(explored_.begin(),explored_.end(),static_cast<unsigned char>(1)));}
int StrategicAI::knownEnemyContacts()const noexcept{return int(contacts_.size());}
void StrategicAI::update(Map&m,UnitSystem&u,ResourceSystem&r,Economy&e,BuildingSystem&b){
 ++tick_;if(!initialized_)bootstrap(m,u,e,b);updateIntel(m,u,b);adaptStrategy(u,b,e);
 if(tick_%10==0)manageEconomy(m,u,r,e);
 if(tick_%24==0)manageBase(m,u,e,b);
 if(tick_%8==0){manageTactics(m,u,b);manageArmy(m,u,b);}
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
 for(const auto&v:u.units())if(v.hp>0&&v.team==1){int radius=v.role==UnitRole::Worker?4:v.role==UnitRole::Scout?10:v.role==UnitRole::Siege?5:7;for(int y=std::max(0,v.y-radius);y<=std::min(h-1,v.y+radius);++y)for(int x=std::max(0,v.x-radius);x<=std::min(w-1,v.x+radius);++x)if(std::abs(x-v.x)+std::abs(y-v.y)<=radius){int i=y*w+x;visible_[i]=1;explored_[i]=1;}}
 auto remember=[&](int id,int x,int y,bool building,BuildingType type){int i=y*w+x;if(i<0||i>=int(visible_.size())||!visible_[i])return;auto it=std::find_if(contacts_.begin(),contacts_.end(),[&](const Contact&c){return c.id==id&&c.building==building;});if(it==contacts_.end())contacts_.push_back({id,x,y,int(tick_),building,type});else{it->x=x;it->y=y;it->lastSeen=int(tick_);it->type=type;}};
 for(const auto&v:u.units())if(v.hp>0&&v.team==0)remember(v.id,v.x,v.y,false,BuildingType::TownHall);
 for(const auto&v:b.buildings())if(v.hp>0&&v.team==0)remember(v.id,v.x,v.y,true,v.type);
 // Remember the opponent's behavior instead of reacting only to the current frame.
 bool raidingBase=false,suppressingSupply=false;
 for(const auto&enemy:u.units())if(enemy.hp>0&&enemy.team==0){
  if(isCombatRole(enemy.role)&&std::abs(enemy.x-baseX_)+std::abs(enemy.y-baseY_)<=12)raidingBase=true;
  if(enemy.role==UnitRole::Worker){for(int y=std::max(0,enemy.y-2);y<=std::min(h-1,enemy.y+2)&&!suppressingSupply;++y)for(int x=std::max(0,enemy.x-2);x<=std::min(w-1,enemy.x+2);++x){auto tile=m.at(x,y).type;if(tile==TileType::Gold||tile==TileType::Forest){suppressingSupply=true;break;}}}
 }
 playerAggressionMemory_=std::clamp(playerAggressionMemory_+(raidingBase?3:-1),0,100);
 playerSupplyPressureMemory_=std::clamp(playerSupplyPressureMemory_+(suppressingSupply?4:-1),0,100);
 contacts_.erase(std::remove_if(contacts_.begin(),contacts_.end(),[&](const Contact&c){return int(tick_)-c.lastSeen>360;}),contacts_.end());
}
void StrategicAI::adaptStrategy(const UnitSystem&u,const BuildingSystem&b,const Economy&e){
 playerPower_=power(u,b,0);aiPower_=power(u,b,1);
 int soldiers=roleCount(u,1,UnitRole::Soldier)+roleCount(u,1,UnitRole::Archer)+roleCount(u,1,UnitRole::Siege)+roleCount(u,1,UnitRole::Scout);int enemyArchers=roleCount(u,0,UnitRole::Archer),enemySiege=roleCount(u,0,UnitRole::Siege);bool threatened=false;
 for(const auto&v:u.units())if(v.hp>0&&v.team==0&&std::abs(v.x-baseX_)+std::abs(v.y-baseY_)<9)threatened=true;
 if(threatened||playerAggressionMemory_>=22)strategy_=AIStrategy::Defend;
 else if(aiPower_<playerPower_/2&&e.stock().gold<220)strategy_=AIStrategy::Recover;
 else if(playerPower_>aiPower_+12||playerAggressionMemory_>=18||playerSupplyPressureMemory_>=24||enemySiege>0)strategy_=AIStrategy::Fortify;
 else if(soldiers>=std::max(4,2+playerPower_/8)&&tick_-lastWaveTick_>240)strategy_=AIStrategy::Assault;
 else if(soldiers>=3)strategy_=AIStrategy::PrepareAttack;
 // Counter-composition memory nudges doctrine against ranged-heavy opponents.
 if(enemyArchers>=3&&strategy_!=AIStrategy::Defend&&strategy_!=AIStrategy::Recover)strategy_=AIStrategy::Fortify;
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
bool StrategicAI::issueBuildingAttack(UnitSystem&u,int id,int buildingId,int x,int y,const Map&m,BuildingSystem&b,int flank){
 Unit*s=byId(u,id);if(!s)return false;
 static constexpr int dirs[4][2]={{0,-1},{1,0},{0,1},{-1,0}};
 int bx=-1,by=-1,best=std::numeric_limits<int>::max();
 for(int distance=1;distance<=std::max(1,s->range);++distance)for(int offset=0;offset<4;++offset){
  int side=(offset+(flank%4))%4,tx=x+dirs[side][0]*distance,ty=y+dirs[side][1]*distance;
  if(tx<0||ty<0||tx>=m.width()||ty>=m.height()||!m.isWalkable(tx,ty)||b.occupied(tx,ty))continue;
  bool occupied=false;for(const auto&other:u.units())if(other.hp>0&&other.id!=id&&other.x==tx&&other.y==ty){occupied=true;break;}if(occupied)continue;
  int route=u.pathCost(*s,tx,ty,m);if(route>=std::numeric_limits<int>::max()/8)continue;
  int terrain=m.at(tx,ty).type==TileType::Forest?(s->range>1?5:-4):0;
  int score=route+terrain+offset*2+distance;
  if(score<best){best=score;bx=tx;by=ty;}
 }
 if(bx<0)return false;
 if(s->x!=bx||s->y!=by){if(!issueMove(u,id,bx,by,m))return false;}
 s=byId(u,id);if(!s)return false;s->task=WorkerTask::AttackBuilding;s->attackTargetId=buildingId;s->targetX=bx;s->targetY=by;return true;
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
 int workers=roleCount(u,1,UnitRole::Worker),melee=roleCount(u,1,UnitRole::Soldier);
 int enemyPressure=0;for(const auto&enemy:u.units())if(enemy.hp>0&&enemy.team==0&&isCombatRole(enemy.role)&&std::abs(enemy.x-baseX_)+std::abs(enemy.y-baseY_)<=13)++enemyPressure;
 auto place=[&](BuildingType type,int x,int y){if(!m.isWalkable(x,y)||b.occupied(x,y))return false;bool builder=false;for(const auto&worker:u.units())if(worker.hp>0&&worker.team==1&&worker.role==UnitRole::Worker&&(worker.task==WorkerTask::Idle||worker.task==WorkerTask::Move)){builder=true;break;}if(!builder)return false;if(!b.place(x,y,type,m,e))return false;auto&v=b.mutableBuildings().back();v.team=1;b.assignBuilder(v.id,u.mutableUnits(),m);return true;};
 bool hallReady=false;for(const auto&v:b.buildings())if(v.hp>0&&v.team==1&&v.type==BuildingType::TownHall&&v.constructionProgress>=100)hallReady=true;if(!hallReady)return;
 int queuedW=0,queuedS=0,queuedA=0,queuedSiege=0,queuedScout=0;for(const auto&v:b.buildings())if(v.team==1){if(v.type==BuildingType::TownHall)queuedW+=v.queueCount;if(v.type==BuildingType::Barracks)for(auto role:v.productionQueue){if(role==UnitRole::Soldier)++queuedS;else if(role==UnitRole::Archer)++queuedA;else if(role==UnitRole::Siege)++queuedSiege;else if(role==UnitRole::Scout)++queuedScout;}}
 int desiredWorkers=std::clamp(4+playerPower_/12,4,8);if(strategy_==AIStrategy::Recover)desiredWorkers=6;
 if(workers+queuedW<desiredWorkers)for(const auto&v:b.buildings())if(v.hp>0&&v.team==1&&v.type==BuildingType::TownHall&&v.constructionProgress>=100){b.trainUnit(v.id,UnitRole::Worker,e);break;}
 auto placeNear=[&](BuildingType type,int radius){for(int r=1;r<=radius;++r)for(int dx=-r;dx<=r;++dx)for(int dy=-r;dy<=r;++dy)if(std::abs(dx)==r||std::abs(dy)==r){int x=baseX_+dx,y=baseY_+dy;if(x>=0&&y>=0&&x<m.width()&&y<m.height()&&place(type,x,y))return true;}return false;};
 if(workers>=2&&buildingCount(b,1,BuildingType::Farm)<2)placeNear(BuildingType::Farm,7);
 if(buildingCount(b,1,BuildingType::Barracks)==0&&workers>=2)placeNear(BuildingType::Barracks,7);
 int desiredTowers=strategy_==AIStrategy::Fortify||strategy_==AIStrategy::Defend?3:2;if(enemyPressure>0)desiredTowers=std::min(5,desiredTowers+1+enemyPressure/3);
 if(buildingCount(b,1,BuildingType::GuardTower)<desiredTowers&&workers>=3){int r=6+buildingCount(b,1,BuildingType::GuardTower)*2;placeNear(BuildingType::GuardTower,r);}
 if(buildingCount(b,1,BuildingType::TechCenter)==0&&workers>=4&&e.stock().gold>350&&e.stock().wood>250)placeNear(BuildingType::TechCenter,8);
 // Add a broken, non-sealed perimeter: gates remain open for friendly movement.
 int walls=buildingCount(b,1,BuildingType::Wall),wallLimit=strategy_==AIStrategy::Fortify||strategy_==AIStrategy::Defend?12:6;
 if(walls<wallLimit&&workers>=3){static const int ring[][2]={{-5,-5},{-3,-5},{-1,-5},{1,-5},{3,-5},{5,-5},{-5,5},{-3,5},{-1,5},{1,5},{3,5},{5,5},{-5,-3},{-5,-1},{-5,1},{-5,3},{5,-3},{5,-1},{5,1},{5,3}};int index=(walls*3)%20;for(int n=0;n<20&&walls<wallLimit;++n){int k=(index+n)%20;int x=baseX_+ring[k][0],y=baseY_+ring[k][1];if(x>=0&&y>=0&&x<m.width()&&y<m.height()&&place(BuildingType::Wall,x,y)){++walls;if(n>=2)break;}}}
 int archers=roleCount(u,1,UnitRole::Archer),siege=roleCount(u,1,UnitRole::Siege),scouts=roleCount(u,1,UnitRole::Scout);
 for(const auto&v:b.buildings())if(v.hp>0&&v.team==1&&v.type==BuildingType::Barracks&&v.constructionProgress>=100){
  const int desiredMelee=std::clamp(5+playerPower_/8+std::min(3,enemyPressure),5,14);if(melee+queuedS<desiredMelee){b.trainUnit(v.id,UnitRole::Soldier,e);break;}
  if(archers+queuedA<3){b.trainUnit(v.id,UnitRole::Archer,e);break;}
  if(scouts+queuedScout<1){b.trainUnit(v.id,UnitRole::Scout,e);break;}
  if(buildingCount(b,1,BuildingType::TechCenter)>0&&siege+queuedSiege<2){b.trainUnit(v.id,UnitRole::Siege,e);break;}
 }
}

void StrategicAI::manageTactics(Map&m,UnitSystem&u,BuildingSystem&b){
 retreatingWorkers_=0;retreatingSoldiers_=0;
 int bx=baseX_,by=baseY_;
 for(const auto&v:b.buildings())if(v.hp>0&&v.team==1&&v.type==BuildingType::TownHall){bx=v.x;by=v.y;break;}
 auto nearestEnemy=[&](const Unit&unit,int radius)->Unit*{
  Unit*found=nullptr;int best=radius+1;
  for(auto&enemy:u.mutableUnits())if(enemy.hp>0&&enemy.team==0){
   int d=std::abs(enemy.x-unit.x)+std::abs(enemy.y-unit.y);
   if(d<best){best=d;found=&enemy;}
  }
  return found;
 };
 auto safeRetreat=[&](Unit&unit,int radius)->bool{
  int tx=-1,ty=-1,best=-99999;
  for(int y=std::max(1,by-radius);y<=std::min(m.height()-2,by+radius);++y)
   for(int x=std::max(1,bx-radius);x<=std::min(m.width()-2,bx+radius);++x){
    if(!m.isWalkable(x,y)||b.occupied(x,y))continue;
    bool occupied=false;for(const auto&other:u.units())if(other.hp>0&&other.id!=unit.id&&other.x==x&&other.y==y){occupied=true;break;}
    if(occupied)continue;
    int enemyDistance=99;for(const auto&enemy:u.units())if(enemy.hp>0&&enemy.team==0)enemyDistance=std::min(enemyDistance,std::abs(enemy.x-x)+std::abs(enemy.y-y));
    int baseDistance=std::abs(x-bx)+std::abs(y-by);
    int score=enemyDistance*5-baseDistance*2;
    if(score>best){best=score;tx=x;ty=y;}
   }
  if(tx<0)return false;
  if(unit.x==tx&&unit.y==ty){unit.moving=false;unit.path.clear();return true;}
  if(!issueMove(u,unit.id,tx,ty,m))return false;
  Unit*again=byId(u,unit.id);if(again){again->task=WorkerTask::Retreat;again->attackTargetId=-1;}
  return true;
 };
 // Workers abandon exposed orders instead of being sacrificed to a nearby raid.
 for(auto&worker:u.mutableUnits())if(worker.hp>0&&worker.team==1&&worker.role==UnitRole::Worker){
  Unit*threat=nearestEnemy(worker,5);
  if(threat&&worker.task!=WorkerTask::Retreat){
   worker.task=WorkerTask::Idle;worker.resourceX=worker.resourceY=-1;worker.gatherTimer=0;
   safeRetreat(worker,5);
  }
  if(worker.task==WorkerTask::Retreat){
   ++retreatingWorkers_;
   if(!worker.moving&&std::abs(worker.x-bx)+std::abs(worker.y-by)<=6){
    Unit*near=nearestEnemy(worker,6);
    if(!near){worker.task=WorkerTask::Idle;worker.resourceX=worker.resourceY=-1;}
   }
  }
 }
 // Low-health troops disengage, regroup at the base, and recover before rejoining.
 for(auto&soldier:u.mutableUnits())if(soldier.hp>0&&soldier.team==1&&isCombatRole(soldier.role)){
  Unit*threat=nearestEnemy(soldier,4);
  bool critical=soldier.hp*100<=soldier.maxHp*35;
  if((critical||soldier.task==WorkerTask::Retreat)&&soldier.task!=WorkerTask::Retreat){
   soldier.task=WorkerTask::Idle;soldier.attackTargetId=-1;soldier.path.clear();soldier.moving=false;
   safeRetreat(soldier,4);
  }
  if(soldier.task==WorkerTask::Retreat){
   ++retreatingSoldiers_;
   bool safe=!nearestEnemy(soldier,6);
   if(!soldier.moving&&safe){
    if(tick_!=unsigned(lastTacticalHealTick_)){soldier.hp=std::min(soldier.maxHp,soldier.hp+2);}
    if(soldier.hp*100>=soldier.maxHp*70){soldier.task=WorkerTask::Idle;soldier.attackTargetId=-1;}
   }
  }else if(threat&&soldier.task==WorkerTask::Idle){
   // The escort assignment below handles the first responders.
  }
 }
 lastTacticalHealTick_=int(tick_);
 // Escort the most exposed worker with a small response team; keep the rest defending the base.
 Unit*exposed=nullptr;Unit*raider=nullptr;int exposure=99;
 for(auto&worker:u.mutableUnits())if(worker.hp>0&&worker.team==1&&worker.role==UnitRole::Worker){
  Unit*enemy=nearestEnemy(worker,6);if(!enemy)continue;
  int d=std::abs(enemy->x-worker.x)+std::abs(enemy->y-worker.y);
  if(d<exposure){exposure=d;exposed=&worker;raider=enemy;}
 }
 if(exposed&&raider){
  int assigned=0;
  for(auto&soldier:u.mutableUnits())if(soldier.hp>0&&soldier.team==1&&isCombatRole(soldier.role)&&soldier.task!=WorkerTask::Retreat){
   if(soldier.task!=WorkerTask::Idle&&soldier.task!=WorkerTask::Scout)continue;
   if(issueAttack(u,soldier.id,raider->id,m)&&++assigned>=2)break;
  }
 }
}

void StrategicAI::manageArmy(Map&m,UnitSystem&u,BuildingSystem&b){
 int bx=baseX_,by=baseY_;
 for(const auto&v:b.buildings())if(v.hp>0&&v.team==1&&v.type==BuildingType::TownHall){bx=v.x;by=v.y;break;}
 Unit*threat=nullptr;int nearest=999;
 for(auto&v:u.mutableUnits())if(v.hp>0&&v.team==0){int d=std::abs(v.x-bx)+std::abs(v.y-by);if(d<nearest){nearest=d;threat=&v;}}
 int army=roleCount(u,1,UnitRole::Soldier)+roleCount(u,1,UnitRole::Archer)+roleCount(u,1,UnitRole::Siege)+roleCount(u,1,UnitRole::Scout);
 auto soldiers=[&]()->std::vector<Unit*>{std::vector<Unit*>out;for(auto&v:u.mutableUnits())if(v.hp>0&&v.team==1&&isCombatRole(v.role))out.push_back(&v);return out;};
 auto findTarget=[&](bool avoidCurrent)->Contact*{
  Contact*chosen=nullptr;int best=-100000;int local=0;
  for(const auto*s:soldiers())if(std::abs(s->x-bx)+std::abs(s->y-by)<18)++local;
  for(auto&contact:contacts_){
   int age=int(tick_)-contact.lastSeen;if(age>180)continue;
   if(avoidCurrent&&contact.id==planTargetId_&&contact.building==planTargetBuilding_)continue;
   int defenders=0;for(const auto&enemy:u.units())if(enemy.hp>0&&enemy.team==0&&isCombatRole(enemy.role)&&std::abs(enemy.x-contact.x)+std::abs(enemy.y-contact.y)<=6)++defenders;
   int score=contact.building?80:45;
   if(contact.building)switch(contact.type){
    case BuildingType::TownHall:score=155;break;
    case BuildingType::Barracks:score=138;break;
    case BuildingType::TechCenter:score=130;break;
    case BuildingType::Farm:score=112;break;
    case BuildingType::GuardTower:score=76;break;
    case BuildingType::Wall:score=8;break;
   }
   if(!contact.building){for(const auto&enemy:u.units())if(enemy.hp>0&&enemy.team==0&&enemy.id==contact.id&&enemy.role==UnitRole::Worker){score+=playerSupplyPressureMemory_>=8?105:55;break;}}
   int towers=0;for(const auto&enemyBuilding:b.buildings())if(enemyBuilding.hp>0&&enemyBuilding.team==0&&enemyBuilding.type==BuildingType::GuardTower&&std::abs(enemyBuilding.x-contact.x)+std::abs(enemyBuilding.y-contact.y)<=7)++towers;
   score-=defenders*22+towers*28+age/3;
   int distance=std::abs(contact.x-bx)+std::abs(contact.y-by);score-=distance/3;
   if(defenders>=std::max(1,local))score-=45;
   if(score>best){best=score;chosen=&contact;}
  }
  return best>0?chosen:nullptr;
 };
 auto targetAlive=[&]()->bool{
  if(planTargetId_<0)return false;
  if(planTargetBuilding_){for(const auto&v:b.buildings())if(v.id==planTargetId_&&v.hp>0&&v.team==0)return true;return false;}
  return byId(u,planTargetId_)!=nullptr;
 };
 auto targetHp=[&]()->int{
  if(planTargetBuilding_){for(const auto&v:b.buildings())if(v.id==planTargetId_&&v.hp>0)return v.hp;return 0;}
  Unit*t=byId(u,planTargetId_);return t?t->hp:0;
 };
 auto setStage=[&](AttackPlanStage stage){planStage_=stage;planStageTick_=tick_;planNoProgressTicks_=0;};
 auto selectObjective=[&](bool alternate)->bool{
  Contact*contact=findTarget(alternate);if(!contact)return false;
  planTargetId_=contact->id;planTargetBuilding_=contact->building;planTargetX_=contact->x;planTargetY_=contact->y;
  planStartTargetHp_=planLastTargetHp_=contact->building?0:100;
  if(contact->building){
   for(const auto&v:b.buildings())if(v.id==contact->id){planStartTargetHp_=planLastTargetHp_=v.hp;break;}
  }else if(Unit*t=byId(u,contact->id)){planStartTargetHp_=planLastTargetHp_=t->hp;}
  return true;
 };
 auto issueObjective=[&](Unit&unit,int squadSlot){
  if(planTargetId_<0)return false;
  if(planTargetBuilding_){
   if(unit.task==WorkerTask::AttackBuilding&&unit.attackTargetId==planTargetId_)return true;
   unit.task=WorkerTask::Idle;unit.attackTargetId=-1;unit.path.clear();unit.moving=false;
   return issueBuildingAttack(u,unit.id,planTargetId_,planTargetX_,planTargetY_,m,b,squadSlot);
  }
  if(unit.task==WorkerTask::Attack&&unit.attackTargetId==planTargetId_)return true;
  unit.task=WorkerTask::Idle;unit.attackTargetId=-1;unit.path.clear();unit.moving=false;
  return issueAttack(u,unit.id,planTargetId_,m);
 };
 auto rally=[&](Unit&unit,int slot,bool retreat){
  // A shallow two-line formation: melee units hold the forward rank while
  // longer-range units occupy the rear rank and keep a clear firing lane.
  const int column=(slot%4)-2;
  const int rank=slot/4;
  const int desiredX=std::clamp(bx+column*2,1,m.width()-2);
  const int desiredY=std::clamp(by+(retreat?2:(unit.range>1?7+rank*2:4+rank*2)),1,m.height()-2);
  int tx=-1,ty=-1,best=std::numeric_limits<int>::max();
  for(int radius=0;radius<=2;++radius){
   for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx){
    if(std::max(std::abs(dx),std::abs(dy))!=radius)continue;
    int x=desiredX+dx,y=desiredY+dy;
    if(x<1||y<1||x>=m.width()-1||y>=m.height()-1||!m.isWalkable(x,y)||b.occupied(x,y))continue;
    bool occupied=false;
    for(const auto&other:u.units())if(other.hp>0&&other.id!=unit.id&&other.x==x&&other.y==y){occupied=true;break;}
    if(occupied)continue;
    int score=(std::abs(x-desiredX)+std::abs(y-desiredY))*12;
    // Forest is useful cover for the front line; keep ranged support on open ground.
    if(m.at(x,y).type==TileType::Forest)score+=(unit.range>1?8:-3);
    if(m.at(x,y).type==TileType::Gold)score+=4;
    if(score<best){best=score;tx=x;ty=y;}
   }
   if(tx>=0)break;
  }
  if(tx<0)return;
  if(unit.moving&&unit.targetX==tx&&unit.targetY==ty)return;
  if(std::abs(unit.x-tx)+std::abs(unit.y-ty)<=1)return;
  unit.task=WorkerTask::Idle;unit.attackTargetId=-1;unit.path.clear();unit.moving=false;
  if(issueMove(u,unit.id,tx,ty,m)&&retreat){Unit*again=byId(u,unit.id);if(again)again->task=WorkerTask::Retreat;}
 };
 // Immediate defense interrupts any offensive plan. The army is recalled instead of
 // allowing a scripted assault to continue while the home base is under attack.
 if(threat&&nearest<=10){
  if(planStage_!=AttackPlanStage::Idle&&planStage_!=AttackPlanStage::Regroup){++planRevisions_;setStage(AttackPlanStage::Regroup);}
  for(auto&s:u.mutableUnits())if(s.hp>0&&s.team==1&&isCombatRole(s.role)&&s.task!=WorkerTask::Retreat)issueAttack(u,s.id,threat->id,m);
  return;
 }
 // Abort or revise a plan when the local force has been badly depleted or the
 // opponent's estimated strength has overtaken ours.
 if(planStage_!=AttackPlanStage::Idle){
  int currentArmy=roleCount(u,1,UnitRole::Soldier)+roleCount(u,1,UnitRole::Archer)+roleCount(u,1,UnitRole::Siege)+roleCount(u,1,UnitRole::Scout);
  if(planStage_!=AttackPlanStage::StrategicRetreat&&
     (currentArmy<std::max(2,planStartArmy_*55/100)||playerPower_>aiPower_+8)){
   ++planRevisions_;setStage(AttackPlanStage::StrategicRetreat);
  }
 }
 if(planStage_==AttackPlanStage::Idle){
  if(strategy_==AIStrategy::Assault&&army>=3&&tick_-lastWaveTick_>=200){
   ++waveNumber_;planStartArmy_=army;planPlanPower_=aiPower_;planTargetId_=-1;
   selectObjective(false);setStage(AttackPlanStage::Recon);
  }
  return;
 }
 if(planStage_==AttackPlanStage::StrategicRetreat){
  int slot=0,ready=0;
  for(auto*s:soldiers()){rally(*s,slot++,true);if(!s->moving&&std::abs(s->x-bx)+std::abs(s->y-by)<=5)++ready;}
  if(tick_-planStageTick_>=80||ready>=std::max(1,army*2/3)){
   setStage(AttackPlanStage::Regroup);
  }
  return;
 }
 if(planStage_==AttackPlanStage::Recon){
  if(!targetAlive()&&!selectObjective(false)){setStage(AttackPlanStage::Regroup);++planRevisions_;return;}
  if(tick_-planStageTick_>=24)setStage(AttackPlanStage::Muster);
  return;
 }
 if(planStage_==AttackPlanStage::Muster){
  int slot=0,ready=0;
  auto formation=soldiers();
  // Keep front-line units first; ranged units are assigned to the rear rank.
  std::stable_sort(formation.begin(),formation.end(),[](const Unit*a,const Unit*b){return a->range<b->range;});
  for(auto*s:formation){
   if(s->task==WorkerTask::Retreat)continue;
   rally(*s,slot,false);
   if(!s->moving&&std::abs(s->x-s->targetX)+std::abs(s->y-s->targetY)<=1)++ready;
   ++slot;
  }
  if(ready>=std::max(2,army*2/3)||tick_-planStageTick_>=72)setStage(AttackPlanStage::Probe);
  return;
 }
 if(planStage_==AttackPlanStage::Probe){
  if(!targetAlive()){setStage(AttackPlanStage::Exploit);++completedPlans_;return;}
  int slot=0;for(auto*s:soldiers()){
   if(s->task==WorkerTask::Retreat)continue;
   if(slot< std::max(1,planStartArmy_/3))issueObjective(*s,slot);
   ++slot;
  }
  int hp=targetHp();if(hp<planLastTargetHp_){planLastTargetHp_=hp;planNoProgressTicks_=0;}else ++planNoProgressTicks_;
  if(tick_-planStageTick_>=56){
   if(planNoProgressTicks_>=6){++planRevisions_;if(!selectObjective(true)){setStage(AttackPlanStage::Regroup);return;}}
   setStage(AttackPlanStage::Assault);
  }
  return;
 }
 if(planStage_==AttackPlanStage::Assault){
  if(!targetAlive()){setStage(AttackPlanStage::Exploit);++completedPlans_;return;}
  {int slot=0;for(auto*s:soldiers()){if(s->task!=WorkerTask::Retreat)issueObjective(*s,slot);++slot;}}
  int hp=targetHp();if(hp<planLastTargetHp_){planLastTargetHp_=hp;planNoProgressTicks_=0;}else ++planNoProgressTicks_;
  int currentArmy=roleCount(u,1,UnitRole::Soldier)+roleCount(u,1,UnitRole::Archer)+roleCount(u,1,UnitRole::Siege)+roleCount(u,1,UnitRole::Scout);
  if(planNoProgressTicks_>=14||tick_-planStageTick_>=160){
   ++planRevisions_;
   if(currentArmy>=std::max(2,planStartArmy_*65/100)&&selectObjective(true))setStage(AttackPlanStage::Probe);
   else setStage(AttackPlanStage::Regroup);
  }
  return;
 }
 if(planStage_==AttackPlanStage::Exploit){
  if(tick_-planStageTick_>=64||army<2){setStage(AttackPlanStage::Regroup);return;}
  if(!targetAlive())selectObjective(true);
  {int slot=0;for(auto*s:soldiers()){if(s->task!=WorkerTask::Retreat)issueObjective(*s,slot);++slot;}}
  return;
 }
 if(planStage_==AttackPlanStage::Regroup){
  int slot=0,ready=0;
  for(auto*s:soldiers()){
   if(s->task==WorkerTask::Retreat)s->task=WorkerTask::Idle;
   rally(*s,slot++,false);
   if(std::abs(s->x-bx)+std::abs(s->y-by)<=7&&!s->moving)++ready;
  }
  if(tick_-planStageTick_>=72||ready>=std::max(1,army*2/3)){
   lastWaveTick_=tick_;planTargetId_=-1;
   if(aiPower_<playerPower_)strategy_=AIStrategy::Recover;
   setStage(AttackPlanStage::Idle);
  }
 }
}
}