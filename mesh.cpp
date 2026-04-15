#include "mesh.h"

#include <QFile>
#include <QTextStream>
#include <QStringList>
#include <QDebug>
#include <QDir>
#include <QFileInfo>
#include <QImage>

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>

void Mesh::upload(QOpenGLFunctions_3_3_Core *gl)
{
    if (!gl || m_vertices.isEmpty()) {
        qWarning() << "Mesh::upload - invalid GL or empty vertices";
        return;
    }

    qDebug() << "Mesh::upload - uploading" << m_vertices.size() << "vertices";

    if (m_vao == 0)
        gl->glGenVertexArrays(1, &m_vao);
    if (m_vbo == 0)
        gl->glGenBuffers(1, &m_vbo);

    gl->glBindVertexArray(m_vao);
    gl->glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    gl->glBufferData(GL_ARRAY_BUFFER, m_vertices.size() * sizeof(Vertex), m_vertices.constData(), GL_STATIC_DRAW);

    gl->glEnableVertexAttribArray(0);
    gl->glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, position)));
    gl->glEnableVertexAttribArray(1);
    gl->glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, normal)));
    gl->glEnableVertexAttribArray(2);
    gl->glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, uv)));

    gl->glBindVertexArray(0);
    qDebug() << "Mesh::upload - complete, VAO =" << m_vao << "VBO =" << m_vbo;
}

void Mesh::draw(QOpenGLFunctions_3_3_Core *gl) const
{
    if (!gl || m_vao == 0 || m_vertexCount == 0) {
        if (!gl) qWarning() << "Mesh::draw - NULL GL pointer";
        if (m_vao == 0) qWarning() << "Mesh::draw - VAO not created";
        if (m_vertexCount == 0) qWarning() << "Mesh::draw - zero vertex count";
        return;
    }

    // Log to file for debugging
    QFile f("D:/Workspace/QT/sss/draw_log.txt");
    if (f.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&f);
        out << "DRAW: " << m_vertexCount << " vertices, VAO=" << m_vao << "\n";
        f.close();
    }

    // Bind textures
    if (m_diffuseTexture.isValid()) {
        gl->glActiveTexture(GL_TEXTURE0);
        gl->glBindTexture(GL_TEXTURE_2D, m_diffuseTexture.id);
    }
    if (m_normalTexture.isValid()) {
        gl->glActiveTexture(GL_TEXTURE1);
        gl->glBindTexture(GL_TEXTURE_2D, m_normalTexture.id);
    }
    if (m_roughnessTexture.isValid()) {
        gl->glActiveTexture(GL_TEXTURE2);
        gl->glBindTexture(GL_TEXTURE_2D, m_roughnessTexture.id);
    }
    if (m_metallicTexture.isValid()) {
        gl->glActiveTexture(GL_TEXTURE3);
        gl->glBindTexture(GL_TEXTURE_2D, m_metallicTexture.id);
    }

    gl->glBindVertexArray(m_vao);
    gl->glDrawArrays(GL_TRIANGLES, 0, m_vertexCount);
    gl->glBindVertexArray(0);

    // Unbind textures
    gl->glActiveTexture(GL_TEXTURE0);
    gl->glBindTexture(GL_TEXTURE_2D, 0);
}

// --- Assimp-based loader helper functions ---

// --- Static helper to build Mesh from aiMesh ---
Mesh Mesh::buildMeshFromAssimp(const aiMesh *ai)
{
    Mesh mesh;
    QVector<Vertex> vertices;
    vertices.reserve(ai->mNumFaces * 3);

    qDebug() << "buildMeshFromAssimp: processing mesh with" << ai->mNumFaces << "faces";

    QFile logFile("D:/Workspace/QT/sss/init_log.txt");
    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "buildMeshFromAssimp: mesh has " << ai->mNumFaces << " faces\n";
        out << "  Has normals: " << ai->HasNormals() << "\n";
        out << "  Has texture coords: " << ai->HasTextureCoords(0) << "\n";
        logFile.close();
    }

    int triangles = 0, skipped = 0;
    for (unsigned int i = 0; i < ai->mNumFaces; ++i) {
        const aiFace &face = ai->mFaces[i];
        if (face.mNumIndices != 3) {
            skipped++;
            continue;
        }
        triangles++;

        for (unsigned int j = 0; j < 3; ++j) {
            const unsigned int idx = face.mIndices[j];
            Vertex v;

            const aiVector3D &p = ai->mVertices[idx];
            v.position = QVector3D(p.x, p.y, p.z);

            if (ai->HasNormals()) {
                const aiVector3D &n = ai->mNormals[idx];
                v.normal = QVector3D(n.x, n.y, n.z);
            } else {
                v.normal = QVector3D(0.0f, 1.0f, 0.0f);
            }

            if (ai->HasTextureCoords(0)) {
                const aiVector3D &t = ai->mTextureCoords[0][idx];
                v.uv = QVector2D(t.x, t.y);  // Try without Y-flip to see if texture aligns correctly
            } else {
                v.uv = QVector2D();
            }

            vertices.append(v);
        }
    }

    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "buildMeshFromAssimp: triangles=" << triangles << " skipped=" << skipped << " total_vertices=" << vertices.size() << "\n";
        logFile.close();
    }

    if (vertices.isEmpty()) {
        qWarning() << "buildMeshFromAssimp: no vertices extracted";
        if (logFile.open(QIODevice::Append | QIODevice::Text)) {
            QTextStream out(&logFile);
            out << "buildMeshFromAssimp: FAILED - no vertices extracted!\n";
            logFile.close();
        }
        return mesh;
    }

    mesh.m_vertices = vertices;
    mesh.m_vertexCount = vertices.size();
    qDebug() << "buildMeshFromAssimp: created mesh with" << mesh.m_vertexCount << "vertices";
    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "buildMeshFromAssimp: SUCCESS - created mesh with " << mesh.m_vertexCount << " vertices, isReady()=" << mesh.isReady() << "\n";
        logFile.close();
    }
    return mesh;
}

