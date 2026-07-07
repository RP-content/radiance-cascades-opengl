//
// Created by rober on 04.02.2026.
//

#ifndef GI_RADIANCECASCADE_SCENEOBJECT_H
#define GI_RADIANCECASCADE_SCENEOBJECT_H
#include <glm/fwd.hpp>


namespace grc::gfx
{
    class Renderer;
}

namespace grc::scene
{
    class SceneNode;
}

namespace grc::obj
{
    enum class SceneObjectType:uint8_t
    {
        Empty = 0,
        Mesh,
        Camera,
        Light,
    };

    class SceneObject {
    public:

        virtual ~SceneObject() = default;
        const SceneObjectType type;
        SceneObject(SceneObjectType t) : type(t) {}
        // Referenz zum Node, falls das Objekt wissen muss, wo es ist
        scene::SceneNode* ownerNode = nullptr;

        virtual void update(float deltaTime) {}
        virtual void cullAndSubmit(gfx::Renderer* renderer,const glm::mat4& globalTransform) {}

        // Für den Inspector: Jedes Objekt kann eigene UI-Elemente haben
        virtual void onInspectorGui() {}
    };
} // world

#endif //GI_RADIANCECASCADE_SCENEOBJECT_H