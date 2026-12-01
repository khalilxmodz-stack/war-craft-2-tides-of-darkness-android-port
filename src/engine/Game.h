#pragma once
#include "engine/Map.h"
#include "engine/FogOfWar.h"
#include "engine/SpriteAssets.h"
#include "engine/AudioSystem.h"
#include "engine/UnitSystem.h"
#include "engine/Economy.h"
#include "engine/ResourceSystem.h"
#include "engine/BuildingSystem.h"
#include "engine/StrategicAI.h"
#include <SDL3/SDL.h>
#include <string>
#include <array>
namespace wc2 {
class Game {
public:
 bool initialize();
 void run();
 void shutdown();
private:
 void render();
 void clampCamera(int viewW,int viewH);
 void handleTap(float px,float py,bool right=false);
 void handleMapSelection(float x0,float y0,float x1,float y1);
 void issueContextOrder(int tileX,int tileY);
 void setStatus(const char*message);
 bool queueTraining(UnitRole role,BuildingType producerType);
 SDL_Window* window_{};
 SDL_Renderer* renderer_{};
 Map map_{64,48};
 FogOfWar fog_{64,48};
 SpriteAssets sprites_;
 AudioSystem audio_;
 UnitSystem units_;
 Economy economy_;
 Economy aiEconomy_;
 ResourceSystem resources_;
 BuildingSystem buildings_;
 StrategicAI ai_;
 bool running_{true};
 int cameraX_{},cameraY_{};
 float zoom_{1.0f};
 int tileSize_{32};
 bool buildMode_{};
 int commandMode_{};
 BuildingType buildingChoice_{BuildingType::Farm};
 int selectedBuildingId_{-1};
 std::array<std::vector<int>,4>savedGroups_{};int formationMode_{};
 bool mousePressed_{},mouseOnMap_{},mouseMoved_{},middleDragging_{};
 float mouseStartX_{},mouseStartY_{},mouseLastX_{},mouseLastY_{};
 SDL_FingerID touchFingerIds_[2]{};
 float touchX_[2]{},touchY_[2]{};
 float touchStartX_{},touchStartY_{};
 int touchCount_{};
 float pinchDistance_{},pinchMidX_{},pinchMidY_{};
 bool touchMoved_{};
 std::string statusMessage_;
 int statusTicks_{};
};
}
