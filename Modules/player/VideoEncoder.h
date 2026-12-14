#ifndef MUTALISK_VIDEO_ENCODER_H_
#define MUTALISK_VIDEO_ENCODER_H_

#include <stdio.h>
#include <string>

namespace mutalisk
{

struct VideoFormat
{
    unsigned width;
    unsigned height;
    unsigned framesPerSecond;
};

  // the soundtrack is left empty for a silent video
struct VideoFiles
{
    std::string output;
    std::string soundtrack;
};

  // Encodes RGBA frames into an H.264 video with the ffmpeg program, which must be on the PATH, and adds the soundtrack.
class VideoEncoder
{
  public:
    VideoEncoder(VideoFormat const &format, VideoFiles const &files);
    ~VideoEncoder();

    // width * height RGBA pixels, top row first
    void write(void const *pixels);
    // waits for ffmpeg to write the whole file; throws std::runtime_error when it failed
    void finish();

  private:
    VideoEncoder(VideoEncoder const &);
    VideoEncoder &operator=(VideoEncoder const &);

    static std::string commandLine(VideoFormat const &format, VideoFiles const &files);

    size_t mFrameBytes;
    FILE *mFfmpeg;
};

} // namespace mutalisk

#endif // MUTALISK_VIDEO_ENCODER_H_
