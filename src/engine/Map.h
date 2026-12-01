#pragma once
#include <cstdint>
#include <vector>
namespace wc2 { struct Tile { std::uint8_t type{}; }; class Map { public: Map(int,int); int width() const noexcept{return width_;} int height() const noexcept{return height_;} const Tile& at(int,int) const; private: int width_,height_; std::vector<Tile> tiles_; }; }
