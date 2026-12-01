#pragma once
#include "engine/Map.h"
#include "engine/UnitSystem.h"
#include "engine/Economy.h"
#include "engine/ResourceSystem.h"
#include "engine/BuildingSystem.h"
#include <SDL3/SDL.h>
namespace wc2 {
class Game {
public: bool initialize(); void run(); void shutdown();
private:
 void render(); void clampCamera(int viewW,int viewH);
 SDL_Window* window_{}; SDL_Renderer* renderer_{}; Map map_{64,48}; UnitSystem units_;
 Economy economy_; ResourceSystem resources_; BuildingSystem buildings_;
 bool running_{true}; int cameraX_{},cameraY_{}; float zoom_{1.0f}; int tileSize_{32};
 bool buildMode_{}; BuildingType buildingChoice_{BuildingType::Farm};
};
}