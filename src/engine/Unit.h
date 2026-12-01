#pragma once
#include <vector>
#include <utility>
namespace wc2 {
enum class UnitRole { Worker, Soldier };
struct Unit { int id{}; int x{},y{}; int targetX{},targetY{}; bool selected{}; bool moving{}; int hp{60},maxHp{60}; std::vector<std::pair<int,int>> path; int team{0}; UnitRole role{UnitRole::Soldier}; int attack{8},range{1},cooldown{}; };
}