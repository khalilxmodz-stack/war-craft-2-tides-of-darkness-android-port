#pragma once
#include "engine/Map.h"
#include "engine/UnitSystem.h"
#include "engine/Economy.h"
#include "engine/ResourceSystem.h"
#include "engine/BuildingSystem.h"
#include "engine/StrategicAI.h"
#include <SDL3/SDL.h>
namespace wc2 {
class Game {
public: bool initialize(); void run(); void shutdown();
private:
 void render(); void clampCamera(int viewW,int viewH); void handleTap(float px,float py,bool right=false);
 SDL_Window* window_{}; SDL_Renderer* renderer_{}; Map map_{64,48}; UnitSystem units_;
 Economy economy_; Economy aiEconomy_; ResourceSystem resources_; BuildingSystem buildings_; StrategicAI ai_;
 bool running_{true}; int cameraX_{},cameraY_{}; float zoom_{1.0f}; int tileSize_{32};
 bool buildMode_{}; int commandMode_{}; BuildingType buildingChoice_{BuildingType::Farm}; int selectedBuildingId_{-1};
 bool fingerDragging_{}; float fingerStartX_{},fingerStartY_{},fingerLastX_{},fingerLastY_{};
};
}