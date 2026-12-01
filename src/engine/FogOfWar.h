#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <stdexcept>
#include <vector>
#include "engine/Map.h"
namespace wc2 {
enum class Visibility : std::uint8_t { Hidden=0, Explored=1, Visible=2 };
class FogOfWar {
public:
 FogOfWar(int w,int h):w_(w),h_(h),cells_(static_cast<std::size_t>(w*h),Visibility::Hidden){if(w<=0||h<=0)throw std::invalid_argument("Fog dimensions must be positive");}
 void update(const Map& map,const std::vector<int>&sources,const std::vector<int>&radii){
  if(map.width()!=w_||map.height()!=h_)return;
  for(auto&c:cells_)if(c==Visibility::Visible)c=Visibility::Explored;
  for(std::size_t i=0;i<sources.size()&&i<radii.size();++i){int idx=sources[i];if(idx<0||idx>=w_*h_)continue;int sx=idx%w_,sy=idx/w_,r=std::max(0,radii[i]);
   for(int y=std::max(0,sy-r);y<=std::min(h_-1,sy+r);++y)for(int x=std::max(0,sx-r);x<=std::min(w_-1,sx+r);++x){if((x-sx)*(x-sx)+(y-sy)*(y-sy)>r*r)continue;if(!clearRay(map,sx,sy,x,y))continue;cells_[static_cast<std::size_t>(y*w_+x)]=Visibility::Visible;}
  }
 }
 Visibility at(int x,int y)const{if(x<0||y<0||x>=w_||y>=h_)return Visibility::Hidden;return cells_[static_cast<std::size_t>(y*w_+x)];}
 bool visible(int x,int y)const{return at(x,y)==Visibility::Visible;}
 bool explored(int x,int y)const{return at(x,y)!=Visibility::Hidden;}
 void revealAll(){std::fill(cells_.begin(),cells_.end(),Visibility::Visible);}
 void reset(){std::fill(cells_.begin(),cells_.end(),Visibility::Hidden);}
private:
 bool clearRay(const Map&map,int x0,int y0,int x1,int y1)const{
  int dx=std::abs(x1-x0),dy=std::abs(y1-y0),sx=x0<x1?1:-1,sy=y0<y1?1:-1,err=dx-dy,x=x0,y=y0;
  while(x!=x1||y!=y1){int e2=2*err;if(e2>-dy){err-=dy;x+=sx;}if(e2<dx){err+=dx;y+=sy;}if(x==x1&&y==y1)break;if(map.at(x,y).type==TileType::Rock)return false;}return true;
 }
 int w_,h_;std::vector<Visibility>cells_;
};
}
