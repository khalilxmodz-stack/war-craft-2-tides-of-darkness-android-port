#include "engine/AudioSystem.h"
#include <cstdio>

namespace wc2 {
bool AudioSystem::initialize(const std::string& root) {
 shutdown();
 if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) {
  SDL_Log("Audio subsystem unavailable: %s", SDL_GetError());
  return false;
 }
 // SFXDAT entries are the game's digital effects. Keep speech and movie
 // tracks separate so gameplay cues do not unexpectedly play dialogue.
 for (int i = 0; i < 512; ++i) {
  char name[32]{};
  std::snprintf(name, sizeof(name), "sfxdat_%03d.wav", i);
  const std::string path = root + "/audio/" + name;
  SDL_AudioSpec spec{};
  Uint8* data = nullptr;
  Uint32 length = 0;
  if (SDL_LoadWAV(path.c_str(), &spec, &data, &length)) {
   SDL_free(data);
   files_.push_back(path);
  }
 }
 SDL_Log("Warcraft II audio: %u digital effects found",
         static_cast<unsigned>(files_.size()));
 return !files_.empty();
}
void AudioSystem::playEffect() {
 if (files_.empty()) return;
 const std::string& path = files_[nextEffect_++ % files_.size()];
 SDL_AudioStream*& stream = streams_[path];
 if (!stream) {
  SDL_AudioSpec spec{};
  Uint8* data = nullptr;
  Uint32 length = 0;
  if (!SDL_LoadWAV(path.c_str(), &spec, &data, &length)) return;
  stream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                     &spec, nullptr, nullptr);
  if (!stream) {
   SDL_free(data);
   SDL_Log("Could not open audio stream: %s", SDL_GetError());
   return;
  }
  SDL_ResumeAudioStreamDevice(stream);
  SDL_PutAudioStreamData(stream, data, static_cast<int>(length));
  SDL_free(data);
  return;
 }
 SDL_ClearAudioStream(stream);
 SDL_AudioSpec spec{};
 Uint8* data = nullptr;
 Uint32 length = 0;
 if (!SDL_LoadWAV(path.c_str(), &spec, &data, &length)) return;
 SDL_PutAudioStreamData(stream, data, static_cast<int>(length));
 SDL_free(data);
 SDL_ResumeAudioStreamDevice(stream);
}
void AudioSystem::shutdown() noexcept {
 for (auto& item : streams_) if (item.second) SDL_DestroyAudioStream(item.second);
 streams_.clear();
 files_.clear();
 nextEffect_ = 0;
}
}
