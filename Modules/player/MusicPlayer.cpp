#include "MusicPlayer.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_stdinc.h>
#include <cstdlib>
#include <stdexcept>

#define STB_VORBIS_HEADER_ONLY
#include <stb_vorbis.c>

namespace mutalisk
{

namespace
{

bool hasOggExtension(std::string const &path)
{
    std::string const extension = ".ogg";
    return path.size() >= extension.size() && SDL_strcasecmp(path.c_str() + path.size() - extension.size(), extension.c_str()) == 0;
}

} // namespace

MusicPlayer::MusicPlayer() : mStream(0), mStartByte(0), mPlaying(false)
{
    SDL_zero(mFormat);
}

MusicPlayer::~MusicPlayer()
{
    if (mStream)
    {
        SDL_DestroyAudioStream(mStream);
    }
}

void MusicPlayer::load(std::string const &path)
{
    if (hasOggExtension(path))
    {
        decodeOgg(path);
    }
    else
    {
        decodeWav(path);
    }

    mStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &mFormat, 0, 0);
    if (!mStream)
    {
        throw std::runtime_error("cannot open an audio output device for " + path + ": " + SDL_GetError());
    }
}

void MusicPlayer::decodeOgg(std::string const &path)
{
    int channels = 0;
    int frequency = 0;
    short *samples = 0;
    int const frames = stb_vorbis_decode_filename(path.c_str(), &channels, &frequency, &samples);
    if (frames < 0)
    {
        throw std::runtime_error("cannot read the Ogg Vorbis file " + path);
    }

    Uint8 const *bytes = reinterpret_cast<Uint8 const *>(samples);
    mSamples.assign(bytes, bytes + static_cast<size_t>(frames) * channels * sizeof(short));
    std::free(samples);

    mFormat.format = SDL_AUDIO_S16;
    mFormat.channels = channels;
    mFormat.freq = frequency;
}

void MusicPlayer::decodeWav(std::string const &path)
{
    Uint8 *samples = 0;
    Uint32 byteCount = 0;
    if (!SDL_LoadWAV(path.c_str(), &mFormat, &samples, &byteCount))
    {
        throw std::runtime_error("cannot read the WAV file " + path + ": " + SDL_GetError());
    }

    mSamples.assign(samples, samples + byteCount);
    SDL_free(samples);
}

unsigned MusicPlayer::bytesPerSecond() const
{
    return static_cast<unsigned>(mFormat.freq * mFormat.channels * SDL_AUDIO_BYTESIZE(mFormat.format));
}

Uint32 MusicPlayer::sampleBytes() const
{
    return static_cast<Uint32>(mSamples.size());
}

void MusicPlayer::play(double fromSeconds)
{
    stop();
    if (!mStream || fromSeconds < 0.0)
    {
        return;
    }

    double const offset = fromSeconds * bytesPerSecond();
    if (offset >= sampleBytes())
    {
        return;
    }
    unsigned const frameBytes = mFormat.channels * SDL_AUDIO_BYTESIZE(mFormat.format);
    mStartByte = static_cast<Uint32>(offset) / frameBytes * frameBytes;

    SDL_PutAudioStreamData(mStream, mSamples.data() + mStartByte, static_cast<int>(sampleBytes() - mStartByte));
    SDL_FlushAudioStream(mStream);
    SDL_ResumeAudioStreamDevice(mStream);
    mPlaying = true;
}

void MusicPlayer::stop()
{
    if (!mStream || !mPlaying)
    {
        return;
    }
    SDL_PauseAudioStreamDevice(mStream);
    SDL_ClearAudioStream(mStream);
    mPlaying = false;
}

bool MusicPlayer::isPlaying() const
{
    return mPlaying && SDL_GetAudioStreamQueued(mStream) > 0;
}

double MusicPlayer::position() const
{
    Uint32 const consumed = (sampleBytes() - mStartByte) - static_cast<Uint32>(SDL_GetAudioStreamQueued(mStream));
    return static_cast<double>(mStartByte + consumed) / bytesPerSecond();
}

} // namespace mutalisk
