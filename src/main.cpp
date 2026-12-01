#include "engine/Game.h"
int main(){wc2::Game g;if(!g.initialize()){g.shutdown();return 1;}g.run();g.shutdown();return 0;}
