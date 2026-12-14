#ifndef NEWAGE_MUSIC_PLAYER_H_
#define NEWAGE_MUSIC_PLAYER_H_

#include <SDL3/SDL_audio.h>
#include <string>
#include <vector>

namespace mutalisk
{

// Plays an Ogg Vorbis or WAV file from any position and reports how far it got. Needs SDL's audio subsystem.
class MusicPlayer
{
  public:
    MusicPlayer();
    ~MusicPlayer();

  // the format is told by the extension, .ogg or anything else for WAV; throws std::runtime_error when the file cannot be played
    void load(std::string const &path);

    void play(double fromSeconds);
    void stop();
    bool isPlaying() const;
  // position in the file, only meaningful while playing
    double position() const;

  private:
    MusicPlayer(MusicPlayer const &);
    MusicPlayer &operator=(MusicPlayer const &);

    void decodeOgg(std::string const &path);
    void decodeWav(std::string const &path);
    unsigned bytesPerSecond() const;
    Uint32 sampleBytes() const;

    std::vector<Uint8> mSamples;
    SDL_AudioSpec mFormat;
    SDL_AudioStream *mStream;
    Uint32 mStartByte;
    bool mPlaying;
};

} // namespace mutalisk

#endif // NEWAGE_MUSIC_PLAYER_H_
