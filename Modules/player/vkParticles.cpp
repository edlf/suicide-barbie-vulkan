#include "vkParticles.h"
#include "vkBillboardCloud.h"

#include <algorithm>
#include <float.h>
#include <math.h>
#include <stdlib.h>
#include <string>
#include <vector>

namespace mutalisk
{

namespace
{
float const Pi = 3.14159265f;

float lengthOf(xVec3 v)
{
    return Vec3_length(&v);
}

  // read access to the vertices of a mesh blueprint: position, normal and optionally color
class SourceMesh
{
  public:
    SourceMesh(mutalisk::data::mesh const &data) : mData(data)
    {
    }

    size_t triangleCount() const
    {
        return mData.indexCount / 3;
    }

    size_t index(size_t triangle, size_t corner) const
    {
        size_t const position = triangle * 3 + corner;
        if (mData.indexSize == 4)
        {
            return reinterpret_cast<uint32_t const *>(mData.indexData)[position];
        }
        return reinterpret_cast<uint16_t const *>(mData.indexData)[position];
    }

    xVec3 position(size_t vertex) const
    {
        return element<Vec3>(vertex, 0);
    }
    Vec3 const &normal(size_t vertex) const
    {
        return element<Vec3>(vertex, sizeof(Vec3));
    }

    uint32_t color(size_t vertex) const
    {
        if (!mData.has(mutalisk::data::gpu_mesh::vfColor))
        {
            return 0xffffffff;
        }
        return element<uint32_t>(vertex, 2 * sizeof(Vec3));
    }

  private:
    template <typename T> T const &element(size_t vertex, size_t offset) const
    {
        return *reinterpret_cast<T const *>(mData.vertexData + vertex * mData.vertexStride + offset);
    }

    mutalisk::data::mesh const &mData;
};

void replaceByBillboards(RenderContext &rc, RenderableMesh &mesh, std::vector<Billboard> const &billboards)
{
    if (!billboards.empty())
    {
        mesh.mBillboards.reset(new BillboardCloud(*rc.device, *rc.frames, billboards));
    }
}

std::vector<unsigned> shuffledOrder(size_t count)
{
    std::vector<unsigned> order(count);
    for (size_t q = 0; q < count; ++q)
    {
        order[q] = static_cast<unsigned>(q);
    }
    for (size_t q = 0; q < count; ++q)
    {
        std::swap(order[q], order[rand() % count]);
    }
    return order;
}

  // a quad is two triangles which share the longest edge, its middle is the center of the quad
Billboard spriteFromTriangle(SourceMesh const &source, size_t triangle)
{
    size_t vertices[3];
    for (size_t corner = 0; corner < 3; ++corner)
    {
        vertices[corner] = source.index(triangle, corner);
    }

    float longest = 0.0f;
    float shortest = FLT_MAX;
    Billboard sprite;
    for (size_t corner = 0; corner < 3; ++corner)
    {
        xVec3 const from = source.position(vertices[corner]);
        xVec3 const to = source.position(vertices[(corner + 1) % 3]);
        float const length = lengthOf(to - from);
        shortest = (std::min)(shortest, length);
        if (length > longest)
        {
            longest = length;
            sprite.center = (from + to) * 0.5f;
        }
    }
    sprite.halfSize = shortest * 0.5f;
    sprite.normal = source.normal(vertices[0]);
    return sprite;
}

bool containsCenter(std::vector<Billboard> const &sprites, Billboard const &candidate)
{
    float const tolerance = candidate.halfSize * 0.1f;
    for (size_t q = 0; q < sprites.size(); ++q)
    {
        if (lengthOf(xVec3(sprites[q].center) - xVec3(candidate.center)) <= tolerance)
        {
            return true;
        }
    }
    return false;
}

Billboard ballFromTriangle(SourceMesh const &source, size_t triangle)
{
    size_t const first = source.index(triangle, 0);
    size_t const second = source.index(triangle, 1);
    size_t const third = source.index(triangle, 2);

    xVec3 side0 = source.position(second) - source.position(first);
    xVec3 side1 = source.position(third) - source.position(first);
    Vec3 cross;
    Vec3_cross(&cross, &side0, &side1);
    float const area = Vec3_length(&cross) * 0.5f;

    Billboard ball;
    ball.center = source.position(first) + (side0 + side1) * 0.5f;
    ball.normal = source.normal(first);
    ball.color = source.color(first);
    // size factors of the PSP release
    ball.halfSize = sqrtf(area) * (1000.0f / 1300.0f) * 1.25f;
    return ball;
}

  // The balls are blended without writing depth, so they are drawn back to front: the face looks along +z
bool isBehind(Billboard const &ball, Billboard const &other)
{
    return ball.center.z < other.center.z;
}

