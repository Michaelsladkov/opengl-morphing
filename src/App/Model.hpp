#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include <QOpenGLBuffer>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QOpenGLVertexArrayObject>

#include "OpenGLContext.hpp"

struct Vertex {
    float position[3];
    float normal[3];
    float texCoord[2];
};

struct Mesh {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
    int textureIndex = -1;
};

class ModelException : public std::runtime_error {
  public:
    explicit ModelException(const std::string &message)
        : std::runtime_error(message) {}
};

class Model {
  private:
    std::vector<Mesh> meshes;
    std::vector<std::unique_ptr<QOpenGLTexture>> textures;
    std::shared_ptr<QOpenGLShaderProgram> shader_program;
    std::vector<std::unique_ptr<QOpenGLBuffer>> vbos;
    std::vector<std::unique_ptr<QOpenGLBuffer>> ibos;
    std::vector<std::unique_ptr<QOpenGLVertexArrayObject>> vaos;
    GLint mvp_uniform;
    GLint model_uniform;
    GLint normal_matrix_uniform;
    GLint light_pos_uniform;
    GLint view_pos_uniform;
    GLint light_color_uniform;
    QVector3D position{0.0f, 0.0f, 0.0f};
	QVector3D rotation{0.0f, 0.0f, 0.0f};
	QVector3D scale{1.0f, 1.0f, 1.0f};
    QMatrix4x4 transform;
    bool transform_dirty = false;
    
    void updateTransform();
    const QMatrix4x4 & getTransform();

  public:
    Model(const std::string &file_path,
          std::shared_ptr<QOpenGLShaderProgram> shader);
    ~Model();
    void setupBuffers(std::shared_ptr<QOpenGLShaderProgram> shader);
    void render(QMatrix4x4 vp, OpenGLContextPtr context, const QVector3D & camera_pos);
    void setPosition(const QVector3D & position);
	void setRotation(const QVector3D & rotation);
	void setScale(const QVector3D & scale);
};
