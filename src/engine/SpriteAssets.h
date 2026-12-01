#pragma once
#include <SDL3/SDL.h>
#include <cstddef>
#include <string>
#include <unordered_map>
#include <vector>
namespace wc2 {
class SpriteAssets {
public:
 bool load(SDL_Renderer* renderer,const std::string& root="warcraft2");
 void shutdown() noexcept;
 bool drawSprite(SDL_Renderer* renderer,const std::string& key,std::size_t frame,float centerX,float centerY,float pixelScale)const;
 bool drawTerrain(SDL_Renderer* renderer,const std::string& key,const SDL_FRect& destination)const;
 std::size_t spriteFrameCount(const std::string& key)const noexcept;
 std::size_t terrainCount()const noexcept{return terrain_.size();}
 std::size_t spriteCount()const noexcept{return sprites_.size();}
private:
 struct Frame {SDL_Texture*texture{};int width{},height{},canvasWidth{},canvasHeight{},xOffset{},yOffset{};};
 bool loadFrame(SDL_Renderer*renderer,const std::string&path,Frame&frame);
 std::unordered_map<std::string,std::vector<Frame>>sprites_;
 std::unordered_map<std::string,SDL_Texture*>terrain_;
};
}
