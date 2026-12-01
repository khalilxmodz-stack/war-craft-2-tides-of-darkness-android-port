#include "engine/Economy.h"
namespace wc2 {
bool Economy::spend(int gold,int wood){if(gold<0||wood<0||stock_.gold<gold||stock_.wood<wood)return false;stock_.gold-=gold;stock_.wood-=wood;return true;}
void Economy::add(int gold,int wood){if(gold>0)stock_.gold+=gold;if(wood>0)stock_.wood+=wood;}
}