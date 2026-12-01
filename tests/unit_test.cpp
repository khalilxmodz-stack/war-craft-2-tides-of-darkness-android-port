#include "engine/Map.h"
#include "engine/UnitSystem.h"
#include <cassert>
int main(){wc2::Map m(20,20);wc2::UnitSystem u;assert(u.units().size()==3);assert(u.selectAt(5,5));assert(u.selected());assert(u.orderMove(10,5,m));for(int i=0;i<8;i++)u.update(m);assert(u.at(10,5));assert(!u.at(5,5));assert(!u.orderMove(1,1,m));}