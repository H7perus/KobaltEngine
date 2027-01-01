/// TEST: Temporary, until there is an actual audio system.
#pragma once

#include "BasicTypeAliases.h"

#include <SDL3/SDL_audio.h>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_init.h>

#include <array>
#include <cstdio>
#include <string>
#include <unordered_map>

namespace KE
{
// Plays a WAV file. Files are loaded on first use and kept. Up to 8 sounds overlap, after that the oldest is cut off.
// Not thread safe, always call this from the same thread (the tick thread for now).
inline void PlaySoundFile(const std::string& path, float volume = 1.f, float pitch = 1.f)
{
    struct Sound
    {
        SDL_AudioSpec spec{};
        Uint8*        data   = nullptr;
        Uint32        length = 0;
    };

    static SDL_AudioDeviceID                      device = 0;
    static std::array<SDL_AudioStream*, 8>        streams{};
    static size_t                                 nextStream = 0;
    static std::unordered_map<std::string, Sound> sounds;

    static bool initialised = false;
    if (!initialised)
    {
        initialised = true;
        if (SDL_InitSubSystem(SDL_INIT_AUDIO))
            device = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
        if (!device)
            std::printf("Could not open an audio device: %s\n", SDL_GetError());
    }
    if (!device)
        return;

    auto [entry, isNew] = sounds.try_emplace(path);
    Sound& sound        = entry->second;
    if (isNew && !SDL_LoadWAV(path.c_str(), &sound.spec, &sound.data, &sound.length))
        std::printf("Could not load %s: %s\n", path.c_str(), SDL_GetError());
    if (!sound.data)
        return;

    SDL_AudioStream*& stream = streams[nextStream];
    nextStream               = (nextStream + 1) % streams.size();

    if (!stream)
    {
        stream = SDL_CreateAudioStream(&sound.spec, &sound.spec);
        if (!stream || !SDL_BindAudioStream(device, stream)) // binding sets the output format to the device's
        {
            std::printf("Could not create an audio stream: %s\n", SDL_GetError());
            SDL_DestroyAudioStream(stream);
            stream = nullptr;
            return;
        }
    }

    SDL_ClearAudioStream(stream);
    SDL_SetAudioStreamFormat(stream, &sound.spec, nullptr);
    SDL_SetAudioStreamGain(stream, volume);
    SDL_SetAudioStreamFrequencyRatio(stream, pitch);
    SDL_PutAudioStreamData(stream, sound.data, int(sound.length));
    SDL_FlushAudioStream(stream); // nothing follows, so play it to the very end
}
} // namespace KE
