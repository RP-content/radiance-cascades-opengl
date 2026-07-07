//
// SceneGraphWindow.h
//

#ifndef GI_RADIANCECASCADE_SCENEGRAPHWINDOW_H
#define GI_RADIANCECASCADE_SCENEGRAPHWINDOW_H

#include "scene/SceneNode.h"

namespace grc::ui
{
    class SceneGraphWindow
    {
    public:
        scene::SceneNode* root = nullptr;

        // Synchronisiert m_detailsNode anhand des EditorState aus dem CoreService.
        // Aufruf einmal pro Frame, z.B. am Ende von RenderViewport().
        void syncDetailsNode();

        void RenderSceneGraphNode(scene::SceneNode* node, int depth);
        void RenderHierarchyWindow();
        void RenderDetailsWindow();

    private:
        scene::SceneNode* m_detailsNode = nullptr;

        void renderNodeIcon(scene::SceneNode* node);
    };

} // namespace grc::ui

#endif // GI_RADIANCECASCADE_SCENEGRAPHWINDOW_H
