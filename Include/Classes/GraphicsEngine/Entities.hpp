#pragma once
// --{ Includes }--
#include <vector>
#include <optional>
#include <functional>
#include <limits>
#include <stack>

using std::vector, std::optional, std::function, std::stack;

// --[ Classes ]--
#include "Classes/GraphicsEngine/VertexArrayObject.hpp"
#include "Classes/GraphicsEngine/VertexBufferObject.hpp"
#include "Classes/GraphicsEngine/ElementArrayBufferObject.hpp"
#include "Classes/GraphicsEngine/TextureClass.hpp"
#include "Classes/GraphicsEngine/ShaderClass.hpp"
#include "Classes/Vectors.hpp"

// --[ Math Includes ]--
#include "C:/glm/gtc/type_ptr.hpp"
#include "C:/glm/glm.hpp"
#include "Math.hpp"

static void ResizeComponents(int Id);
static int CreateEntityComponents(Shader& ShaderProgram, vector<BaseVector>& Vertices, optional<vector<GLuint>>& Indices);
int CreateEntity(Shader& ShaderProgram, vector<BaseVector> Vertices = {}, optional<vector<GLuint>> Indices = std::nullopt);
void RenderEntity(GLuint DrawType, int Entity);
void SetDefaultUniforms(int Entity);
void SetUniform(int Entity, const char *Name, function<void(GLint)> Setter);
void GetEntitySize(glm::vec2 WindowSize, int Entity);
void Generate(int Entity);
void DeleteEntity(int Entity);

// --{ Entities }--
vector<int> Entities;
stack<int> FreeIds;

// --{ Components }--
vector<double> Scales{}; 
vector<double> ZIndexes{};

vector<glm::vec4> Colors{};
vector<glm::vec3> Positions{};
vector<glm::vec2> PositionScales{};
vector<glm::vec2> AnchorPoints{};
vector<glm::vec2> Sizes{};

vector<vector<BaseVector>> VerticesComponents{};
vector<optional<vector<GLuint>>> IndicesComponents{};
vector<vector<Uniform>> UniformIdsComponents{};

vector<VertexArrayObject> VAOS;
vector<VertexBufferObject> VBOS;
vector<ElementArrayBufferObject> EBOS;
vector<Shader*> ShaderPrograms;

static vector<double> Rotations;
static vector<glm::mat2> RotationMatrices;

