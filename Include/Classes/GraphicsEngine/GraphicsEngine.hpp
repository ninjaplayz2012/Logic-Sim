#pragma once
#include <vector>
#include <memory>
#include <stack>
using std::vector, std::stack, std::unique_ptr;

#include "Classes/GraphicsEngine/Entities.hpp"

#ifndef GRAPHICS_ENGINE_CLASS_HPP
#define GRAPHICS_ENGINE_CLASS_HPP

class GraphicsEngine {
    public:
        vector<int> Entities{};
        stack<int> FreeIds{};
        
        int AddEntity(int Entity) {
            const int Id = FreeIds.empty() ? Entities.size() : FreeIds.top();
            
            if (FreeIds.empty()) {
                Entities.push_back(Entity);
            } else {
                FreeIds.pop();
                Entities[Id] = Entity;
            }
            
            return Id;
        }
        
        void RemoveEntity(int Id) {
            DeleteEntity(Entities[Id]);
            Entities.erase(Entities.begin() + Id);
            FreeIds.push(Id);
        }
        
        void Render(GLuint DrawType) {
            for (auto &Entity : Entities) {
                RenderEntity(DrawType, Entity);
            }
        }
        
        GraphicsEngine() = default;
        ~GraphicsEngine() = default;
    private:
        
};

#endif