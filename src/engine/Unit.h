#pragma once
#include <vector>
#include <utility>
namespace wc2 {
struct Unit { int id{}; int x{},y{}; int targetX{},targetY{}; bool selected{}; bool moving{}; int hp{60},maxHp{60}; std::vector<std::pair<int,int>> path; };
}