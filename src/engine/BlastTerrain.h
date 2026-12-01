#pragma once
#include "engine/Map.h"
#include <algorithm>
#include <cmath>
namespace wc2 {
inline void applyBlastTerrain(Map&map,float cx,float cy,float radius) {
 if(radius<=0.0f)return;
 const int minX=std::max(0,int(std::floor(cx-radius))),maxX=std::min(map.width()-1,int(std::ceil(cx+radius)));
 const int minY=std::max(0,int(std::floor(cy-radius))),maxY=std::min(map.height()-1,int(std::ceil(cy+radius)));
 for(int y=minY;y<=maxY;++y)for(int x=minX;x<=maxX;++x){
  const float dx=float(x)-cx,dy=float(y)-cy;if(dx*dx+dy*dy>radius*radius)continue;
  const auto type=map.at(x,y).type;if(type==TileType::Forest||type==TileType::Grass)map.set(x,y,TileType::Dirt);
 }
}
}
