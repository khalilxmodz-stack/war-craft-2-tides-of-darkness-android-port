#include "engine/AudioSystem.h"
#include <cstdio>

namespace wc2 {
bool AudioSystem::initialize(const std::string& root) {
 shutdown();
 // SDL_INIT_AUDIO is initialized together with the video subsystem by Game.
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
 SDL_AudioSpec spec{};
 Uint8* data = nullptr;
 Uint32 length = 0;
 if (!SDL_LoadWAV(path.c_str(), &spec, &data, &length)) return;
 if (!stream_) {
  stream_ = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK,
                                      &spec, nullptr, nullptr);
  if (!stream_) {
   SDL_free(data);
   SDL_Log("Could not open audio stream: %s", SDL_GetError());
   return;
  }
  SDL_ResumeAudioStreamDevice(stream_);
 } else {
  SDL_ClearAudioStream(stream_);
  if (!SDL_SetAudioStreamFormat(stream_, &spec, nullptr)) {
   SDL_free(data);
   SDL_Log("Could not set audio format: %s", SDL_GetError());
   return;
  }
 }
 SDL_PutAudioStreamData(stream_, data, static_cast<int>(length));
 SDL_free(data);
}
void AudioSystem::shutdown() noexcept {
 if (stream_) SDL_DestroyAudioStream(stream_);
 stream_ = nullptr;
 files_.clear();
 nextEffect_ = 0;
}
}