static void ResizeComponents(int Id) {
    Scales.resize(Id + 1);
    ZIndexes.resize(Id + 1);
    
    Colors.resize(Id + 1);
    Positions.resize(Id + 1);
    PositionScales.resize(Id + 1);
    AnchorPoints.resize(Id + 1);
    Sizes.resize(Id + 1);
    
    VerticesComponents.resize(Id + 1);
    IndicesComponents.resize(Id + 1);
    UniformIdsComponents.resize(Id + 1);
    
    VAOS.resize(Id + 1);
    VBOS.resize(Id + 1);
    EBOS.resize(Id + 1);
    ShaderPrograms.resize(Id + 1);
    
    Rotations.resize(Id + 1);
    RotationMatrices.resize(Id + 1);
}
static int CreateEntityComponents(Shader& ShaderProgram, vector<BaseVector>& Vertices, optional<vector<GLuint>>& Indices) {
    int Id = FreeIds.empty() ? Entities.size(): FreeIds.top() ;
    if (FreeIds.empty()) { Entities.push_back(Id); }
    else { FreeIds.pop(); Entities[Id] = Id; }
    ResizeComponents(Id);
    
    Scales[Id]   = 1.0;
    ZIndexes[Id] = 0.0;
    
    Colors[Id]         = {1, 1, 1, 1};
    Positions[Id]      = {0, 0, 0};
    PositionScales[Id] = {0, 0};
    AnchorPoints[Id]   = {0.5f, 0.5f};
    Sizes[Id]          = {};
    
    IndicesComponents[Id]    = Indices;
    VerticesComponents[Id]   = Vertices;
    UniformIdsComponents[Id] = {};
    
    VAOS[Id] = VertexArrayObject();
    VBOS[Id] = VertexBufferObject();
    EBOS[Id] = ElementArrayBufferObject();
    ShaderPrograms[Id] = &ShaderProgram;
    
    Rotations[Id] = 0.0;
    RotationMatrices[Id] = MathUtils::RotationMatrix(0.0);
    
    return Id;
}
int CreateEntity(Shader& ShaderProgram, vector<BaseVector> Vertices, optional<vector<GLuint>> Indices) {
    int Entity = CreateEntityComponents(ShaderProgram, Vertices, Indices);
    VertexBufferObject* VBO = &VBOS[Entity];
    ElementArrayBufferObject* EBO = &EBOS[Entity];
    vector<float> FlatData;
    
    for (auto &Vertex : Vertices) {
        auto Unpacked = Vertex.Unpack();
        FlatData.insert(FlatData.end(), Unpacked.begin(), Unpacked.end());
    }
    
    (*VBO).Create(FlatData.data(), FlatData.size() * sizeof(float));
    if (Indices.has_value()) (*EBO).Create(Indices.value().data(), Indices.value().size() * sizeof(GLuint));
    return Entity;
}
void RenderEntity(GLuint DrawType, int Entity) {
    Shader* ShaderProgram             = ShaderPrograms[Entity];
    vector<BaseVector>* Vertices      = &VerticesComponents[Entity];
    optional<vector<GLuint>>* Indices = &IndicesComponents[Entity];
    vector<Uniform>* UniformIds       = &UniformIdsComponents[Entity];
    VertexArrayObject* VAO            = &VAOS[Entity];
    VertexBufferObject* VBO           = &VBOS[Entity];
    ElementArrayBufferObject* EBO     = &EBOS[Entity];
    
    (*ShaderProgram).Activate();
    (*VAO).Bind();
    (*VBO).Bind();
    if ((*EBO).ID) (*EBO).Bind();
    
    for (auto& Uniform : *UniformIds) Uniform.Set();
    
    if (Indices->has_value()) glDrawElements(DrawType, static_cast<GLsizei>(Indices->value().size()), GL_UNSIGNED_INT, nullptr);
    else glDrawArrays(DrawType, 0, static_cast<GLsizei>(Vertices->size()));
    
    (*VAO).Unbind();
};
void SetDefaultUniforms(int Entity) {
    SetUniform(Entity, "Position"     , [Entity](GLint location){ glUniform3f(location, Positions[Entity][0], Positions[Entity][1], Positions[Entity][2]); });
    SetUniform(Entity, "PositionScale", [Entity](GLint location){ glUniform2f(location, PositionScales[Entity][0], PositionScales[Entity][1]); });
    SetUniform(Entity, "Scale"        , [Entity](GLint location){ glUniform1f(location, Scales[Entity]); });
    SetUniform(Entity, "Rotation"     , [Entity](GLint location){ glUniformMatrix2fv(location, 1, GL_FALSE, glm::value_ptr(RotationMatrices[Entity])); });
    SetUniform(Entity, "Anchor"       , [Entity](GLint location){ glUniform2f(location, AnchorPoints[Entity][0], AnchorPoints[Entity][1]); });
    SetUniform(Entity, "Size"         , [Entity](GLint location){ glUniform2f(location, Sizes[Entity][0], Sizes[Entity][1]); });
    SetUniform(Entity, "Color"        , [Entity](GLint location){ glUniform4f(location, Colors[Entity][0], Colors[Entity][1], Colors[Entity][2], Colors[Entity][3]); });
};
void SetUniform(int Entity, const char *Name, function<void(GLint)> Setter) {
    Shader* ShaderProgram       = ShaderPrograms[Entity];
    vector<Uniform>* UniformIds = &UniformIdsComponents[Entity];
    
    GLint UniformId = glGetUniformLocation((*ShaderProgram).ShaderProgram, Name);
    (*UniformIds).emplace_back(UniformId, Setter);
};
void GetEntitySize(glm::vec2 WindowSize, int Entity) {
    glm::vec2* Size              = &Sizes[Entity];
    vector<BaseVector>* Vertices = &VerticesComponents[Entity];
    
    glm::vec2 MinBound( std::numeric_limits<float>::max());
    glm::vec2 MaxBound(-std::numeric_limits<float>::max());
    
    for (const auto& Vertex : *Vertices) {
        glm::vec2 Position = glm::vec2(Vertex.Position.x, Vertex.Position.y) + Vertex.PositionScale * WindowSize;
        MinBound = glm::min(MinBound, Position);
        MaxBound = glm::max(MaxBound, Position);
    }
    *Size = MaxBound - MinBound;
};
void Generate(int Entity) {
    VertexArrayObject* VAO        = &VAOS[Entity];
    VertexBufferObject* VBO       = &VBOS[Entity];
    ElementArrayBufferObject* EBO = &EBOS[Entity];
    
    (*VAO).Bind();
    (*VBO).Bind();
    if ((*EBO).ID) (*EBO).Bind();
    
    int Stride = 9 * 4;
    (*VAO).LinkAttrib(*VBO, 0, 3, GL_FLOAT, Stride, (void*)0);
    (*VAO).LinkAttrib(*VBO, 1, 2, GL_FLOAT, Stride, (void*)(3 * 4));
    (*VAO).LinkAttrib(*VBO, 2, 4, GL_FLOAT, Stride, (void*)(5 * 4));
    
    (*VAO).Unbind();
};
double Rotation(int Entity) {
    return Rotations[Entity];
}
void Rotation(double Value, int Entity) {
    double* Rotation = &Rotations[Entity];
    if (Value == *Rotation) return;
    glm::mat2* RotationMatrix = &RotationMatrices[Entity];
    
    *Rotation = Value;
    *RotationMatrix = MathUtils::RotationMatrix(Value);
}
void DeleteEntity(int Entity) {
    VAOS[Entity].Delete();
    VBOS[Entity].Delete();
    EBOS[Entity].Delete();
    ShaderPrograms[Entity]->Delete();
    FreeIds.push(Entity);
}