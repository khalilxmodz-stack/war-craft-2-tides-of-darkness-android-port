#pragma once
#include "engine/Map.h"
#include <SDL3/SDL.h>
namespace wc2 { class Game { public: bool initialize(); void run(); void shutdown(); private: void render(); SDL_Window* window_{}; SDL_Renderer* renderer_{}; Map map_{64,48}; bool running_{true}; int cameraX_{},cameraY_{}; float zoom_{1.0f}; }; }