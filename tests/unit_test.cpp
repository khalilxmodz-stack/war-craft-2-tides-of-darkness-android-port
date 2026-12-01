#include "engine/Map.h"
#include "engine/UnitSystem.h"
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
 // Worker gathering test.
 assert(u.selectAt(12,5));m.set(13,5,wc2::TileType::Forest);assert(u.orderGather(13,5,m,rs,economy));for(int i=0;i<60;i++)u.update(m,rs,economy);assert(economy.stock().wood>=325);
}