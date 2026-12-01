#include "engine/Map.h"
#include <cassert>
#include <stdexcept>
int main(){wc2::Map m(4,3);assert(m.width()==4&&m.height()==3);(void)m.at(0,0);(void)m.at(3,2);bool threw=false;try{(void)m.at(4,0);}catch(const std::out_of_range&){threw=true;}assert(threw);}
