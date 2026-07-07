//
// Created by rober on 04.02.2026.
//

#ifndef GI_RADIANCECASCADE_SCENE_H
#define GI_RADIANCECASCADE_SCENE_H
#include <memory>
#include <string>

#include "SDFSceneBuilder.h"


namespace grc::obj
{
    class Camera;
}

namespace grc::gfx
{
    class Renderer;
}

namespace grc::scene
{
    class SceneNode;

    class Scene {
    public:
        Scene(std::string name);

        void update(float deltaTime);

        void cullAndSubmit(gfx::Renderer* renderer) const;

        void addCamera(SceneNode* cameraNode);

        void removeCamera(SceneNode* cameraNode);

        void setActiveCamera(SceneNode* cameraNode);

        obj::Camera* getActiveCamera() const;

        SceneNode* getRoot() const { return m_root.get(); }
        const std::string& getName() const { return m_name; }
        SDFSceneBuilder* getSDFSceneBuilder() {return &m_sdfBuilder;}

    private:
        std::string m_name;
        std::unique_ptr<SceneNode> m_root;
        SDFSceneBuilder m_sdfBuilder;

        std::vector<SceneNode*> m_cameras;
        SceneNode* m_activeCamera = nullptr;
    };
}

#endif //GI_RADIANCECASCADE_SCENE_H