  // grows from nothing, overshoots and settles at full size
float popScale(float age)
{
    if (age <= 0.0f)
    {
        return 0.0f;
    }
    if (age >= 1.0f)
    {
        return 1.0f;
    }
    float const overshoot = 1.2f;
    float const end = Pi - asinf(1.0f / overshoot);
    return overshoot * sinf(age * end);
}

  // The morph between the characters: wipe in, hold, wipe out, wipe in, then looping morphs.
struct CharMorph
{
    enum Stage
    {
        Looping,
        WipeIn,
        Hold,
        WipeOut,
        WipeBack
    };

    Stage stage;
    float progress;

    explicit CharMorph(float sceneTime)
    {
        float const time = sceneTime + 0.1f;
        float const wipeInEnd = 1.0f;
        float const wipeOutStart = 10.46f;
        float const wipeOutEnd = 11.46f;
        float const wipeBackEnd = 12.46f;

        if (time < wipeInEnd)
        {
            stage = WipeIn;
            progress = 2.0f * time / wipeInEnd;
        }
        else if (time < wipeOutStart)
        {
            stage = Hold;
            progress = 2.0f;
        }
        else if (time < wipeOutEnd)
        {
            stage = WipeOut;
            progress = 1.0f + (1.0f - (time - wipeOutStart) / (wipeOutEnd - wipeOutStart));
        }
        else if (time < wipeBackEnd)
        {
            stage = WipeBack;
            progress = 1.0f + (time - wipeOutEnd) / (wipeBackEnd - wipeOutEnd);
        }
        else
        {
            float const loop = 5.0f;
            stage = Looping;
            progress = fmodf(time * 1.2f, loop);
            if (progress > loop - 0.5f)
            {
                progress = 0.0f;
            }
            progress = (std::min)(progress, loop - 1.0f);
        }
    }

    // position of one letter between the source and target character
    xVec3 position(xVec3 from, xVec3 to, xVec3 const &pivot, float delay) const
    {
        if (stage == WipeIn)
        {
            to = from;
            from.z -= 1.0f;
        }
        else if (stage == WipeOut || stage == WipeBack)
        {
            to = from;
            from.z += (stage == WipeOut) ? 2.0f : -2.0f;
        }

        float amount = (std::max)(0.0f, (std::min)(progress - 0.5f * delay, 1.0f));
        if (amount != 0.0f && amount != 1.0f)
        {
            amount = sinf((amount - 0.5f) * Pi) * 0.5f + 0.5f;
        }

        xVec3 result = from + (to - from) * amount;
        if (stage == Looping)
        {
            result = result + (pivot - result) * (sinf(amount * Pi) * 0.75f);
        }
        return result;
    }
};

