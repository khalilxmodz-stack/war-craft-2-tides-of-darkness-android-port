#pragma once
#include <cstdint>
#include <vector>
namespace wc2 {
enum class TileType : std::uint8_t { Grass=0, Water=1, Forest=2, Dirt=3, Rock=4, Gold=5 };
struct Tile { TileType type{TileType::Grass}; };
class Map {
public:
 Map(int,int);
 int width() const noexcept{return width_;} int height() const noexcept{return height_;}
 const Tile& at(int,int) const; void set(int,int,TileType);
 bool isWalkable(int,int) const;
private: int width_,height_; std::vector<Tile> tiles_;
};
}