#include "AudioOutput.h"

#include <iostream>


AudioOutput::AudioOutput()
    : device_(0),
      sampleRate_(0),
      channels_(0) {
}

AudioOutput::~AudioOutput() {
    if (device_ != 0) {
        SDL_CloseAudioDevice(device_);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
}

bool AudioOutput::open(int sampleRate, int channels) {
    if (device_ != 0) {
        SDL_CloseAudioDevice(device_);
        device_ = 0;
    }

    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
        std::cerr << "SDL audio init failed: "
                  << SDL_GetError() << "\n";
        return false;
    }

    SDL_AudioSpec want{};
    SDL_AudioSpec have{};

    want.freq     = sampleRate;
    want.format   = AUDIO_S16SYS;
    want.channels = static_cast<Uint8>(channels);
    want.samples  = 4096;
    want.callback = nullptr; // PUSH MODE

    device_ = SDL_OpenAudioDevice(
        nullptr,
        0,
        &want,
        &have,
        0
    );

    if (device_ == 0) {
        std::cerr << "SDL_OpenAudioDevice failed: "
                  << SDL_GetError() << "\n";
        return false;
    }

    sampleRate_ = have.freq;
    channels_   = have.channels;

    SDL_PauseAudioDevice(device_, 0);

    return true;
}

void AudioOutput::play(const uint8_t* data, int size) {

    if (device_ == 0 || !data || size <= 0) return;

    SDL_QueueAudio(device_, data, size);
}

void AudioOutput::pause(bool enabled) {
    if (device_ == 0) return;
    SDL_PauseAudioDevice(device_, enabled ? 1 : 0);
}

void AudioOutput::clear() {
    if (device_ == 0) return;
    SDL_ClearQueuedAudio(device_);
}

int AudioOutput::queuedSize() const{
    if (device_ == 0) return 0;
    return static_cast<int>(SDL_GetQueuedAudioSize(device_));
}
