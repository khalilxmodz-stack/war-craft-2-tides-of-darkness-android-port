#include "engine/SpriteAssets.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <string>
#include <utility>
namespace wc2 {
namespace {
constexpr std::size_t HeaderSize=16;
constexpr std::size_t MaxImageBytes=16U*1024U*1024U;
std::uint16_t readU16(const std::uint8_t*p){return static_cast<std::uint16_t>(p[0])|static_cast<std::uint16_t>(static_cast<std::uint16_t>(p[1])<<8U);}
std::int16_t readS16(const std::uint8_t*p){return static_cast<std::int16_t>(readU16(p));}
}
bool SpriteAssets::loadFrame(SDL_Renderer*renderer,const std::string&path,Frame&frame){
 if(!renderer)return false;std::size_t size=0;void*raw=SDL_LoadFile(path.c_str(),&size);if(!raw)return false;
 const auto*bytes=static_cast<const std::uint8_t*>(raw);
 if(size<HeaderSize||bytes[0]!='W'||bytes[1]!='2'||bytes[2]!='S'||bytes[3]!='P'){SDL_free(raw);return false;}
 const int width=readU16(bytes+4),height=readU16(bytes+6),canvasWidth=readU16(bytes+8),canvasHeight=readU16(bytes+10),xOffset=readS16(bytes+12),yOffset=readS16(bytes+14);
 if(width<=0||height<=0||canvasWidth<=0||canvasHeight<=0||width>1024||height>1024||canvasWidth>1024||canvasHeight>1024||width>canvasWidth||height>canvasHeight){SDL_free(raw);return false;}
 const std::size_t pixelBytes=static_cast<std::size_t>(width)*static_cast<std::size_t>(height)*4U;
 if(pixelBytes>MaxImageBytes||size!=HeaderSize+pixelBytes){SDL_free(raw);return false;}
 SDL_Texture*texture=SDL_CreateTexture(renderer,SDL_PIXELFORMAT_RGBA32,SDL_TEXTUREACCESS_STATIC,width,height);
 if(!texture){SDL_free(raw);return false;}
 const bool uploaded=SDL_UpdateTexture(texture,nullptr,bytes+HeaderSize,width*4);SDL_free(raw);
 if(!uploaded){SDL_DestroyTexture(texture);return false;}
 SDL_SetTextureBlendMode(texture,SDL_BLENDMODE_BLEND);SDL_SetTextureScaleMode(texture,SDL_SCALEMODE_NEAREST);
 frame={texture,width,height,canvasWidth,canvasHeight,xOffset,yOffset};return true;
}
bool SpriteAssets::load(SDL_Renderer*renderer,const std::string&root){
 shutdown();if(!renderer)return false;
 static constexpr std::array<const char*,10>unitKeys{{"worker_human","worker_orc","soldier_human","soldier_orc","archer_human","archer_orc","siege_human","siege_orc","scout_human","scout_orc"}};
 static constexpr std::array<const char*,11>buildingKeys{{"farm_human","farm_orc","barracks_human","barracks_orc","guardtower_human","guardtower_orc","townhall_human","townhall_orc","techcenter_human","techcenter_orc","wall"}};
 static constexpr std::array<const char*,6>terrainKeys{{"grass","water","forest","dirt","rock","gold"}};
 auto loadSet=[&](const char*key){std::vector<Frame>frames;for(int i=0;i<512;++i){char suffix[16]{};std::snprintf(suffix,sizeof(suffix),"_%02d.w2sp",i);Frame f{};if(!loadFrame(renderer,root+"/sprites/"+key+suffix,f))break;frames.push_back(f);}if(!frames.empty())sprites_.emplace(key,std::move(frames));};
 for(const char*key:unitKeys)loadSet(key);for(const char*key:buildingKeys)loadSet(key);
 for(const char*key:terrainKeys){Frame f{};if(loadFrame(renderer,root+"/tiles/terrain_"+key+".w2sp",f)){terrain_.emplace(key,f.texture);f.texture=nullptr;}}
 SDL_Log("Warcraft II graphics: %u sprite groups, %u terrain textures",static_cast<unsigned>(sprites_.size()),static_cast<unsigned>(terrain_.size()));
 return !sprites_.empty()||!terrain_.empty();
}
void SpriteAssets::shutdown()noexcept{
 for(auto&item:sprites_)for(auto&f:item.second){if(f.texture)SDL_DestroyTexture(f.texture);f.texture=nullptr;}sprites_.clear();
 for(auto&item:terrain_)if(item.second)SDL_DestroyTexture(item.second);terrain_.clear();
}
bool SpriteAssets::drawSprite(SDL_Renderer*renderer,const std::string&key,std::size_t index,float cx,float cy,float scale)const{
 const auto it=sprites_.find(key);if(!renderer||it==sprites_.end()||it->second.empty()||scale<=0.0f)return false;
 const Frame&f=it->second[index%it->second.size()];
 SDL_FRect dst{cx-static_cast<float>(f.canvasWidth)*scale*0.5f+static_cast<float>(f.xOffset)*scale,cy-static_cast<float>(f.canvasHeight)*scale*0.5f+static_cast<float>(f.yOffset)*scale,static_cast<float>(f.width)*scale,static_cast<float>(f.height)*scale};
 return SDL_RenderTexture(renderer,f.texture,nullptr,&dst);
}
bool SpriteAssets::drawTerrain(SDL_Renderer*renderer,const std::string&key,const SDL_FRect&dst)const{
 const auto it=terrain_.find(key);return renderer&&it!=terrain_.end()&&it->second&&SDL_RenderTexture(renderer,it->second,nullptr,&dst);
}
std::size_t SpriteAssets::spriteFrameCount(const std::string&key)const noexcept{const auto it=sprites_.find(key);return it==sprites_.end()?0U:it->second.size();}
}
