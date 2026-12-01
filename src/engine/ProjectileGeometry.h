#pragma once
#include "engine/Map.h"
#include <algorithm>
#include <cmath>
namespace wc2 {
inline bool projectileBlocked(const Map& map,int x,int y) {
 if(x<0||y<0||x>=map.width()||y>=map.height()) return true;
 const auto t=map.at(x,y).type;
 return t==TileType::Forest||t==TileType::Rock||t==TileType::Water;
}
inline int calculateSplashDamage(int baseDamage,float distanceSquared,float radius,float edgeRetention=0.45f) noexcept {
 if(baseDamage<=0||radius<=0.0f||distanceSquared<0.0f||distanceSquared>radius*radius)return 0;
 edgeRetention=std::clamp(edgeRetention,0.0f,1.0f);
 const float distance=std::sqrt(distanceSquared);
 const float scale=1.0f-(1.0f-edgeRetention)*(distance/radius);
 return std::max(1,int(float(baseDamage)*scale));
}
inline bool hasProjectileLineOfSight(const Map& map,int x0,int y0,int x1,int y1) {
 const int dx=std::abs(x1-x0),sx=x0<x1?1:-1;
 const int dy=-std::abs(y1-y0),sy=y0<y1?1:-1;
 int err=dx+dy;bool first=true;
 for(;;) {
  if(!first&&!(x0==x1&&y0==y1)&&projectileBlocked(map,x0,y0)) return false;
  if(x0==x1&&y0==y1) return true;
  first=false;
  const int e2=2*err;
  if(e2>=dy){err+=dy;x0+=sx;}
  if(e2<=dx){err+=dx;y0+=sy;}
 }
}
inline bool projectileSegmentClear(const Map& map,float x0,float y0,float x1,float y1) {
 const float distance=std::max(std::abs(x1-x0),std::abs(y1-y0));
 const int steps=std::max(1,int(std::ceil(distance*8.0f)));
 for(int i=1;i<=steps;++i) {
  const float t=float(i)/steps;
  const int x=int(std::floor(x0+(x1-x0)*t+0.5f));
  const int y=int(std::floor(y0+(y1-y0)*t+0.5f));
  if((x!=int(std::floor(x0+0.5f))||y!=int(std::floor(y0+0.5f)))&&(x!=int(std::floor(x1+0.5f))||y!=int(std::floor(y1+0.5f)))&&projectileBlocked(map,x,y)) return false;
 }
 return true;
}
}
