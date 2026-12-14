#include "FrameMeter.h"
#include "ProcessMemory.h"

#include <algorithm>
#include <imgui.h>
#include <stdio.h>

namespace
{
float const Width = 230.0f;
float const Height = 74.0f;
float const TargetMs = 16.67f;
float const GraphFloorMs = 33.3f;
double const MemorySamplingSeconds = 0.5;

ImU32 frameColour(float ms)
{
    if (ms <= 16.8f)
    {
        return IM_COL32(90, 220, 90, 230);
    }
    return ms <= 33.4f ? IM_COL32(230, 210, 70, 230) : IM_COL32(230, 80, 70, 240);
}
} // namespace

namespace debug
{

FrameMeter::FrameMeter() : mNext(0), mMemorySampledAt(-1.0)
{
    std::fill(mFrameMs, mFrameMs + History, 0.0f);
    mMemoryText[0] = 0;
}

void FrameMeter::recordFrame(float seconds)
{
    mFrameMs[mNext] = seconds * 1000.0f;
    mNext = (mNext + 1) % History;
}

float FrameMeter::averageMs() const
{
    float sum = 0.0f;
    int count = 0;
    for (int frame = 0; frame < History; ++frame)
    {
        if (mFrameMs[frame] > 0.0f)
        {
            sum += mFrameMs[frame];
            ++count;
        }
    }
    return count ? sum / static_cast<float>(count) : 0.0f;
}

float FrameMeter::worstMs() const
{
    return *std::max_element(mFrameMs, mFrameMs + History);
}

void FrameMeter::draw(mutalisk::vulkan::Device const &device)
{
    ImDrawList *const drawList = ImGui::GetForegroundDrawList();
    float const left = ImGui::GetIO().DisplaySize.x - Width - 6.0f;
    float const top = 6.0f;
    float const average = averageMs();
    float const worst = std::max(0.0f, worstMs());
    drawList->AddRectFilled(ImVec2(left, top), ImVec2(left + Width, top + Height), IM_COL32(0, 0, 0, 160), 3.0f);

    char text[64];
    snprintf(text, sizeof(text), "%.0f fps  %.2f ms  (max %.1f)", average > 0.0f ? 1000.0f / average : 0.0f, average, worst);
    drawList->AddText(ImVec2(left + 5.0f, top + 3.0f), IM_COL32(255, 255, 255, 230), text);
    sampleMemoryUse(device);
    drawList->AddText(ImVec2(left + 5.0f, top + 19.0f), IM_COL32(200, 200, 200, 230), mMemoryText);
    drawGraph(left, top, worst);
}

// 0 .. max(33.3 ms, the worst frame), oldest on the left; one segment per pair of frames, coloured by the newer one
void FrameMeter::drawGraph(float left, float top, float worst) const
{
    ImDrawList *const drawList = ImGui::GetForegroundDrawList();
    float const graphLeft = left + 5.0f;
    float const graphTop = top + 36.0f;
    float const graphWidth = Width - 10.0f;
    float const graphHeight = Height - 41.0f;
    float const highestMs = std::max(GraphFloorMs, worst);
    float const step = graphWidth / static_cast<float>(History - 1);

    float const targetY = graphTop + graphHeight - TargetMs / highestMs * graphHeight;
    drawList->AddLine(ImVec2(graphLeft, targetY), ImVec2(graphLeft + graphWidth, targetY), IM_COL32(255, 255, 255, 50));

    bool previousRecorded = false;
    ImVec2 previous;
    for (int frame = 0; frame < History; ++frame)
    {
        float const frameMs = mFrameMs[(mNext + frame) % History];
        bool const recorded = frameMs > 0.0f;
        ImVec2 const point(graphLeft + step * static_cast<float>(frame), graphTop + graphHeight - std::min(frameMs, highestMs) / highestMs * graphHeight);
        if (previousRecorded && recorded)
        {
            drawList->AddLine(previous, point, frameColour(frameMs), 1.5f);
        }
        previous = point;
        previousRecorded = recorded;
    }
}

void FrameMeter::sampleMemoryUse(mutalisk::vulkan::Device const &device)
{
    double const now = ImGui::GetTime();
    if (mMemorySampledAt >= 0.0 && now - mMemorySampledAt < MemorySamplingSeconds)
    {
        return;
    }
    mMemorySampledAt = now;

    double const mib = 1024.0 * 1024.0;
    double const ram = static_cast<double>(processPrivateMemory()) / mib;
    if (device.reportsVideoMemory())
    {
        snprintf(mMemoryText, sizeof(mMemoryText), "RAM %.0f MB  VRAM %.0f MB", ram, static_cast<double>(device.videoMemoryInUse()) / mib);
    }
    else
    {
        snprintf(mMemoryText, sizeof(mMemoryText), "RAM %.0f MB", ram);
    }
}

} // namespace debug
