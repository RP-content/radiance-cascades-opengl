//
// SceneNode.cpp
//

#include "SceneNode.h"

#include <algorithm>

namespace grc::scene
{
    void SceneNode::update(float deltaTime, const glm::mat4& parentGlobalTransform)
    {
        if (object) object->update(deltaTime);

        if (isDirty) m_globalTransform = parentGlobalTransform * transform.getLocalMatrix();

        for (auto& child : children)
        {
            if (isDirty) child->isDirty = true;
            child->update(deltaTime, m_globalTransform);
        }
        isDirty = false;
    }

    void SceneNode::cullAndSubmit(gfx::Renderer* renderer) const
    {
        if (object && isVisible)
            object->cullAndSubmit(renderer, m_globalTransform);

        for (auto& child : children)
            child->cullAndSubmit(renderer);
    }

    void SceneNode::move(glm::vec3 delta)
    {
        transform.position += delta;
        isDirty = true;
    }

    void SceneNode::scale(glm::vec3 delta)
    {
        transform.scale += delta;
        isDirty = true;
    }

    void SceneNode::setSceneObject(std::unique_ptr<obj::SceneObject> newObj)
    {
        object = std::move(newObj);
        if (object) object->ownerNode = this;
    }

    void SceneNode::addChild(std::unique_ptr<SceneNode> child)
    {
        child->parent = this;
        children.push_back(std::move(child));
    }

    bool SceneNode::IsDescendant(SceneNode* node, SceneNode* candidate)
    {
        if (!node || !candidate) return false;

        for (const auto& child : node->children)
        {
            SceneNode* ptr = child.get();
            if (ptr == candidate) return true;
            if (IsDescendant(ptr, candidate)) return true;
        }
        return false;
    }

    // ---------- file-local helper ----------
    static std::unique_ptr<SceneNode> extractChild(SceneNode* node)
    {
        SceneNode* parent = node->parent;
        if (!parent) return nullptr;

        auto& siblings = parent->children;
        auto it = std::find_if(siblings.begin(), siblings.end(),
                               [&](const std::unique_ptr<SceneNode>& ptr) { return ptr.get() == node; });

        if (it == siblings.end()) return nullptr;

        std::unique_ptr<SceneNode> result = std::move(*it);
        siblings.erase(it);
        node->parent = nullptr;
        return result;
    }

    void SceneNode::ChangeParent(SceneNode* nodeToMove, SceneNode* newParent)
    {
        if (!nodeToMove || !newParent) return;
        if (nodeToMove == newParent) return;

        // Zyklen verhindern
        for (SceneNode* p = newParent; p; p = p->parent)
            if (p == nodeToMove) return;

        auto owned = extractChild(nodeToMove);
        if (!owned) return;
        newParent->addChild(std::move(owned));
    }
} // namespace grc::scene
