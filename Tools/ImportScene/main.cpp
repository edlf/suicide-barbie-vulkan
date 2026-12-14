// Exports an FBX scene and its .props file to the data of the demo (.msk, .msh, .man, .png),
// written to the vulkan folder under the current directory.
//
// usage: ImportScene <scene.fbx>

#include "Export.h"

#include <filesystem>
#include <stdexcept>
#include <stdio.h>

using namespace fbxsdk;

namespace
{
FbxScene *loadScene(FbxManager *manager, char const *fileName)
{
    FbxImporter *importer = FbxImporter::Create(manager, "");
    if (!importer->Initialize(fileName, -1, manager->GetIOSettings()))
    {
        throw std::runtime_error(std::string("cannot open ") + fileName + ": " + importer->GetStatus().GetErrorString());
    }

    FbxScene *scene = FbxScene::Create(manager, "");
    bool const imported = importer->Import(scene);
    std::string const error = importer->GetStatus().GetErrorString();
    importer->Destroy();
    if (!imported)
    {
        throw std::runtime_error(std::string("cannot import ") + fileName + ": " + error);
    }
    return scene;
}

void printSummary()
{
    mutalisk::OutputScene const &scene = mutalisk::gExport.scene;
    printf("Exported %s: %u actors, %u meshes, %u textures, %u cameras, %u lights, %u animation clips\n",
           scene.name.c_str(),
           unsigned(scene.actors.size()),
           unsigned(scene.meshResources.size()),
           unsigned(scene.textureResources.size()),
           unsigned(scene.cameras.size()),
           unsigned(scene.lights.size()),
           unsigned(const_cast<mutant::anim_character_set &>(scene.animResource)["scene"].size()));
}

void exportScene(char const *fileName)
{
    mutalisk::ExportContext &context = mutalisk::gExport;
    context.fbxManager = FbxManager::Create();
    context.fbxManager->SetIOSettings(FbxIOSettings::Create(context.fbxManager, IOSROOT));
    printf("File: %s\n", fileName);
    context.fbxScene = loadScene(context.fbxManager, fileName);
    mutalisk::makeNodeNamesUnique(context.fbxScene);
    mutalisk::beginScene(fileName);
    mutalisk::processHierarchy(context.fbxScene);
    mutalisk::processNodeContent(context.fbxScene->GetRootNode());
    mutalisk::processAnimation(context.fbxScene);

    std::filesystem::create_directory(mutalisk::outputFolder());
    mutalisk::saveScene();
    printSummary();
    context.fbxManager->Destroy();
}
} // namespace

int main(int argumentCount, char *arguments[])
{
    if (argumentCount != 2)
    {
        fprintf(stderr, "usage: ImportScene <scene.fbx>\n");
        return 2;
    }
    try
    {
        exportScene(arguments[1]);
    }
    catch (std::exception const &error)
    {
        fprintf(stderr, "ImportScene: %s\n", error.what());
        return 1;
    }
    return 0;
}
