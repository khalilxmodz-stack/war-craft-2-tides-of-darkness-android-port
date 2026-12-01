#pragma once
#include "engine/Map.h"
#include <SDL3/SDL.h>
namespace wc2 { class Game { public: bool initialize(); void run(); void shutdown(); private: void render(); SDL_Window* window_{}; SDL_Renderer* renderer_{}; Map map_{32,24}; bool running_{true}; }; }
