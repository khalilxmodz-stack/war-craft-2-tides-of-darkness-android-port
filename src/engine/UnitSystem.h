#pragma once
#include "engine/Map.h"
#include "engine/Unit.h"
#include "engine/ResourceSystem.h"
#include <vector>
namespace wc2 {
class UnitSystem {
public:
 UnitSystem(); const std::vector<Unit>& units()const noexcept{return units_;} std::vector<Unit>& mutableUnits()noexcept{return units_;}
 const std::vector<Projectile>& projectiles()const noexcept{return projectiles_;} Unit* at(int x,int y);Unit* selected();bool selectAt(int x,int y,bool additive=false);int selectInRect(int x0,int y0,int x1,int y1,bool additive=false);void clearSelection()noexcept;int selectedCount()const noexcept;bool orderFormationSelected(int x,int y,int formation,const Map&map);bool orderMove(int x,int y,const Map&map);bool orderMoveSelected(int x,int y,const Map&map);bool orderAttack(int enemyId,const Map&map);bool orderAttackSelected(int enemyId,const Map&map);bool orderGather(int x,int y,Map&map,ResourceSystem&resources,Economy&economy);bool orderGatherSelected(int x,int y,Map&map,ResourceSystem&resources,Economy&economy);int pathCost(const Unit&unit,int x,int y,const Map&map)const; void update(Map&map,ResourceSystem&resources,Economy&economy); void update(Map&map,ResourceSystem&resources,Economy&playerEconomy,Economy&enemyEconomy);
private:bool hasLineOfSight(const Map&map,int x0,int y0,int x1,int y1)const;bool occupied(int x,int y,int ignoreId=-1)const;bool findPath(const Unit&u,int tx,int ty,const Map&m,std::vector<std::pair<int,int>>&path)const;std::vector<Unit>units_;std::vector<Projectile>projectiles_;
};
}