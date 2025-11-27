#include "Model.hpp"

#include <QFile>
#include <tinygltf/tiny_gltf.h>

#include <iostream>

namespace {

tinygltf::Model load_model(const QByteArray &bytes) {
    tinygltf::Model model;
    tinygltf::TinyGLTF loader;
    std::string err, warn;
    bool success = loader.LoadBinaryFromMemory(
        &model, &err, &warn,
        reinterpret_cast<const unsigned char *>(bytes.data()),
        static_cast<unsigned int>(bytes.size()));
    if (!success) {
        throw ModelException(err);
    }
    return model;
}

std::vector<std::unique_ptr<QOpenGLTexture>>
load_textures(const tinygltf::Model &model) {
    std::vector<std::unique_ptr<QOpenGLTexture>> res;
    for (const auto &texture : model.textures) {
        if (texture.source >= 0 &&
            texture.source < static_cast<int>(model.images.size())) {
            const auto &image = model.images[texture.source];

            QImage qimg;
            if (image.component == 3) {
                qimg = QImage(image.image.data(), image.width, image.height,
                              QImage::Format_RGB888);
            } else if (image.component == 4) {
                qimg = QImage(image.image.data(), image.width, image.height,
                              QImage::Format_RGBA8888);
            }

            auto tex = std::make_unique<QOpenGLTexture>(qimg);
            tex->setMinMagFilters(QOpenGLTexture::LinearMipMapLinear,
                                  QOpenGLTexture::Linear);
            tex->setWrapMode(QOpenGLTexture::Repeat);
            tex->generateMipMaps();

            res.emplace_back(std::move(tex));
        }
    }
    return res;
}

std::vector<Mesh> load_meshes(const tinygltf::Model &model) {
    std::vector<Mesh> res;
    for (const auto &mesh : model.meshes) {
        for (const auto &primitive : mesh.primitives) {
            Mesh meshData;

            if (primitive.attributes.find("POSITION") !=
                primitive.attributes.end()) {
                const auto &accessor =
                    model.accessors[primitive.attributes.at("POSITION")];
                const auto &bufferView = model.bufferViews[accessor.bufferView];
                const auto &buffer = model.buffers[bufferView.buffer];

                const float *positions = reinterpret_cast<const float *>(
                    &buffer.data[bufferView.byteOffset + accessor.byteOffset]);

                meshData.vertices.resize(accessor.count);
                for (size_t i = 0; i < accessor.count; ++i) {
                    meshData.vertices[i].position[0] = positions[i * 3 + 0];
                    meshData.vertices[i].position[1] = positions[i * 3 + 1];
                    meshData.vertices[i].position[2] = positions[i * 3 + 2];
                }
            }

            if (primitive.attributes.find("NORMAL") !=
                primitive.attributes.end()) {
                const auto &accessor =
                    model.accessors[primitive.attributes.at("NORMAL")];
                const auto &bufferView = model.bufferViews[accessor.bufferView];
                const auto &buffer = model.buffers[bufferView.buffer];

                const float *normals = reinterpret_cast<const float *>(
                    &buffer.data[bufferView.byteOffset + accessor.byteOffset]);

                for (size_t i = 0;
                     i < accessor.count && i < meshData.vertices.size(); ++i) {
                    meshData.vertices[i].normal[0] = normals[i * 3 + 0];
                    meshData.vertices[i].normal[1] = normals[i * 3 + 1];
                    meshData.vertices[i].normal[2] = normals[i * 3 + 2];
                }
            }

            if (primitive.attributes.find("TEXCOORD_0") !=
                primitive.attributes.end()) {
                const auto &accessor =
                    model.accessors[primitive.attributes.at("TEXCOORD_0")];
                const auto &bufferView = model.bufferViews[accessor.bufferView];
                const auto &buffer = model.buffers[bufferView.buffer];

                const float *texCoords = reinterpret_cast<const float *>(
                    &buffer.data[bufferView.byteOffset + accessor.byteOffset]);

                for (size_t i = 0;
                     i < accessor.count && i < meshData.vertices.size(); ++i) {
                    meshData.vertices[i].texCoord[0] = texCoords[i * 2 + 0];
                    meshData.vertices[i].texCoord[1] = texCoords[i * 2 + 1];
                }
            }

            if (primitive.indices >= 0) {
                const auto &accessor = model.accessors[primitive.indices];
                const auto &bufferView = model.bufferViews[accessor.bufferView];
                const auto &buffer = model.buffers[bufferView.buffer];

                meshData.indices.resize(accessor.count);

                if (accessor.componentType ==
                    TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT) {
                    const uint16_t *indices =
                        reinterpret_cast<const uint16_t *>(
                            &buffer.data[bufferView.byteOffset +
                                         accessor.byteOffset]);
                    for (size_t i = 0; i < accessor.count; ++i) {
                        meshData.indices[i] = indices[i];
                    }
                } else if (accessor.componentType ==
                           TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT) {
                    const uint32_t *indices =
                        reinterpret_cast<const uint32_t *>(
                            &buffer.data[bufferView.byteOffset +
                                         accessor.byteOffset]);
                    for (size_t i = 0; i < accessor.count; ++i) {
                        meshData.indices[i] = indices[i];
                    }
                }
            }

            if (primitive.material >= 0 &&
                primitive.material < static_cast<int>(model.materials.size())) {
                const auto &material = model.materials[primitive.material];
                if (material.pbrMetallicRoughness.baseColorTexture.index >= 0) {
                    meshData.textureIndex =
                        material.pbrMetallicRoughness.baseColorTexture.index;
                }
            }
            res.emplace_back(std::move(meshData));
        }
    }
    return res;
}

} // namespace

