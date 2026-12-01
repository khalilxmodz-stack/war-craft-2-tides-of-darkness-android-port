#pragma once
#include "engine/Map.h"
#include "engine/Economy.h"
namespace wc2 {
class ResourceSystem {
public:
 bool gatherWood(int x,int y,Map& map,Economy& economy);
 bool gatherGold(int x,int y,Map& map,Economy& economy,int amount=25);
};
}