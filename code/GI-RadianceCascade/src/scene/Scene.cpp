//
// Created by rober on 04.02.2026.
//

#include "Scene.h"

#include "SceneNode.h"
#include "obj/Camera.h"


namespace grc::scene
{
    Scene::Scene(std::string name): m_name(std::move(name))
    {
        core::Logger::log(core::LogLevel::Debug,std::format("Creating Scene: {}",m_name));

        m_root = std::make_unique<SceneNode>(m_name);
        auto camera = std::make_unique<SceneNode>("Camera");
        camera->move(glm::vec3(0.0f, 0.0f, 5.0f));
        camera->setSceneObject(std::make_unique<obj::Camera>());

        // Erst zur Scene hinzufügen
        SceneNode* cameraPtr = camera.get(); // Pointer sichern BEVOR move
        getRoot()->addChild(std::move(camera));

        // DANN registrieren (jetzt ist die Node sicher im Tree)
        addCamera(cameraPtr);

    }

    void Scene::update(float deltaTime)
    {
        if (!m_sdfBuilder.isInitialized()) {m_sdfBuilder.initialize();}
        m_root->update(deltaTime, glm::mat4(1.0f));
        m_sdfBuilder.syncDirtyNodes();
    }

    void Scene::cullAndSubmit(gfx::Renderer* renderer) const
    {
        m_root->cullAndSubmit(renderer);
    }

    void Scene::addCamera(SceneNode* cameraNode)
    {
        if (!cameraNode || !cameraNode->object) return;

        auto* camera = dynamic_cast<obj::Camera*>(cameraNode->object.get());
        if (camera) {
            m_cameras.push_back(cameraNode);
            if (!m_activeCamera) {
                m_activeCamera = cameraNode;
            }
        }
    }

    void Scene::removeCamera(SceneNode* cameraNode)
    {
        auto it = std::find(m_cameras.begin(), m_cameras.end(), cameraNode);
        if (it != m_cameras.end()) {
            m_cameras.erase(it);
            if (m_activeCamera == cameraNode) {
                m_activeCamera = m_cameras.empty() ? nullptr : m_cameras[0];
            }
        }
    }

    void Scene::setActiveCamera(SceneNode* cameraNode)
    {
        auto it = std::find(m_cameras.begin(), m_cameras.end(), cameraNode);
        if (it != m_cameras.end()) {
            m_activeCamera = cameraNode;
        }
    }

    obj::Camera* Scene::getActiveCamera() const
    {
        if (!m_activeCamera || !m_activeCamera->object) return nullptr;
        return dynamic_cast<obj::Camera*>(m_activeCamera->object.get());
    }
} // scene
// grc
