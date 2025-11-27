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

    struct {
        size_t fps = 0;
    } ui_;

    bool animated_ = true;
};
