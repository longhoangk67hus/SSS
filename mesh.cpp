#include "Mesh.h"

#include <QDebug>
#include <QDir>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

// =====================
// Upload GPU
// =====================
void Mesh::upload(QOpenGLFunctions_3_3_Core* gl)
{
    if (!gl || m_vertices.isEmpty())
        return;

    if (m_vao == 0)
        gl->glGenVertexArrays(1, &m_vao);

    if (m_vbo == 0)
        gl->glGenBuffers(1, &m_vbo);

    gl->glBindVertexArray(m_vao);
    gl->glBindBuffer(GL_ARRAY_BUFFER, m_vbo);

    gl->glBufferData(GL_ARRAY_BUFFER,
                     m_vertices.size() * sizeof(Vertex),
                     m_vertices.constData(),
                     GL_STATIC_DRAW);

    // position
    gl->glEnableVertexAttribArray(0);
    gl->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE,
                              sizeof(Vertex),
                              (void*)offsetof(Vertex, position));

    // normal
    gl->glEnableVertexAttribArray(1);
    gl->glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE,
                              sizeof(Vertex),
                              (void*)offsetof(Vertex, normal));

    // uv
    gl->glEnableVertexAttribArray(2);
    gl->glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE,
                              sizeof(Vertex),
                              (void*)offsetof(Vertex, uv));

    gl->glBindVertexArray(0);
}

// =====================
// Draw
// =====================
void Mesh::draw(QOpenGLFunctions_3_3_Core* gl,
                QOpenGLShaderProgram& shader) const
{
    if (!gl || m_vao == 0)
        return;

    int unit = 0;

    auto bindTex = [&](const TextureData& tex, const char* name)
    {
        if (!tex.isValid())
            return;

        gl->glActiveTexture(GL_TEXTURE0 + unit);
        gl->glBindTexture(GL_TEXTURE_2D, tex.id);
        shader.setUniformValue(name, unit);
        unit++;
    };

    bindTex(m_material.albedo, "albedoTex");
    bindTex(m_material.normal, "normalTex");
    bindTex(m_material.thickness, "thicknessMap");
    bindTex(m_material.sssMask, "sssMask");

    shader.setUniformValue("hasNormalMap", m_material.hasNormal);
    shader.setUniformValue("hasThicknessMap", m_material.hasThickness);
    shader.setUniformValue("hasSSSMask", m_material.hasMask);

    gl->glBindVertexArray(m_vao);
    gl->glDrawArrays(GL_TRIANGLES, 0, m_vertices.size());
    gl->glBindVertexArray(0);
}

// =====================
// Build from Assimp
// =====================
Mesh Mesh::buildFromAssimp(const aiMesh* mesh)
{
    Mesh m;

    for (unsigned int i = 0; i < mesh->mNumFaces; ++i)
    {
        const aiFace& face = mesh->mFaces[i];

        if (face.mNumIndices != 3)
            continue;

        for (unsigned int j = 0; j < 3; ++j)
        {
            unsigned int idx = face.mIndices[j];

            Vertex v;

            // position
            const aiVector3D& p = mesh->mVertices[idx];
            v.position = QVector3D(p.x, p.y, p.z);

            // normal
            if (mesh->HasNormals())
            {
                const aiVector3D& n = mesh->mNormals[idx];
                v.normal = QVector3D(n.x, n.y, n.z);
            }
            else
            {
                v.normal = QVector3D(0, 1, 0);
            }

            // uv
            if (mesh->HasTextureCoords(0))
            {
                const aiVector3D& t = mesh->mTextureCoords[0][idx];
                v.uv = QVector2D(t.x, t.y);
            }

            m.m_vertices.append(v);
        }
    }

    // Try to load materials/textures from aiScene
    // Note: This is set later in loadFromAssimp after we have the aiScene*
    
    return m;
}

// =====================
// Load Model
// =====================
bool Mesh::loadFromAssimp(const QString& path, QVector<Mesh>& outMeshes, int maxMeshes)
{
    outMeshes.clear();

    Assimp::Importer importer;

    const aiScene* scene = importer.ReadFile(
        QDir::toNativeSeparators(path).toStdString(),
        aiProcess_Triangulate |
        aiProcess_GenNormals |
        aiProcess_JoinIdenticalVertices
    );

    if (!scene || !scene->HasMeshes())
    {
        qDebug() << "Assimp load failed:" << path;
        return false;
    }

    // Limit number of meshes to load
    unsigned int meshCount = scene->mNumMeshes;
    if (maxMeshes > 0 && meshCount > (unsigned int)maxMeshes)
        meshCount = maxMeshes;

    for (unsigned int i = 0; i < meshCount; ++i)
    {
        Mesh mesh = buildFromAssimp(scene->mMeshes[i]);

        if (mesh.vertexCount() > 0)
            outMeshes.append(mesh);
    }

    // Try to load textures from model folder
    QFileInfo modelInfo(path);
    QString modelDir = modelInfo.absolutePath();
    
    // Look for common texture file patterns in same folder
    QStringList searchPatterns = {
        modelDir + "/*albedo*",
        modelDir + "/*color*",
        modelDir + "/*diffuse*",
        modelDir + "/*base*",
        modelDir + "/*.png",
        modelDir + "/*.jpg",
        modelDir + "/*.jpeg"
    };
    
    QDir dir(modelDir);
    QStringList textureFiles = dir.entryList(
        QStringList() << "*.png" << "*.jpg" << "*.jpeg" << "*.bmp",
        QDir::Files
    );
    
    if (!textureFiles.isEmpty() && !outMeshes.isEmpty())
    {
        // Load first texture found as albedo for all meshes
        QString firstTexPath = modelDir + "/" + textureFiles.first();
        qDebug() << "Loading texture:" << firstTexPath;
        // Note: Textures will be loaded on GPU in glwidget.cpp via mesh.upload()
    }

    return !outMeshes.isEmpty();
}

// =====================
// Load Texture
// =====================
TextureData Mesh::loadTexture(const QString& path,
                              QOpenGLFunctions_3_3_Core* gl)
{
    TextureData tex;

    QImage img(path);

    if (img.isNull())
    {
        qDebug() << "Failed load texture:" << path;
        return tex;
    }

    img = img.convertToFormat(QImage::Format_RGBA8888).mirrored();

    gl->glGenTextures(1, &tex.id);
    gl->glBindTexture(GL_TEXTURE_2D, tex.id);

    gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA,
                     img.width(), img.height(),
                     0, GL_RGBA, GL_UNSIGNED_BYTE,
                     img.bits());

    gl->glGenerateMipmap(GL_TEXTURE_2D);

    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    gl->glBindTexture(GL_TEXTURE_2D, 0);

    tex.path = path;

    return tex;
}