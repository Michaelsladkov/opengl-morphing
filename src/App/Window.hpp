#pragma once

#include <Base/GLWidget.hpp>

#include <QElapsedTimer>
#include <QMatrix4x4>
#include <QOpenGLBuffer>
#include <QOpenGLShaderProgram>
#include <QOpenGLTexture>
#include <QOpenGLVertexArrayObject>
#include <QTimer>

#include <functional>
#include <memory>

#include "Camera.hpp"
#include "Model.hpp"
#include "OpenGLContext.hpp"

class Window final : public fgl::GLWidget {
    Q_OBJECT
  public:
    Window() noexcept;
    ~Window() override final;

  public: // fgl::GLWidget
    void onInit() override final;
    void onRender() override final;
    void onResize(size_t width, size_t height) override final;

  protected:
    void mousePressEvent(QMouseEvent *event) override final;
    void mouseMoveEvent(QMouseEvent *event) override final;
    void keyPressEvent(QKeyEvent *event) override final;
    void keyReleaseEvent(QKeyEvent *event) override final;

  private:
    class PerfomanceMetricsGuard final {
      public:
        explicit PerfomanceMetricsGuard(std::function<void()> callback);
        ~PerfomanceMetricsGuard();

        PerfomanceMetricsGuard(const PerfomanceMetricsGuard &) = delete;
        PerfomanceMetricsGuard(PerfomanceMetricsGuard &&) = delete;

        PerfomanceMetricsGuard &
        operator=(const PerfomanceMetricsGuard &) = delete;
        PerfomanceMetricsGuard &operator=(PerfomanceMetricsGuard &&) = delete;

      private:
        std::function<void()> callback_;
    };

  private:
    [[nodiscard]] PerfomanceMetricsGuard captureMetrics();

  signals:
    void updateUI();

  private:
    void processInput();
    QElapsedTimer timer_;
    size_t frameCount_ = 0;

    OpenGLContextPtr opengl_context;
    std::shared_ptr<QOpenGLShaderProgram> model_shader_program;
    std::unique_ptr<Model> model;
    QMatrix4x4 projection;
    Camera camera;
    QSet<int> keys_pressed;
    QTimer* input_timer;
    QElapsedTimer delta_timer;
    QPoint last_mouse_pos;
    bool mouse_press_unhandled;

    GLint morph_coef_uniform_desc = -1;
    GLint r_uniform_desc = -1;
    GLint sphere_pos_uniform_desc = -1;
    GLint direct_light_uniform_desc = -1;

    float morph_coef = 0;
    float r = 0;

    float morphing_center_offset_x = 0;
    float morphing_center_offset_y = 0;
    float morphing_center_offset_z = 0;

    struct BasicLight {
      QVector3D ambient;
      QVector3D diffuse;
      QVector3D specular;

      GLint ambient_desc = -1;
      GLint diffuse_desc = -1;
      GLint specular_desc = -1;

      QVector3D color = QVector3D(1, 1, 1);
      float intensity;

      void bind_uniforms(std::shared_ptr<QOpenGLShaderProgram> shader, const std::string& basic_uniform_name) {
        ambient_desc = shader->uniformLocation((basic_uniform_name + ".base.ambient").c_str());
        diffuse_desc = shader->uniformLocation((basic_uniform_name + ".base.diffuse").c_str());
        specular_desc = shader->uniformLocation((basic_uniform_name + ".base.specular").c_str());
      }

      void update(std::shared_ptr<QOpenGLShaderProgram> shader) {
        diffuse = specular = color * intensity;
        ambient = diffuse * 0.1;
        shader->setUniformValue(ambient_desc, ambient);
        shader->setUniformValue(diffuse_desc, diffuse);
        shader->setUniformValue(specular_desc, specular);
      }
    };

    struct DirectLight : BasicLight {
      QVector3D direction;

      GLint direction_desc = -1;
      

      void bind_uniforms(std::shared_ptr<QOpenGLShaderProgram> shader) {
        direction_desc = shader->uniformLocation("direct_light.direction");
        BasicLight::bind_uniforms(shader, "direct_light");
      }

      void update(std::shared_ptr<QOpenGLShaderProgram> shader) {
        shader->setUniformValue(direction_desc, direction);
        BasicLight::update(shader);
      }
    } direct;

    struct SpotLight : BasicLight {
      QVector3D position;
      QVector3D direction;
      static constexpr float epsilon = 0.1;
      float cut_off;
      float outer_cut_off;

      GLint position_desc = -1;
      GLint direction_desc = -1;
      GLint cut_off_desc = -1;
      GLint outer_cut_off_desc = -1;
      

      void bind_uniforms(std::shared_ptr<QOpenGLShaderProgram> shader) {
        position_desc = shader->uniformLocation("spot_light.position");
        direction_desc = shader->uniformLocation("spot_light.direction");
        cut_off_desc = shader->uniformLocation("spot_light.cut_off");
        outer_cut_off_desc = shader->uniformLocation("spot_light.outer_cut_off");
        BasicLight::bind_uniforms(shader, "spot_light");
      }

      void update(std::shared_ptr<QOpenGLShaderProgram> shader) {
        shader->setUniformValue(position_desc, position);
        shader->setUniformValue(direction_desc, direction);
        shader->setUniformValue(cut_off_desc, cut_off);
        shader->setUniformValue(outer_cut_off_desc, outer_cut_off);
        BasicLight::update(shader);
      }
    } spot;

    struct {
        size_t fps = 0;
    } ui_;

    bool animated_ = true;
};
