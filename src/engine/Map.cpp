#include "engine/Map.h"
#include <stdexcept>
namespace wc2 {
Map::Map(int w,int h):width_(w),height_(h),tiles_(static_cast<std::size_t>(w>0&&h>0?w*h:0)){
 if(w<=0||h<=0)throw std::invalid_argument("Map dimensions must be positive");
 // Deterministic terrain with small patches rather than a uniform checkerboard.
 for(int y=0;y<h;++y)for(int x=0;x<w;++x){
  const int v=(x*13+y*17+(x*y)%11)%29;
  tiles_[static_cast<std::size_t>(y*w+x)].type=v<3?TileType::Water:(v<7?TileType::Forest:(v<10?TileType::Dirt:(v==10?TileType::Rock:(v==11?TileType::Gold:TileType::Grass))));
 }
}
const Tile& Map::at(int x,int y)const{if(x<0||y<0||x>=width_||y>=height_)throw std::out_of_range("Tile coordinates");return tiles_[static_cast<std::size_t>(y*width_+x)];}
void Map::set(int x,int y,TileType t){if(x<0||y<0||x>=width_||y>=height_)throw std::out_of_range("Tile coordinates");tiles_[static_cast<std::size_t>(y*width_+x)].type=t;}
bool Map::isWalkable(int x,int y)const{return at(x,y).type!=TileType::Water&&at(x,y).type!=TileType::Rock;}
}