#pragma once

#include <QVector2D>
#include <QVector3D>
#include <QString>
#include <QImage>

#include <QOpenGLFunctions_3_3_Core>

#include <assimp/Importer.hpp>
#include <assimp/mesh.h>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

// Texture data holder
struct TextureData {
    GLuint id = 0;
    QString path;
    QImage image;

    bool isValid() const { return id != 0; }
};

class Mesh
{
public:
    // Assimp loader (can load multiple meshes from one file)
    static bool loadFromAssimp(const QString &filePath, QVector<Mesh> &outMeshes);

    // Helper to convert aiMesh to Mesh (called internally by loadFromAssimp)
    static Mesh buildMeshFromAssimp(const aiMesh *ai);

    void upload(QOpenGLFunctions_3_3_Core *gl);
    void draw(QOpenGLFunctions_3_3_Core *gl) const;
    bool isReady() const { return m_vertexCount > 0 && m_vao != 0; }
    int vertexCount() const { return m_vertexCount; }

    // Texture getters
    const TextureData &diffuseTexture() const { return m_diffuseTexture; }
    const TextureData &normalTexture() const { return m_normalTexture; }
    const TextureData &roughnessTexture() const { return m_roughnessTexture; }
    const TextureData &metallicTexture() const { return m_metallicTexture; }

    // Texture setters
    void setDiffuseTexture(const TextureData &tex) { m_diffuseTexture = tex; }
    void setNormalTexture(const TextureData &tex) { m_normalTexture = tex; }
    void setRoughnessTexture(const TextureData &tex) { m_roughnessTexture = tex; }
    void setMetallicTexture(const TextureData &tex) { m_metallicTexture = tex; }

private:
    struct Vertex {
        QVector3D position;
        QVector3D normal;
        QVector2D uv;
    };

    QVector<Vertex> m_vertices;
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    int m_vertexCount = 0;

    // PBR textures
    TextureData m_diffuseTexture;
    TextureData m_normalTexture;
    TextureData m_roughnessTexture;
    TextureData m_metallicTexture;

    friend class MeshLoader;
};
