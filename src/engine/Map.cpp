#include "engine/Map.h"
#include <stdexcept>
namespace wc2 { Map::Map(int w,int h):width_(w),height_(h),tiles_(static_cast<std::size_t>(w*h)){if(w<=0||h<=0)throw std::invalid_argument("Map dimensions must be positive");for(int y=0;y<h;++y)for(int x=0;x<w;++x)tiles_[static_cast<std::size_t>(y*w+x)].type=static_cast<std::uint8_t>((x*7+y*3)%5);} const Tile& Map::at(int x,int y)const{if(x<0||y<0||x>=width_||y>=height_)throw std::out_of_range("Tile coordinates");return tiles_[static_cast<std::size_t>(y*width_+x)];} }
