#pragma once
#include <vector>
#include <utility>
namespace wc2 {
enum class UnitRole { Worker, Soldier, Archer, Siege, Scout };
inline bool isCombatRole(UnitRole r) noexcept { return r==UnitRole::Soldier||r==UnitRole::Archer||r==UnitRole::Siege||r==UnitRole::Scout; }
enum class WorkerTask { Idle, Move, Attack, GatherWood, GatherGold, Build, AttackBuilding, Scout, Retreat };
struct Projectile { float x{}, y{}, targetX{}, targetY{}, speed{0.35f}; int sourceId{-1}, targetId{-1}, damage{}, team{}; bool targetsBuilding{}; float splashRadius{}; bool explosive{}; };
struct Unit {
 int id{}; int x{},y{}; int targetX{},targetY{}; bool selected{}; bool moving{};
 int hp{60},maxHp{60}; std::vector<std::pair<int,int>> path; int team{0};
 UnitRole role{UnitRole::Soldier}; int attack{8},range{1},cooldown{};
 WorkerTask task{WorkerTask::Idle}; int resourceX{-1},resourceY{-1},gatherTimer{};
 int attackTargetId{-1};
};
}