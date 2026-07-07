//
// SceneNode.h
//

#ifndef GI_RADIANCECASCADE_SCENENODE_H
#define GI_RADIANCECASCADE_SCENENODE_H

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "Transform.h"
#include "core/Logger.h"
#include "obj/SceneObject.h"

namespace grc::gfx
{
    class Renderer;
}

namespace grc::scene
{
    class SceneNode
    {
    public:
        explicit SceneNode(std::string nodeName)
            : name(std::move(nodeName))
              , id(s_nextID++)
        {
            core::Logger::log(core::LogLevel::Info, "Creating SceneNode: " + name);
        }


        void addChild(std::unique_ptr<SceneNode> child);
        static bool IsDescendant(SceneNode* node, SceneNode* candidate);
        static void ChangeParent(SceneNode* nodeToMove, SceneNode* newParent);
        // Suche einen Node anhand seiner ID im Teilbaum (inkl. this)
        SceneNode* findByID(uint32_t searchID)
        {
            if (id == searchID) return this;
            for (auto& child : children)
                if (auto* found = child->findByID(searchID))
                    return found;
            return nullptr;
        }

        // Rekursives Update
        void update(float deltaTime, const glm::mat4& parentGlobalTransform);
        void cullAndSubmit(gfx::Renderer* renderer) const;

        void move(glm::vec3 delta);
        void scale(glm::vec3 delta);

        void setSceneObject(std::unique_ptr<obj::SceneObject> newObj);
        [[nodiscard]] obj::SceneObject* getSceneObject() const { return object.get(); }

        // --- Identität ---
        const uint32_t id; // Eindeutige, unveränderliche ID (ab 1)
        std::string name;

        // --- Hierarchie ---
        SceneNode* parent = nullptr;
        std::vector<std::unique_ptr<SceneNode>> children;

        // --- Transform ---
        Transform transform;

        bool isDirty = true;

        // --- Editor Flags ---
        bool isVisible = true;
        bool isUiOpen = true;

        [[nodiscard]] glm::mat4 getGlobalTransformCopy() const {return m_globalTransform;}
        [[nodiscard]] const glm::mat4& getGlobalTransform() const {return m_globalTransform;}

        // --- Objekt ---
        std::unique_ptr<obj::SceneObject> object;

    private:
        // Atomarer Zähler: startet bei 1, 0 = kInvalidNodeID
        static inline std::atomic<uint32_t> s_nextID{1};
        glm::mat4 m_globalTransform = glm::mat4(1.0f);
    };
} // namespace grc::scene

#endif // GI_RADIANCECASCADE_SCENENODE_H
