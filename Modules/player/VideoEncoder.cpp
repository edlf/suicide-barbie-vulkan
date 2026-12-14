#include "VideoEncoder.h"

#include <stdexcept>

#if defined(_WIN32)
#define openPipe _popen
#define closePipe _pclose
#else
#include <signal.h>
#define openPipe popen
#define closePipe pclose
#endif

namespace mutalisk
{

VideoEncoder::VideoEncoder(VideoFormat const &format, VideoFiles const &files) : mFrameBytes(size_t(format.width) * format.height * 4), mFfmpeg(0)
{
#if !defined(_WIN32)
    // ffmpeg quitting early is reported by write, instead of ending the demo with SIGPIPE
    signal(SIGPIPE, SIG_IGN);
#endif
    mFfmpeg = openPipe(commandLine(format, files).c_str(), "wb");
    if (!mFfmpeg)
    {
        throw std::runtime_error("cannot start ffmpeg to encode " + files.output);
    }
}

VideoEncoder::~VideoEncoder()
{
    if (mFfmpeg)
    {
        closePipe(mFfmpeg);
    }
}

std::string VideoEncoder::commandLine(VideoFormat const &format, VideoFiles const &files)
{
    std::string const size = std::to_string(format.width) + "x" + std::to_string(format.height);
    std::string command = "ffmpeg -hide_banner -loglevel warning -y -f rawvideo -pixel_format rgba -video_size " + size + " -framerate " +
                          std::to_string(format.framesPerSecond) + " -i -";
    if (!files.soundtrack.empty())
    {
        command += " -i \"" + files.soundtrack + "\" -map 0:v -map 1:a -c:a aac -b:a 320k -shortest";
    }
    return command + " -c:v libx264 -preset medium -crf 16 -pix_fmt yuv420p \"" + files.output + "\"";
}

void VideoEncoder::write(void const *pixels)
{
    if (fwrite(pixels, 1, mFrameBytes, mFfmpeg) != mFrameBytes)
    {
        throw std::runtime_error("ffmpeg stopped taking frames: is it on the PATH, and can it write the video file?");
    }
}

void VideoEncoder::finish()
{
    int const status = closePipe(mFfmpeg);
    mFfmpeg = 0;
    if (status != 0)
    {
        throw std::runtime_error("ffmpeg failed to encode the video, exit status " + std::to_string(status));
    }
}

} // namespace mutalisk
