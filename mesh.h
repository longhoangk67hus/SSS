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
    void buildMeshFromAssimp(const aiMesh *ai);

    void upload(QOpenGLFunctions_3_3_Core *gl);
    void draw(QOpenGLFunctions_3_3_Core *gl);
    int vertexCount() const;

private:
    QVector<QVector3D> m_vertices;
    QVector<QVector3D> m_normals;
    QVector<QVector2D> m_texCoords;
    QVector<GLuint> m_indices;
    
    GLuint m_vao = 0;
    GLuint m_vbo = 0;
    GLuint m_ebo = 0;
    int m_vertexCount = 0;
};

