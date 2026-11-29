#ifndef NEWAGE_MUSIC_PLAYER_H_
#define NEWAGE_MUSIC_PLAYER_H_

#include <SDL3/SDL_audio.h>
#include <string>

namespace mutalisk
{

// Plays a WAV file from any position and reports how far it got. Needs SDL's audio subsystem.
class MusicPlayer
{
public:
  MusicPlayer();
  ~MusicPlayer();

  // throws std::runtime_error when the file cannot be played
  void load(std::string const& path);

  void play(double fromSeconds);
  void stop();
  bool isPlaying() const;
  // position in the file, only meaningful while playing
  double position() const;

private:
  MusicPlayer(MusicPlayer const&);
  MusicPlayer& operator= (MusicPlayer const&);

  unsigned bytesPerSecond() const;

  Uint8* mSamples;
  Uint32 mSampleBytes;
  SDL_AudioSpec mFormat;
  SDL_AudioStream* mStream;
  Uint32 mStartByte;
  bool mPlaying;
};

} // namespace mutalisk

#endif // NEWAGE_MUSIC_PLAYER_H_
