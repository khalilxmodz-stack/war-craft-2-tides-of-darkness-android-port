#include <algorithm>
#include "engine/Map.h"
#include "engine/FogOfWar.h"
#include "engine/UnitSystem.h"
#include "engine/ProjectileGeometry.h"
#include <cassert>
int main(){
 wc2::Map m(24,24);for(int y=0;y<24;++y)for(int x=0;x<24;++x)m.set(x,y,wc2::TileType::Grass);
 wc2::UnitSystem u;assert(u.units().size()==4);assert(u.selectAt(5,5));assert(u.selected());
 assert(u.orderMove(10,5,m));wc2::Economy economy;wc2::ResourceSystem rs;for(int i=0;i<10;i++)u.update(m,rs,economy);assert(u.at(10,5));assert(!u.at(5,5));
 assert(!u.orderMove(7,5,m));m.set(11,5,wc2::TileType::Water);assert(!u.orderMove(11,5,m));
 m.set(11,6,wc2::TileType::Rock);m.set(11,7,wc2::TileType::Rock);assert(u.orderMove(12,5,m));for(int i=0;i<30;i++)u.update(m,rs,economy);assert(u.at(12,5));
 assert(u.selectAt(7,5));auto*enemy=u.at(15,10);assert(enemy&&enemy->team==1);int hp=enemy->hp;
 assert(u.orderAttack(enemy->id,m));for(int i=0;i<120;i++)u.update(m,rs,economy);enemy=u.at(15,10);assert(!enemy||enemy->hp<hp);
 assert(!u.orderAttack(999,m));
 // Autonomous combat must work for both factions and never damage allies.
 wc2::Map arena(20,20);for(int y=0;y<20;++y)for(int x=0;x<20;++x)arena.set(x,y,wc2::TileType::Grass);
 wc2::UnitSystem ai;auto&actors=ai.mutableUnits();
 actors[0].x=5;actors[0].y=5;actors[0].hp=actors[0].maxHp=60;
 actors[1].x=7;actors[1].y=5;actors[1].hp=actors[1].maxHp=80;
 actors[2].x=6;actors[2].y=7;actors[2].hp=actors[2].maxHp=80;
 actors[3].x=8;actors[3].y=5;actors[3].hp=actors[3].maxHp=80;
 const int workerHp=actors[0].hp;
 for(int i=0;i<36;++i)ai.update(arena,rs,economy);
 assert(actors[1].hp<80); // Enemy AI retaliates against a nearby soldier.
 assert(actors[3].hp<80); // Player soldiers acquire and attack the enemy.
 assert(actors[0].hp==workerHp); // Soldiers do not hit friendly workers.
 // Dead targets are cleared and cannot keep an attack order alive.
 actors[3].hp=0;
 for(int i=0;i<3;++i)ai.update(arena,rs,economy);
 assert(actors[1].task==wc2::WorkerTask::Idle||actors[1].attackTargetId!=actors[3].id);
 // Weighted routing should prefer a slightly longer open corridor over costly forest.
 wc2::Map terrain(12,8);for(int y=0;y<8;++y)for(int x=0;x<12;++x)terrain.set(x,y,wc2::TileType::Grass);
 for(int x=4;x<=7;++x)terrain.set(x,3,wc2::TileType::Forest);
 wc2::UnitSystem pathUnits;auto&pathActors=pathUnits.mutableUnits();for(auto&v:pathActors)v.hp=0;
 pathActors[1].hp=pathActors[1].maxHp=80;pathActors[1].x=1;pathActors[1].y=3;pathActors[1].role=wc2::UnitRole::Soldier;
 assert(pathUnits.selectAt(1,3));assert(pathUnits.pathCost(pathActors[1],10,3,terrain)<=110);
 assert(pathUnits.orderMove(10,3,terrain));for(const auto&step:pathActors[1].path)assert(terrain.at(step.first,step.second).type!=wc2::TileType::Forest);
 // Archers keep their range while pursuing and attacking mobile targets.
 wc2::UnitSystem ranged;auto&rangedActors=ranged.mutableUnits();rangedActors[1].role=wc2::UnitRole::Archer;rangedActors[1].range=4;rangedActors[1].attack=20;
 assert(ranged.selectAt(rangedActors[1].x,rangedActors[1].y));int rangedTargetHp=rangedActors[3].hp;
 assert(ranged.orderAttack(rangedActors[3].id,m));for(int i=0;i<120;++i)ranged.update(m,rs,economy);
 assert(rangedActors[3].hp<rangedTargetHp);
 // Physical projectiles travel over multiple frames and terrain blocks line of fire.
 wc2::Map shotMap(16,12);for(int y=0;y<12;++y)for(int x=0;x<16;++x)shotMap.set(x,y,wc2::TileType::Grass);
 assert(wc2::hasProjectileLineOfSight(shotMap,2,4,8,4));
 shotMap.set(5,4,wc2::TileType::Forest);assert(!wc2::hasProjectileLineOfSight(shotMap,2,4,8,4));
 shotMap.set(5,4,wc2::TileType::Rock);assert(!wc2::hasProjectileLineOfSight(shotMap,2,4,8,4));
 shotMap.set(5,4,wc2::TileType::Grass);assert(wc2::hasProjectileLineOfSight(shotMap,2,4,8,4));
 wc2::UnitSystem projectileUnits;auto&shotActors=projectileUnits.mutableUnits();for(auto&v:shotActors)v.hp=0;
 auto&archer=shotActors[1];archer.hp=archer.maxHp=60;archer.x=2;archer.y=4;archer.role=wc2::UnitRole::Archer;archer.range=6;archer.attack=20;archer.task=wc2::WorkerTask::Attack;archer.attackTargetId=44;
 wc2::Unit victim{};victim.id=44;victim.team=1;victim.x=8;victim.y=4;victim.hp=victim.maxHp=100;shotActors.push_back(victim);
 int beforeShot=shotActors.back().hp;projectileUnits.update(shotMap,rs,economy);assert(!projectileUnits.projectiles().empty());assert(shotActors.back().hp==beforeShot);
 for(int i=0;i<20;++i)projectileUnits.update(shotMap,rs,economy);assert(shotActors.back().hp<beforeShot);
 // An impassable rock wall prevents both movement around and shots through the blocked lane.
 wc2::UnitSystem blockedShots;auto&blockedActors=blockedShots.mutableUnits();for(auto&v:blockedActors)v.hp=0;
 auto&blockedArcher=blockedActors[1];blockedArcher.hp=blockedArcher.maxHp=60;blockedArcher.x=2;blockedArcher.y=4;blockedArcher.role=wc2::UnitRole::Archer;blockedArcher.range=8;blockedArcher.attack=20;blockedArcher.task=wc2::WorkerTask::Attack;blockedArcher.attackTargetId=45;
 wc2::Unit blockedVictim{};blockedVictim.id=45;blockedVictim.team=1;blockedVictim.x=8;blockedVictim.y=4;blockedVictim.hp=blockedVictim.maxHp=100;blockedActors.push_back(blockedVictim);
 for(int y=0;y<shotMap.height();++y)shotMap.set(5,y,wc2::TileType::Rock);for(int i=0;i<12;++i)blockedShots.update(shotMap,rs,economy);assert(blockedActors.back().hp==100);
 // Swept projectile collision must hit a unit that steps into the lane after firing.
 wc2::Map crossingMap(16,12);for(int y=0;y<crossingMap.height();++y)for(int x=0;x<crossingMap.width();++x)crossingMap.set(x,y,wc2::TileType::Grass);
 wc2::UnitSystem crossingShot;auto&crossingActors=crossingShot.mutableUnits();for(auto&v:crossingActors)v.hp=0;
 auto&crossingArcher=crossingActors[1];crossingArcher.hp=crossingArcher.maxHp=60;crossingArcher.x=2;crossingArcher.y=4;crossingArcher.role=wc2::UnitRole::Archer;crossingArcher.range=7;crossingArcher.attack=17;
 wc2::Unit crossingVictim{};crossingVictim.id=46;crossingVictim.team=1;crossingVictim.role=wc2::UnitRole::Worker;crossingVictim.x=8;crossingVictim.y=4;crossingVictim.hp=crossingVictim.maxHp=100;crossingActors.push_back(crossingVictim);
 assert(wc2::hasProjectileLineOfSight(crossingMap,2,4,8,4));
 assert(crossingShot.selectAt(2,4));assert(crossingShot.orderAttack(46,crossingMap));
 crossingShot.update(crossingMap,rs,economy);assert(!crossingShot.projectiles().empty());crossingActors.back().x=5;crossingActors.back().y=4;
 for(int i=0;i<8;++i)crossingShot.update(crossingMap,rs,economy);
 assert(crossingActors.back().hp==83); // Impact is resolved on the swept segment, not the stale aim point.
 assert(wc2::calculateSplashDamage(100,0.0f,2.25f)==100);
 assert(wc2::calculateSplashDamage(100,2.25f*2.25f,2.25f)==45);
 assert(wc2::calculateSplashDamage(100,2.26f*2.26f,2.25f)==0);
 // Siege shells apply distance-falloff splash damage to multiple enemy units, never allies.
 wc2::Map splashMap(20,12);for(int y=0;y<12;++y)for(int x=0;x<20;++x)splashMap.set(x,y,wc2::TileType::Grass);
 wc2::UnitSystem splashSim;auto&splashUnits=splashSim.mutableUnits();for(auto&v:splashUnits)v.hp=0;
 auto&splashSiege=splashUnits[1];splashSiege.hp=splashSiege.maxHp=125;splashSiege.x=2;splashSiege.y=5;splashSiege.team=0;splashSiege.role=wc2::UnitRole::Siege;splashSiege.attack=30;splashSiege.range=6;
 wc2::Unit splashTarget{};splashTarget.id=60;splashTarget.team=1;splashTarget.role=wc2::UnitRole::Worker;splashTarget.x=8;splashTarget.y=5;splashTarget.hp=splashTarget.maxHp=100;splashUnits.push_back(splashTarget);
 wc2::Unit nearbyEnemy{};nearbyEnemy.id=61;nearbyEnemy.team=1;nearbyEnemy.role=wc2::UnitRole::Worker;nearbyEnemy.x=8;nearbyEnemy.y=6;nearbyEnemy.hp=nearbyEnemy.maxHp=100;splashUnits.push_back(nearbyEnemy);
 wc2::Unit friendly{};friendly.id=62;friendly.team=0;friendly.role=wc2::UnitRole::Worker;friendly.x=8;friendly.y=4;friendly.hp=friendly.maxHp=100;splashUnits.push_back(friendly);
 assert(splashSim.selectAt(2,5));assert(splashSim.orderAttack(60,splashMap));int nearbyBefore=splashUnits[5].hp;int friendlyBefore=splashUnits[6].hp;
 for(int i=0;i<40;++i)splashSim.update(splashMap,rs,economy);
 assert(splashUnits[4].hp<100);assert(splashUnits[5].hp<nearbyBefore);assert(splashUnits[6].hp==friendlyBefore);
 // Worker gathering test.
 assert(u.selectAt(12,5));m.set(13,5,wc2::TileType::Forest);assert(u.orderGather(13,5,m,rs,economy));for(int i=0;i<60;i++)u.update(m,rs,economy);assert(economy.stock().wood>=325);

 // Formations assign distinct destinations to selected combat units.
 wc2::UnitSystem formation;assert(formation.selectInRect(4,4,8,8)==3);assert(formation.orderFormationSelected(14,14,2,m));std::vector<std::pair<int,int>>slots;for(const auto&v:formation.units())if(v.hp>0&&v.team==0&&v.selected&&wc2::isCombatRole(v.role)){auto slot=std::pair<int,int>{v.targetX,v.targetY};assert(std::find(slots.begin(),slots.end(),slot)==slots.end());slots.push_back(slot);}assert(slots.size()==2);
 // Fog of War retains explored tiles, limits current visibility and blocks rays behind rock.
 wc2::Map fogMap(12,12);for(int y=0;y<12;++y)for(int x=0;x<12;++x)fogMap.set(x,y,wc2::TileType::Grass);
 wc2::FogOfWar fog(12,12);fog.update(fogMap,{5+5*12},{3});assert(fog.visible(5,5));assert(fog.visible(7,5));assert(!fog.visible(10,5));assert(fog.at(10,5)==wc2::Visibility::Hidden);
 fog.update(fogMap,{},{});assert(fog.at(5,5)==wc2::Visibility::Explored);assert(!fog.visible(5,5));
 fogMap.set(6,5,wc2::TileType::Rock);fog.reset();fog.update(fogMap,{5+5*12},{4});assert(!fog.visible(8,5));assert(fog.visible(5,5));

}
