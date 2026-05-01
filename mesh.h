#pragma once

#include <QVector>
#include <QVector2D>
#include <QVector3D>
#include <QString>
#include <QImage>
#include <QOpenGLFunctions_3_3_Core>
#include <QOpenGLShaderProgram>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

// =====================
// Vertex
// =====================
struct Vertex
{
    QVector3D position;
    QVector3D normal;
    QVector2D uv;
    QVector3D tangent;
};


// =====================
// Texture
// =====================
struct TextureData
{
    GLuint id = 0;
    QString path;

    bool isValid() const { return id != 0; }
};

// =====================
// Material
// =====================
struct Material
{
    TextureData albedo;
    TextureData normal;
    TextureData normalMap;       // Alternative name for normal
    TextureData roughness;
    TextureData roughnessMap;    // Alternative name for roughness
    TextureData metallic;
    TextureData aoMap;           // Ambient Occlusion map

    TextureData thickness;
    TextureData sssMask;
    TextureData transmission;

    bool hasNormal = false;
    bool hasThickness = false;
    bool hasMask = false;
    bool hasTransmission = false;
    bool hasAO = false;          // Flag for AO availability
};

// =====================
// Mesh
// =====================
class Mesh
{
public:
    Mesh() = default;

    // Load model (multiple meshes)
    // maxMeshes = -1 means load all, maxMeshes = 1 means load only first mesh
    static bool loadFromAssimp(const QString& path, QVector<Mesh>& outMeshes, int maxMeshes = -1);
    static TextureData loadTexture(const QString& path, QOpenGLFunctions_3_3_Core* gl);

    void upload(QOpenGLFunctions_3_3_Core* gl);
    void draw(QOpenGLFunctions_3_3_Core* gl, QOpenGLShaderProgram& shader) const;

    int vertexCount() const { return m_vertices.size(); }

    Material& material() { return m_material; }

private:
    static Mesh buildFromAssimp(const aiMesh* mesh);

private:
    QVector<Vertex> m_vertices;

    GLuint m_vao = 0;
    GLuint m_vbo = 0;

    Material m_material;
};