Model::Model(const std::string &path,
             std::shared_ptr<QOpenGLShaderProgram> shader)
    : shader_program(shader) {
    QFile model_file{QString(path.c_str())};
    if (!model_file.open(QIODevice::ReadOnly)) {
        throw ModelException("can not open model file");
    }
    auto model_data = model_file.readAll();
    model_file.close();
    auto model = load_model(model_data);
    textures = load_textures(model);
    meshes = load_meshes(model);
}

void Model::setupBuffers(std::shared_ptr<QOpenGLShaderProgram> shader) {
    shader_program->bind();
    mvp_uniform = shader_program->uniformLocation("mvp");
    model_uniform = shader_program->uniformLocation("model");
    normal_matrix_uniform = shader_program->uniformLocation("normalMatrix");
    light_pos_uniform = shader_program->uniformLocation("lightPos");
    view_pos_uniform = shader_program->uniformLocation("viewPos");
    light_color_uniform = shader_program->uniformLocation("lightColor");
    shader_program->release();
    for (const auto &mesh : meshes) {
        auto vao = std::make_unique<QOpenGLVertexArrayObject>();
        vao->create();
        vao->bind();

        auto vbo =
            std::make_unique<QOpenGLBuffer>(QOpenGLBuffer::Type::VertexBuffer);
        vbo->create();
        vbo->bind();
        vbo->setUsagePattern(QOpenGLBuffer::StaticDraw);
        vbo->allocate(mesh.vertices.data(),
                      static_cast<int>(mesh.vertices.size() * sizeof(Vertex)));

        auto ibo =
            std::make_unique<QOpenGLBuffer>(QOpenGLBuffer::Type::IndexBuffer);
        ibo->create();
        ibo->bind();
        ibo->setUsagePattern(QOpenGLBuffer::StaticDraw);
        ibo->allocate(mesh.indices.data(),
                      static_cast<int>(mesh.indices.size() * sizeof(uint32_t)));

        shader_program->bind();

        shader_program->enableAttributeArray(0);
        shader_program->setAttributeBuffer(
            0, GL_FLOAT, offsetof(Vertex, position), 3, sizeof(Vertex));

        shader_program->enableAttributeArray(1);
        shader_program->setAttributeBuffer(
            1, GL_FLOAT, offsetof(Vertex, normal), 3, sizeof(Vertex));

        shader_program->enableAttributeArray(2);
        shader_program->setAttributeBuffer(
            2, GL_FLOAT, offsetof(Vertex, texCoord), 2, sizeof(Vertex));

        shader_program->release();
        vao->release();

        vaos.push_back(std::move(vao));
        vbos.push_back(std::move(vbo));
        ibos.push_back(std::move(ibo));
    }
}

void Model::render(QMatrix4x4 vp, OpenGLContextPtr context, const QVector3D & camera_pos) {
    shader_program->bind();

    QMatrix4x4 model = getTransform();
    QMatrix4x4 mvp = vp * model;

    shader_program->setUniformValue(mvp_uniform, mvp);
    shader_program->setUniformValue(model_uniform, model);
    QMatrix3x3 normalMatrix = model.normalMatrix();
    shader_program->setUniformValue(normal_matrix_uniform, normalMatrix);

    shader_program->setUniformValue(light_pos_uniform, QVector3D(5, 5, 5));
    shader_program->setUniformValue(view_pos_uniform,
                                    camera_pos); // или позицию камеры
    shader_program->setUniformValue(light_color_uniform, QVector3D(1, 1, 1));

    for (size_t i = 0; i < meshes.size(); ++i) {
        const auto &mesh = meshes[i];

        if (i < vaos.size() && vaos[i]) {
            vaos[i]->bind();

            if (mesh.textureIndex >= 0 &&
                mesh.textureIndex < static_cast<int>(textures.size())) {
                textures[mesh.textureIndex]->bind(0);
            }

            context->functions()->glDrawElements(
                GL_TRIANGLES, static_cast<GLsizei>(mesh.indices.size()),
                GL_UNSIGNED_INT, nullptr);

            if (mesh.textureIndex >= 0 &&
                mesh.textureIndex < static_cast<int>(textures.size())) {
                textures[mesh.textureIndex]->release();
            }

            vaos[i]->release();
        }
    }

    shader_program->release();
}

void Model::setPosition(const QVector3D & new_position)
{
	position = new_position;
	transform_dirty = true;
}

void Model::setRotation(const QVector3D & new_rotation)
{
	rotation = new_rotation;
	transform_dirty = true;
}

void Model::setScale(const QVector3D & new_scale)
{
	scale = new_scale;
	transform_dirty = true;
}

const QMatrix4x4 & Model::getTransform()
{
	if (transform_dirty)
	{
		updateTransform();
		transform_dirty = false;
	}
	return transform;
}

void Model::updateTransform()
{
	transform.setToIdentity();
	transform.translate(position);
	transform.rotate(rotation.x(), 1.0f, 0.0f, 0.0f);
	transform.rotate(rotation.y(), 0.0f, 1.0f, 0.0f);
	transform.rotate(rotation.z(), 0.0f, 0.0f, 1.0f);
	transform.scale(scale);
}


Model::~Model() {}
