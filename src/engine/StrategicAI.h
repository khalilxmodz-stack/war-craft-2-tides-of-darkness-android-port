#pragma once
#include "engine/BuildingSystem.h"
#include "engine/UnitSystem.h"
#include "engine/ResourceSystem.h"
#include <vector>
namespace wc2 {
enum class AIStrategy { Economy, Fortify, Defend, PrepareAttack, Assault, Recover };
class StrategicAI {
public:
 void update(Map&map,UnitSystem&units,ResourceSystem&resources,Economy&economy,BuildingSystem&buildings);
 int exploredTiles()const noexcept;
 int knownEnemyContacts()const noexcept;
 int retreatingWorkers()const noexcept{return retreatingWorkers_;}
 int retreatingSoldiers()const noexcept{return retreatingSoldiers_;}
 AIStrategy strategy()const noexcept{return strategy_;}
 int waveNumber()const noexcept{return waveNumber_;}
private:
 struct Contact{int id,x,y,lastSeen;bool building;BuildingType type;};
 unsigned tick_{};bool initialized_{};int baseX_{18},baseY_{10};int playerPower_{},aiPower_{};
 int waveNumber_{};int lastResearchTick_{};int lastWaveTick_{};int scoutCursor_{};int retreatingWorkers_{},retreatingSoldiers_{},lastTacticalHealTick_{};
 AIStrategy strategy_{AIStrategy::Economy};
 std::vector<unsigned char> explored_,visible_;std::vector<Contact> contacts_;
 void bootstrap(Map&,UnitSystem&,Economy&,BuildingSystem&);
 void updateIntel(const Map&,const UnitSystem&,const BuildingSystem&);
 void manageEconomy(Map&,UnitSystem&,ResourceSystem&,Economy&);
 void manageBase(Map&,UnitSystem&,Economy&,BuildingSystem&);
 void manageArmy(Map&,UnitSystem&,BuildingSystem&);
 void manageTactics(Map&,UnitSystem&,BuildingSystem&);
 void adaptStrategy(const UnitSystem&,const BuildingSystem&,const Economy&);
 bool issueGather(UnitSystem&,int,int,int,Map&,ResourceSystem&,Economy&);
 bool issueMove(UnitSystem&,int,int,int,const Map&);
 bool issueAttack(UnitSystem&,int,int,Map&);
 bool issueBuildingAttack(UnitSystem&,int,int,int,int,const Map&,BuildingSystem&);
};
}