// --- Static loader function (supports multiple meshes) ---
bool Mesh::loadFromAssimp(const QString &filePath, QVector<Mesh> &outMeshes)
{
    outMeshes.clear();

    // Log file checking
    QFile logFile("D:/Workspace/QT/sss/init_log.txt");
    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "Mesh::loadFromAssimp called with path: " << filePath << "\n";
        out << "File exists: " << QFileInfo::exists(filePath) << "\n";
        logFile.close();
    }

    // Convert to native path and then to std::string
    QString nativePath = QDir::toNativeSeparators(filePath);
    std::string stdPath = nativePath.toStdString();

    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "Native path: " << nativePath << "\n";
        out << "Calling Assimp::ReadFile...\n";
        logFile.close();
    }

    Assimp::Importer importer;
    const aiScene *scene = importer.ReadFile(
        stdPath,
        aiProcess_Triangulate | aiProcess_GenSmoothNormals |
            aiProcess_CalcTangentSpace | aiProcess_JoinIdenticalVertices);

    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "After Assimp::ReadFile - scene valid: " << (scene != nullptr) << "\n";
        if (scene) {
            out << "Scene has meshes: " << scene->HasMeshes() << "\n";
            if (scene->HasMeshes()) {
                out << "Number of meshes: " << scene->mNumMeshes << "\n";
            }
        }
        logFile.close();
    }

    if (!scene || !scene->HasMeshes()) {
        if (logFile.open(QIODevice::Append | QIODevice::Text)) {
            QTextStream out(&logFile);
            out << "Failed to load - scene null or no meshes\n";
            if (scene == nullptr) {
                out << "Assimp error: " << QString::fromStdString(importer.GetErrorString()) << "\n";
            }
            logFile.close();
        }
        qWarning() << "Assimp: Failed to load model" << filePath;
        return false;
    }

    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "Assimp: Successfully loaded " << scene->mNumMeshes << " meshes\n";
        logFile.close();
    }

    for (unsigned int i = 0; i < scene->mNumMeshes; ++i) {
        Mesh mesh = Mesh::buildMeshFromAssimp(scene->mMeshes[i]);
        // Check if mesh has vertex data (don't require GPU upload yet)
        if (mesh.vertexCount() > 0) {
            outMeshes.append(mesh);
            qDebug() << "  Mesh" << i << ":" << mesh.vertexCount() << "vertices";
        }
    }

    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "Returning " << outMeshes.size() << " ready meshes\n";
        logFile.close();
    }

    return !outMeshes.isEmpty();
}

// --- Texture loader functions ---

