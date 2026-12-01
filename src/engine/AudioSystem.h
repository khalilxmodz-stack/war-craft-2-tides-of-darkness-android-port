#pragma once
#include <SDL3/SDL.h>
#include <string>
#include <unordered_map>
#include <vector>

namespace wc2 {
class AudioSystem {
public:
 bool initialize(const std::string& root);
 void playEffect();
 void shutdown() noexcept;
 std::size_t effectCount() const noexcept { return files_.size(); }
private:
 std::vector<std::string> files_;
 std::unordered_map<std::string, SDL_AudioStream*> streams_;
 std::size_t nextEffect_{};
};
}
