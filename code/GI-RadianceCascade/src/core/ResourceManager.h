//
// Created by rober on 12.02.2026.
//

#ifndef GI_RADIANCECASCADE_RESOURCEMANAGER_H
#define GI_RADIANCECASCADE_RESOURCEMANAGER_H
#include <algorithm>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>


namespace grc::gfx
{
    // ResourceManager.h
    template <typename T>
    class ResourceManager
    {
    public:
        uint32_t add(const std::string& name, T&& resource)
        {
            uint32_t id = m_nextID++;
            m_resources.emplace(id, std::move(resource));
            m_nameToID[name] = id;
            m_names.push_back(name);
            return id;
        }

        T* get(uint32_t id)
        {
            auto it = m_resources.find(id);
            return (it != m_resources.end()) ? &it->second : nullptr;
        }

        T* get(const std::string& name)
        {
            auto it = m_nameToID.find(name);
            return (it != m_nameToID.end()) ? get(it->second) : nullptr;
        }

        uint32_t getID(const std::string& name)
        {
            const auto it = m_nameToID.find(name);
            return (it != m_nameToID.end()) ? it->second : 0;
        }

        void remove(uint32_t id)
        {
            auto it = m_resources.find(id);
            if (it == m_resources.end())
                return;

            // Name finden und entfernen
            std::string nameToRemove;
            for (const auto& [name, resourceId] : m_nameToID)
            {
                if (resourceId == id)
                {
                    nameToRemove = name;
                    break;
                }
            }

            if (!nameToRemove.empty())
            {
                m_nameToID.erase(nameToRemove);
                auto nameIt = std::find(m_names.begin(), m_names.end(), nameToRemove);
                if (nameIt != m_names.end())
                    m_names.erase(nameIt);
            }

            m_resources.erase(it);
        }

        void remove(const std::string& name)
        {
            auto it = m_nameToID.find(name);
            if (it != m_nameToID.end())
                remove(it->second);
        }

        const std::vector<std::string>& getAllNames() const
        {
            return m_names;
        }

        bool exists(uint32_t id) const
        {
            return m_resources.find(id) != m_resources.end();
        }

        bool exists(const std::string& name) const
        {
            return m_nameToID.find(name) != m_nameToID.end();
        }

    private:
        std::unordered_map<uint32_t, T> m_resources;
        std::unordered_map<std::string, uint32_t> m_nameToID;
        std::vector<std::string> m_names;
        uint32_t m_nextID = 1;
    };
} // grc::gfx


#endif //GI_RADIANCECASCADE_RESOURCEMANAGER_H