  // skinned vertex positions of the current frame, every second vertex carries one letter
std::vector<xVec3> letterPositions(RenderableMesh const &mesh)
{
    std::vector<xVec3> positions(mesh.mBillboards->billboards().size());
    uint8_t const *const vertices = mesh.mSkinnedVertices.empty() ? mesh.mBlueprint.vertexData : mesh.mSkinnedVertices.data();
    for (size_t q = 0; q < positions.size(); ++q)
    {
        positions[q] = *reinterpret_cast<Vec3 const *>(vertices + 2 * q * mesh.mBlueprint.vertexStride);
    }
    return positions;
}

RenderableMesh &meshOfActor(VulkanRenderableScene const &scene, size_t actor)
{
    size_t const meshIndex = scene.mBlueprint.actors[actor].meshIndex;
    return *const_cast<VulkanRenderableScene &>(scene).mResources.meshes[meshIndex].renderable;
}

void faceCamera(VulkanRenderableScene const &scene, size_t actor, BillboardCloud &cloud)
{
    Vec3 right;
    Vec3 up;
    screenAxes(scene, actor, right, up);
    cloud.orientTowards(right, up);
}

std::vector<size_t> billboardActors(VulkanRenderableScene const &scene)
{
    std::vector<size_t> actors;
    for (size_t q = 0; q < scene.mBlueprint.actors.size(); ++q)
    {
        if (meshOfActor(scene, q).mBillboards.get())
        {
            actors.push_back(q);
        }
    }
    return actors;
}
} // namespace

void prepareSprites(RenderContext &rc, VulkanRenderableScene &scene)
{
    for (size_t q = 0; q < scene.mResources.meshes.size(); ++q)
    {
        if (std::string(scene.mBlueprint.meshIds[q]).find("_sprite") == std::string::npos)
        {
            continue;
        }

        RenderableMesh &mesh = *scene.mResources.meshes[q].renderable;
        SourceMesh const source(mesh.mBlueprint);
        std::vector<Billboard> sprites;
        for (size_t triangle = 0; triangle < source.triangleCount(); ++triangle)
        {
            Billboard const sprite = spriteFromTriangle(source, triangle);
            if (!containsCenter(sprites, sprite))
            {
                sprites.push_back(sprite);
            }
        }
        replaceByBillboards(rc, mesh, sprites);
    }
}

void renderSprites(VulkanRenderableScene const &scene)
{
    std::vector<size_t> const actors = billboardActors(scene);
    for (size_t q = 0; q < actors.size(); ++q)
    {
        faceCamera(scene, actors[q], *meshOfActor(scene, actors[q]).mBillboards);
    }
}

void prepareBalls(RenderContext &rc, VulkanRenderableScene &scene)
{
    for (size_t q = 0; q < scene.mResources.meshes.size(); ++q)
    {
        RenderableMesh &mesh = *scene.mResources.meshes[q].renderable;
        SourceMesh const source(mesh.mBlueprint);
        std::vector<Billboard> balls;
        for (size_t triangle = 0; triangle < source.triangleCount(); ++triangle)
        {
            balls.push_back(ballFromTriangle(source, triangle));
        }
        std::stable_sort(balls.begin(), balls.end(), isBehind);
        replaceByBillboards(rc, mesh, balls);
    }
}

void renderBalls(VulkanRenderableScene const &scene)
{
    float const delayPerBall = 1.0f / 520.0f;
    float const halfLength = scene.mState.clip->clip_length() * 0.5f;
  // the balls disappear again in the second half of the clip
    float const time = (scene.mState.time > halfLength) ? 2.0f * halfLength - scene.mState.time : scene.mState.time;

    std::vector<size_t> const actors = billboardActors(scene);
    for (size_t q = 0; q < actors.size(); ++q)
    {
        BillboardCloud &cloud = *meshOfActor(scene, actors[q]).mBillboards;
        std::vector<Billboard> &balls = cloud.billboards();

        srand(0);
        std::vector<unsigned> const order = shuffledOrder(balls.size());
        std::vector<float> fullSizes(balls.size());
        for (size_t turn = 0; turn < order.size(); ++turn)
        {
            size_t const ball = order[turn];
            fullSizes[ball] = balls[ball].halfSize;
            balls[ball].halfSize *= popScale((time - (turn + 1) * delayPerBall) * 2.5f);
        }

        faceCamera(scene, actors[q], cloud);
        for (size_t ball = 0; ball < balls.size(); ++ball)
        {
            balls[ball].halfSize = fullSizes[ball];
        }
    }
}

void prepareChars(RenderContext &rc, VulkanRenderableScene &scene)
{
    int const lettersPerRow = 4;
    float const letterExtent = 1.0f / lettersPerRow;

    for (size_t q = 0; q < scene.mResources.meshes.size(); ++q)
    {
        RenderableMesh &mesh = *scene.mResources.meshes[q].renderable;
        if (!mesh.mBlueprint.skinInfo)
        {
            continue;
        }

        srand(0);
        std::vector<Billboard> letters(mesh.mBlueprint.vertexCount / 2);
        for (size_t letter = 0; letter < letters.size(); ++letter)
        {
            float const u = letterExtent * (rand() % lettersPerRow);
            float const v = letterExtent * (rand() % lettersPerRow);
            letters[letter].uvTopLeft.u = u;
            letters[letter].uvTopLeft.v = v;
            letters[letter].uvBottomRight.u = u + letterExtent;
            letters[letter].uvBottomRight.v = v + letterExtent;
        }
        replaceByBillboards(rc, mesh, letters);
    }
}

void renderChars(VulkanRenderableScene const &scene)
{
    float const letterHalfSize = 0.03f;
    std::vector<size_t> const actors = billboardActors(scene);
    if (actors.empty())
    {
        return;
    }

    CharMorph const morph(scene.mState.time);
    size_t visibleLetters = meshOfActor(scene, actors[0]).mBillboards->billboards().size();
    for (size_t q = 1; q < actors.size(); ++q)
    {
        visibleLetters = (std::min)(visibleLetters, meshOfActor(scene, actors[q]).mBillboards->billboards().size());
    }

    srand(0);
    std::vector<unsigned> const delays = shuffledOrder(visibleLetters);

  // each character morphs towards the next one
    for (size_t q = 0; q < actors.size(); ++q)
    {
        RenderableMesh &mesh = meshOfActor(scene, actors[q]);
        std::vector<xVec3> const from = letterPositions(mesh);
        std::vector<xVec3> const to = letterPositions(meshOfActor(scene, actors[(q + 1) % actors.size()]));
        std::vector<Billboard> &letters = mesh.mBillboards->billboards();

        for (size_t letter = 0; letter < letters.size(); ++letter)
        {
            bool const visible = letter < visibleLetters;
            letters[letter].halfSize = visible ? letterHalfSize : 0.0f;
            if (visible)
            {
                float const delay = delays[letter] / static_cast<float>(visibleLetters);
                letters[letter].center = morph.position(from[letter], to[letter], to[0], delay);
            }
        }
        faceCamera(scene, actors[q], *mesh.mBillboards);
    }
}

} // namespace mutalisk
