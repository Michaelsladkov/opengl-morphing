#include "Window.hpp"

#include <cmath>

#include <QKeyEvent>
#include <QLabel>
#include <QVBoxLayout>

Window::Window() noexcept {
    const auto formatFPS = [](const auto value) {
        return QString("FPS: %1").arg(QString::number(value));
    };

    auto fps = new QLabel(formatFPS(0), this);
    fps->setStyleSheet("QLabel { color : white; }");

    auto layout = new QVBoxLayout();
    layout->addWidget(fps, 1);

    setLayout(layout);

    timer_.start();
    const auto width = this->width();
    const auto height = this->height();
    const auto aspect = static_cast<float>(width) / static_cast<float>(height);
    const auto zNear = 0.1f;
    const auto zFar = 100.0f;
    const auto fov = 60.0f;
    projection.perspective(fov, aspect, zNear, zFar);
    

    input_timer = new QTimer(this);
    connect(input_timer, &QTimer::timeout, this, &Window::processInput);
    input_timer->start(16);

    connect(this, &Window::updateUI, [=] { fps->setText(formatFPS(ui_.fps)); });
}

void Window::onInit() {
    opengl_context = std::make_shared<OpenGLContext>(
        QOpenGLContext::currentContext()->functions());
    model_shader_program = std::make_shared<QOpenGLShaderProgram>(this);
    model_shader_program->addShaderFromSourceFile(QOpenGLShader::Vertex,
                                                  ":/Shaders/model.vs");
    model_shader_program->addShaderFromSourceFile(QOpenGLShader::Fragment,
                                                  ":/Shaders/model.fs");
    model_shader_program->link();
    model =
        std::make_unique<Model>(":/Models/sponza.glb", model_shader_program);
    model->setScale(QVector3D(0.01f, 0.01f, 0.01f));
	model->setPosition(QVector3D(0.0f, 0.0f, 0.0f));

    opengl_context->functions()->glEnable(GL_DEPTH_TEST);
	opengl_context->functions()->glEnable(GL_CULL_FACE);
	opengl_context->functions()->glCullFace(GL_BACK);
	opengl_context->functions()->glFrontFace(GL_CCW);
    model->setupBuffers(model_shader_program);

    opengl_context->functions()->glClear(GL_COLOR_BUFFER_BIT |
                                         GL_DEPTH_BUFFER_BIT);
}

void Window::onRender() {
    const auto guard = captureMetrics();

    opengl_context->functions()->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    QMatrix4x4 vp = projection * camera.getViewMatrix();
    model->render(vp, opengl_context, camera.getPosition());

    ++frameCount_;
    if (animated_) {
        update();
    }
}

void Window::onResize(const size_t width, const size_t height) {
    if (!opengl_context || !opengl_context->isValid()) {
        return;
    }

    opengl_context->functions()->glViewport(0, 0, static_cast<GLint>(width),
                                            static_cast<GLint>(height));

    const auto aspect = static_cast<float>(width) / static_cast<float>(height);
    const auto zNear = 0.1f;
    const auto zFar = 100.0f;
    const auto fov = 60.0f;

    projection.setToIdentity();
    projection.perspective(fov, aspect, zNear, zFar);
}

void Window::processInput() {
    float delta_time = delta_timer.restart() / 1000.0f;

    delta_time = qMin(delta_time, 0.1f);
    camera.processKeyboardInput(keys_pressed, delta_time);
}

void Window::mousePressEvent(QMouseEvent *event) {
    if (event->button() == Qt::LeftButton) {
        last_mouse_pos = event->pos();
        mouse_press_unhandled = true;
    }
    fgl::GLWidget::mousePressEvent(event);
}

void Window::mouseMoveEvent(QMouseEvent *event) {
    if (event->buttons() & Qt::LeftButton) {
        if (mouse_press_unhandled) {
            last_mouse_pos = event->pos();
            mouse_press_unhandled = false;
        }

        float xOffset = event->pos().x() - last_mouse_pos.x();
        float yOffset = last_mouse_pos.y() - event->pos().y();

        last_mouse_pos = event->pos();

        camera.processMouseMovement(xOffset, yOffset);
    }

    fgl::GLWidget::mouseMoveEvent(event);
}

void Window::keyPressEvent(QKeyEvent *event) {
    keys_pressed.insert(event->key());
    fgl::GLWidget::keyPressEvent(event);
}

void Window::keyReleaseEvent(QKeyEvent *event) {
    keys_pressed.remove(event->key());
    fgl::GLWidget::keyReleaseEvent(event);
}

Window::PerfomanceMetricsGuard::PerfomanceMetricsGuard(
    std::function<void()> callback)
    : callback_{std::move(callback)} {}

auto Window::captureMetrics() -> PerfomanceMetricsGuard {
    return PerfomanceMetricsGuard{[&] {
        if (timer_.elapsed() >= 1000) {
            const auto elapsedSeconds =
                static_cast<float>(timer_.restart()) / 1000.0f;
            ui_.fps =
                static_cast<size_t>(std::round(frameCount_ / elapsedSeconds));
            frameCount_ = 0;
            emit updateUI();
        }
    }};
}

Window::PerfomanceMetricsGuard::~PerfomanceMetricsGuard() {
    if (callback_) {
        callback_();
    }
}

Window::~Window() {
    const auto guard = bindContext();
    delete input_timer;
    model.reset();
}
