#include "MusicPlayer.h"

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_stdinc.h>
#include <stdexcept>

namespace mutalisk
{

MusicPlayer::MusicPlayer()
: mSamples(0), mSampleBytes(0), mStream(0), mStartByte(0), mPlaying(false)
{
  SDL_zero(mFormat);
}

MusicPlayer::~MusicPlayer()
{
  if(mStream)
    SDL_DestroyAudioStream(mStream);
  SDL_free(mSamples);
}

void MusicPlayer::load(std::string const& path)
{
  if(!SDL_LoadWAV(path.c_str(), &mFormat, &mSamples, &mSampleBytes))
    throw std::runtime_error("cannot read the WAV file " + path + ": " + SDL_GetError());

  mStream = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &mFormat, 0, 0);
  if(!mStream)
    throw std::runtime_error("cannot open an audio output device for " + path + ": " + SDL_GetError());
}

unsigned MusicPlayer::bytesPerSecond() const
{
  return static_cast<unsigned>(mFormat.freq * mFormat.channels * SDL_AUDIO_BYTESIZE(mFormat.format));
}

void MusicPlayer::play(double fromSeconds)
{
  stop();
  if(!mStream || fromSeconds < 0.0)
    return;

  double const offset = fromSeconds * bytesPerSecond();
  if(offset >= mSampleBytes)
    return;
  unsigned const frameBytes = mFormat.channels * SDL_AUDIO_BYTESIZE(mFormat.format);
  mStartByte = static_cast<Uint32>(offset) / frameBytes * frameBytes;

  SDL_PutAudioStreamData(mStream, mSamples + mStartByte, static_cast<int>(mSampleBytes - mStartByte));
  SDL_FlushAudioStream(mStream);
  SDL_ResumeAudioStreamDevice(mStream);
  mPlaying = true;
}

void MusicPlayer::stop()
{
  if(!mStream || !mPlaying)
    return;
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
  Uint32 const consumed = (mSampleBytes - mStartByte) - static_cast<Uint32>(SDL_GetAudioStreamQueued(mStream));
  return static_cast<double>(mStartByte + consumed) / bytesPerSecond();
}

} // namespace mutalisk
