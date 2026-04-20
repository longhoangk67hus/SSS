#include "mesh.h"
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <iostream>

bool Mesh::loadFromAssimp(const QString &filePath, QVector<Mesh> &meshes) {
    Assimp::Importer importer;
    const aiScene *scene = importer.ReadFile(
        filePath.toStdString(),
        aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_CalcTangentSpace
    );
    
    if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode) {
        std::cerr << "Assimp Error: " << importer.GetErrorString() << "\n";
        return false;
    }
    
    meshes.clear();
    for (unsigned int i = 0; i < scene->mNumMeshes; ++i) {
        Mesh mesh;
        mesh.buildMeshFromAssimp(scene->mMeshes[i]);
        meshes.push_back(mesh);
    }
    return true;
}

void Mesh::buildMeshFromAssimp(const aiMesh *aiMesh) {
    if (!aiMesh) return;
    m_vertices.clear();
    m_normals.clear();
    m_texCoords.clear();
    m_indices.clear();
    
    for (unsigned int i = 0; i < aiMesh->mNumVertices; ++i) {
        m_vertices.push_back(QVector3D(aiMesh->mVertices[i].x, aiMesh->mVertices[i].y, aiMesh->mVertices[i].z));
        m_normals.push_back(aiMesh->HasNormals() ? QVector3D(aiMesh->mNormals[i].x, aiMesh->mNormals[i].y, aiMesh->mNormals[i].z) : QVector3D(0, 1, 0));
        m_texCoords.push_back(aiMesh->HasTextureCoords(0) ? QVector2D(aiMesh->mTextureCoords[0][i].x, aiMesh->mTextureCoords[0][i].y) : QVector2D(0, 0));
    }
    for (unsigned int i = 0; i < aiMesh->mNumFaces; ++i) {
        aiFace &face = aiMesh->mFaces[i];
        for (unsigned int j = 0; j < face.mNumIndices; ++j) m_indices.push_back(face.mIndices[j]);
    }
}

void Mesh::upload(QOpenGLFunctions_3_3_Core *gl) {
    if (m_vertices.isEmpty()) return;
    gl->glGenVertexArrays(1, &m_vao);
    gl->glGenBuffers(1, &m_vbo);
    gl->glGenBuffers(1, &m_ebo);
    gl->glBindVertexArray(m_vao);
    gl->glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    size_t totalSize = m_vertices.size() * sizeof(QVector3D) + m_normals.size() * sizeof(QVector3D) + m_texCoords.size() * sizeof(QVector2D);
    gl->glBufferData(GL_ARRAY_BUFFER, totalSize, nullptr, GL_STATIC_DRAW);
    
    size_t offset = 0;
    gl->glBufferSubData(GL_ARRAY_BUFFER, offset, m_vertices.size() * sizeof(QVector3D), m_vertices.constData());
    offset += m_vertices.size() * sizeof(QVector3D);
    gl->glBufferSubData(GL_ARRAY_BUFFER, offset, m_normals.size() * sizeof(QVector3D), m_normals.constData());
    offset += m_normals.size() * sizeof(QVector3D);
    gl->glBufferSubData(GL_ARRAY_BUFFER, offset, m_texCoords.size() * sizeof(QVector2D), m_texCoords.constData());
    
    gl->glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    gl->glBufferData(GL_ELEMENT_ARRAY_BUFFER, m_indices.size() * sizeof(GLuint), m_indices.constData(), GL_STATIC_DRAW);
    
    gl->glEnableVertexAttribArray(0);
    gl->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(QVector3D), 0);
    offset = m_vertices.size() * sizeof(QVector3D);
    gl->glEnableVertexAttribArray(1);
    gl->glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(QVector3D), (void*)offset);
    offset += m_normals.size() * sizeof(QVector3D);
    gl->glEnableVertexAttribArray(2);
    gl->glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(QVector2D), (void*)offset);
    gl->glBindVertexArray(0);
    m_vertexCount = m_indices.size();
}

void Mesh::draw(QOpenGLFunctions_3_3_Core *gl) {
    if (m_vao == 0 || m_vertexCount == 0) return;
    gl->glBindVertexArray(m_vao);
    gl->glDrawElements(GL_TRIANGLES, m_vertexCount, GL_UNSIGNED_INT, 0);
    gl->glBindVertexArray(0);
}

int Mesh::vertexCount() const {
    return m_vertexCount;
}