// Simple TGA loader
static QImage loadTGA(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return QImage();
    }

    // Read TGA header
    uchar header[18];
    if (file.read((char*)header, 18) != 18) {
        return QImage();
    }

    // Parse TGA header
    int width = header[12] | (header[13] << 8);
    int height = header[14] | (header[15] << 8);
    int bpp = header[16];  // bits per pixel (24 or 32)
    int imageType = header[2];  // 2 = uncompressed RGB, 10 = RLE RGB

    if (width <= 0 || height <= 0 || (bpp != 24 && bpp != 32)) {
        return QImage();
    }

    int bytesPerPixel = bpp / 8;
    QImage image(width, height, QImage::Format_ARGB32);

    if (imageType == 2) {
        // Uncompressed RGB/RGBA
        int imageSize = width * height * bytesPerPixel;
        QByteArray data = file.read(imageSize);
        if (data.size() != imageSize) {
            return QImage();
        }

        for (int y = 0; y < height; ++y) {
            for (int x = 0; x < width; ++x) {
                int idx = (y * width + x) * bytesPerPixel;
                uchar b = data[idx + 0];
                uchar g = data[idx + 1];
                uchar r = data[idx + 2];
                uchar a = (bytesPerPixel == 4) ? data[idx + 3] : 255;
                image.setPixel(x, height - 1 - y, qRgba(r, g, b, a));  // Flip Y
            }
        }
    } else if (imageType == 10) {
        // RLE compressed RGB/RGBA
        int pixelCount = width * height;
        int pixelsRead = 0;

        while (pixelsRead < pixelCount && !file.atEnd()) {
            uchar packetHeader;
            if (file.read((char*)&packetHeader, 1) != 1) break;

            bool isRLE = (packetHeader & 0x80) != 0;
            int count = (packetHeader & 0x7F) + 1;

            if (isRLE) {
                // RLE packet
                uchar pixel[4];
                if (file.read((char*)pixel, bytesPerPixel) != bytesPerPixel) break;

                for (int i = 0; i < count && pixelsRead < pixelCount; ++i) {
                    int y = pixelsRead / width;
                    int x = pixelsRead % width;
                    uchar b = pixel[0];
                    uchar g = pixel[1];
                    uchar r = pixel[2];
                    uchar a = (bytesPerPixel == 4) ? pixel[3] : 255;
                    image.setPixel(x, height - 1 - y, qRgba(r, g, b, a));
                    pixelsRead++;
                }
            } else {
                // Literal packet
                for (int i = 0; i < count && pixelsRead < pixelCount; ++i) {
                    uchar pixel[4];
                    if (file.read((char*)pixel, bytesPerPixel) != bytesPerPixel) break;

                    int y = pixelsRead / width;
                    int x = pixelsRead % width;
                    uchar b = pixel[0];
                    uchar g = pixel[1];
                    uchar r = pixel[2];
                    uchar a = (bytesPerPixel == 4) ? pixel[3] : 255;
                    image.setPixel(x, height - 1 - y, qRgba(r, g, b, a));
                    pixelsRead++;
                }
            }
        }
    }

    file.close();
    return image;
}

TextureData loadTextureFromPath(const QString &filePath, QOpenGLFunctions_3_3_Core *gl)
{
    TextureData texData;
    texData.path = filePath;

    QFile logFile("D:/Workspace/QT/sss/texture_log.txt");

    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "Loading texture: " << filePath << "\n";
        logFile.close();
    }

    if (!QFileInfo::exists(filePath)) {
        if (logFile.open(QIODevice::Append | QIODevice::Text)) {
            QTextStream out(&logFile);
            out << "  ERROR: File not found\n";
            logFile.close();
        }
        qWarning() << "Texture file not found:" << filePath;
        return texData;
    }

    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "  File exists, loading...\n";
        logFile.close();
    }

    QImage image;
    if (filePath.endsWith(".tga", Qt::CaseInsensitive)) {
        image = loadTGA(filePath);
    } else {
        image = QImage(filePath);
    }

    if (image.isNull()) {
        if (logFile.open(QIODevice::Append | QIODevice::Text)) {
            QTextStream out(&logFile);
            out << "  ERROR: Failed to load image\n";
            logFile.close();
        }
        qWarning() << "Failed to load image:" << filePath;
        return texData;
    }

    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "  Image loaded: " << image.width() << "x" << image.height() << " format=" << image.format() << "\n";
        logFile.close();
    }

    // Convert to RGB888 for consistency
    if (image.format() != QImage::Format_RGB888 && image.format() != QImage::Format_RGBA8888) {
        image = image.convertToFormat(QImage::Format_RGBA8888);
    }

    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "  Converting format...\n";
        logFile.close();
    }

    // Flip Y-axis (OpenGL convention)
    image = image.flipped(Qt::Vertical);

    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "  Creating GL texture...\n";
        logFile.close();
    }

    gl->glGenTextures(1, &texData.id);

    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "  Generated texture ID: " << texData.id << "\n";
        logFile.close();
    }

    gl->glBindTexture(GL_TEXTURE_2D, texData.id);
    gl->glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, image.width(), image.height(),
                     0, GL_RGBA, GL_UNSIGNED_BYTE, image.bits());
    gl->glGenerateMipmap(GL_TEXTURE_2D);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    gl->glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    gl->glBindTexture(GL_TEXTURE_2D, 0);

    texData.image = image;

    if (logFile.open(QIODevice::Append | QIODevice::Text)) {
        QTextStream out(&logFile);
        out << "  SUCCESS: Texture loaded with ID " << texData.id << "\n";
        logFile.close();
    }

    qDebug() << "Loaded texture:" << filePath << "(" << image.width() << "x" << image.height() << ")";
    return texData;
}

