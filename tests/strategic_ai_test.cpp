#include "engine/StrategicAI.h"
#include <cassert>
#include <algorithm>
int main(){
 wc2::Map map(40,30);for(int y=0;y<map.height();++y)for(int x=0;x<map.width();++x)map.set(x,y,wc2::TileType::Grass);
 map.set(25,15,wc2::TileType::Gold);map.set(24,15,wc2::TileType::Forest);
 wc2::UnitSystem units;wc2::ResourceSystem resources;wc2::Economy playerEconomy,aiEconomy;wc2::BuildingSystem buildings;wc2::StrategicAI ai;
 ai.update(map,units,resources,aiEconomy,buildings);bool hasWorker=false,hasTownHall=false;
 for(const auto&u:units.units())if(u.team==1&&u.role==wc2::UnitRole::Worker)hasWorker=true;
 for(const auto&b:buildings.buildings())if(b.team==1&&b.type==wc2::BuildingType::TownHall)hasTownHall=true;
 assert(hasWorker&&hasTownHall);assert(ai.exploredTiles()>0);
 units.mutableUnits()[1].x=17;units.mutableUnits()[1].y=10;ai.update(map,units,resources,aiEconomy,buildings);assert(ai.knownEnemyContacts()>0);
 for(int i=0;i<220;++i){ai.update(map,units,resources,aiEconomy,buildings);units.update(map,resources,playerEconomy,aiEconomy);buildings.updateConstruction(units.mutableUnits(),map);buildings.updateProduction(units.mutableUnits(),map);buildings.updateCombat(units.mutableUnits(),map);}
 int enemySoldiers=0,enemyWorkers=0;for(const auto&u:units.units())if(u.team==1){if(u.role==wc2::UnitRole::Soldier)++enemySoldiers;else ++enemyWorkers;}
 assert(enemyWorkers>=1&&enemySoldiers>=1);assert(buildings.buildings().size()>=1);assert(playerEconomy.stock().gold==500&&playerEconomy.stock().wood==300);
 wc2::Map arena(20,20);for(int y=0;y<20;++y)for(int x=0;x<20;++x)arena.set(x,y,wc2::TileType::Grass);
 wc2::Economy defenseEconomy;wc2::BuildingSystem defense;wc2::UnitSystem actors;
 assert(defense.place(10,10,wc2::BuildingType::GuardTower,arena,defenseEconomy));defense.mutableBuildings().back().team=0;defense.mutableBuildings().back().constructionProgress=100;
 actors.mutableUnits()[3].x=13;actors.mutableUnits()[3].y=10;int before=actors.mutableUnits()[3].hp;
 for(int i=0;i<20;++i)defense.updateCombat(actors.mutableUnits(),arena);assert(actors.mutableUnits()[3].hp<before);
 wc2::Economy techEconomy;wc2::BuildingSystem tech;wc2::Map techMap(20,20);for(int y=0;y<20;++y)for(int x=0;x<20;++x)techMap.set(x,y,wc2::TileType::Grass);
 assert(tech.place(8,8,wc2::BuildingType::TechCenter,techMap,techEconomy));tech.mutableBuildings().back().team=0;tech.mutableBuildings().back().constructionProgress=100;
 techEconomy.add(0,200);int oldAttack=actors.mutableUnits()[1].attack;assert(tech.researchUpgrade(0,actors.mutableUnits(),techEconomy));assert(tech.techLevel(0)==2);assert(actors.mutableUnits()[1].attack==oldAttack+2);
 wc2::Economy targetEconomy;wc2::BuildingSystem targets;wc2::Map targetMap(20,20);for(int y=0;y<20;++y)for(int x=0;x<20;++x)targetMap.set(x,y,wc2::TileType::Grass);
 assert(targets.place(10,10,wc2::BuildingType::Barracks,targetMap,targetEconomy));auto&enemyBase=targets.mutableBuildings().back();enemyBase.team=1;enemyBase.constructionProgress=100;
 auto&attacker=actors.mutableUnits()[1];attacker.x=9;attacker.y=10;attacker.team=0;attacker.task=wc2::WorkerTask::AttackBuilding;attacker.attackTargetId=enemyBase.id;attacker.cooldown=0;int baseHp=enemyBase.hp;
 for(int i=0;i<4;++i){attacker.cooldown=0;targets.updateCombat(actors.mutableUnits(),targetMap);}assert(enemyBase.hp<baseHp);

 // Tactical doctrine: protect exposed workers and withdraw critically wounded troops.
 wc2::Map tacticalMap(40,30);for(int y=0;y<tacticalMap.height();++y)for(int x=0;x<tacticalMap.width();++x)tacticalMap.set(x,y,wc2::TileType::Grass);
 wc2::UnitSystem tacticalUnits;wc2::ResourceSystem tacticalResources;wc2::Economy tacticalPlayer,tacticalEnemy;wc2::BuildingSystem tacticalBuildings;wc2::StrategicAI tacticalAI;
 tacticalAI.update(tacticalMap,tacticalUnits,tacticalResources,tacticalEnemy,tacticalBuildings);
 auto workerIt=std::find_if(tacticalUnits.mutableUnits().begin(),tacticalUnits.mutableUnits().end(),[](const wc2::Unit&v){return v.team==1&&v.role==wc2::UnitRole::Worker;});
 assert(workerIt!=tacticalUnits.mutableUnits().end());
 auto enemyIt=std::find_if(tacticalUnits.mutableUnits().begin(),tacticalUnits.mutableUnits().end(),[](const wc2::Unit&v){return v.team==0&&v.role==wc2::UnitRole::Soldier;});
 assert(enemyIt!=tacticalUnits.mutableUnits().end());enemyIt->x=workerIt->x+1;enemyIt->y=workerIt->y;
 for(int i=0;i<8;++i)tacticalAI.update(tacticalMap,tacticalUnits,tacticalResources,tacticalEnemy,tacticalBuildings);
 assert(tacticalAI.retreatingWorkers()>=1);
 auto wounded=std::find_if(tacticalUnits.mutableUnits().begin(),tacticalUnits.mutableUnits().end(),[](const wc2::Unit&v){return v.team==1&&v.role==wc2::UnitRole::Soldier;});
 assert(wounded!=tacticalUnits.mutableUnits().end());wounded->hp=20;wounded->task=wc2::WorkerTask::Idle;
 for(int i=0;i<8;++i)tacticalAI.update(tacticalMap,tacticalUnits,tacticalResources,tacticalEnemy,tacticalBuildings);
 assert(wounded->task==wc2::WorkerTask::Retreat||wounded->moving);


 // Multi-phase command plan: recon -> muster -> probe -> assault/exploit -> regroup.
 wc2::Map commandMap(48,36);for(int y=0;y<commandMap.height();++y)for(int x=0;x<commandMap.width();++x)commandMap.set(x,y,wc2::TileType::Grass);
 wc2::UnitSystem commandUnits;wc2::ResourceSystem commandResources;wc2::Economy commandEconomy;wc2::BuildingSystem commandBuildings;wc2::StrategicAI commander;
 for(int i=0;i<5;++i){wc2::Unit extra{};extra.id=20+i;extra.team=1;extra.role=wc2::UnitRole::Soldier;extra.hp=extra.maxHp=80;extra.attack=12;extra.range=(i==4?4:1);extra.x=8+i%2;extra.y=9+i/2;commandUnits.mutableUnits().push_back(extra);}
 auto&farEnemy=commandUnits.mutableUnits()[3];farEnemy.x=43;farEnemy.y=32;
 commander.update(commandMap,commandUnits,commandResources,commandEconomy,commandBuildings);
 for(int i=0;i<400;++i){
  commander.update(commandMap,commandUnits,commandResources,commandEconomy,commandBuildings);
  commandUnits.update(commandMap,commandResources,commandEconomy,commandEconomy);
  commandBuildings.updateConstruction(commandUnits.mutableUnits(),commandMap);
  commandBuildings.updateProduction(commandUnits.mutableUnits(),commandMap);
  commandBuildings.updateCombat(commandUnits.mutableUnits(),commandMap);
 }
 assert(commander.waveNumber()>0);
 assert(commander.planStage()!=wc2::AttackPlanStage::Idle||commander.completedPlans()>0||commander.planRevisions()>0);

 // Tactical memory learns repeated raids and enemy pressure around resource tiles.
 wc2::Map memoryMap(32,24);for(int y=0;y<memoryMap.height();++y)for(int x=0;x<memoryMap.width();++x)memoryMap.set(x,y,wc2::TileType::Grass);
 memoryMap.set(6,6,wc2::TileType::Gold);memoryMap.set(7,6,wc2::TileType::Forest);
 wc2::UnitSystem memoryUnits;wc2::ResourceSystem memoryResources;wc2::Economy memoryEconomy;wc2::BuildingSystem memoryBuildings;wc2::StrategicAI memoryAI;
 memoryAI.update(memoryMap,memoryUnits,memoryResources,memoryEconomy,memoryBuildings);
 auto enemyWorker=std::find_if(memoryUnits.mutableUnits().begin(),memoryUnits.mutableUnits().end(),[](const wc2::Unit&v){return v.team==0&&v.role==wc2::UnitRole::Worker;});
 auto enemySoldier=std::find_if(memoryUnits.mutableUnits().begin(),memoryUnits.mutableUnits().end(),[](const wc2::Unit&v){return v.team==0&&v.role==wc2::UnitRole::Soldier;});
 assert(enemyWorker!=memoryUnits.mutableUnits().end()&&enemySoldier!=memoryUnits.mutableUnits().end());enemyWorker->x=6;enemyWorker->y=6;enemySoldier->x=memoryUnits.mutableUnits()[1].x;enemySoldier->y=memoryUnits.mutableUnits()[1].y;
 for(int i=0;i<12;++i)memoryAI.update(memoryMap,memoryUnits,memoryResources,memoryEconomy,memoryBuildings);
 assert(memoryAI.playerSupplyPressureMemory()>0);assert(memoryAI.playerAggressionMemory()>0);

}
