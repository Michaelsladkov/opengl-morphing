#include "Window.hpp"

#include <cmath>

#include <QIntValidator>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QSlider>
#include <QVBoxLayout>

#include <iostream>

constexpr char CSS_WHITE_LABEL[] = "QLabel { color : white; }";

namespace {

struct SliderBoxResult {
    QWidget* widget;
    QSlider* slider;
};

QLabel* createWhiteLabel(const std::string& label_text) {
    auto label = new QLabel(label_text.c_str());
    label->setStyleSheet(CSS_WHITE_LABEL);
    return label;
}

SliderBoxResult createSliderBox(int range_left, int range_right, const std::string& label_text) {
    auto box = new QWidget();
    auto box_layout = new QHBoxLayout(box);
    auto slider = new QSlider(Qt::Horizontal);
	slider->setRange(range_left, range_right);
	slider->setValue(0);
    box_layout->addWidget(slider);
    box_layout->addWidget(createWhiteLabel(label_text));
    return {box, slider};
}

};

Window::Window() noexcept {
    const auto formatFPS = [](const auto value) {
        return QString("FPS: %1").arg(QString::number(value));
    };

    auto fps = new QLabel(formatFPS(0), this);
    fps->setStyleSheet(CSS_WHITE_LABEL);
    auto layout = new QVBoxLayout();

    auto morph_coef_box = createSliderBox(0, 100, "morphing strength");
    QObject::connect(morph_coef_box.slider, &QSlider::valueChanged, [this](int new_val) {
        this->morph_coef = static_cast<float>(new_val) / 100;
        });

    auto r_box = createSliderBox(0, 100, "morphing sphere radius");
    QObject::connect(r_box.slider, &QSlider::valueChanged, [this](int new_val) {
        this->r = static_cast<float>(new_val);
        });

    auto morphing_settings_box = new QWidget();
    auto morphing_settings_box_layout = new QVBoxLayout(morphing_settings_box);
    morphing_settings_box_layout->addWidget(r_box.widget);
    morphing_settings_box_layout->addWidget(morph_coef_box.widget);

    auto x_offset_box = createSliderBox(-1000, 1000, "morphing center x offset");
    QObject::connect(x_offset_box.slider, &QSlider::valueChanged, [this](int new_val) {
        this->morphing_center_offset_x = static_cast<float>(new_val) / 10;
        });

    auto y_offset_box = createSliderBox(-1000, 1000, "morphing center y offset");
    QObject::connect(y_offset_box.slider, &QSlider::valueChanged, [this](int new_val) {
        this->morphing_center_offset_y = static_cast<float>(new_val) / 10;
        });

    auto z_offset_box = createSliderBox(-1000, 1000, "morphing center z offset");
    QObject::connect(z_offset_box.slider, &QSlider::valueChanged, [this](int new_val) {
        this->morphing_center_offset_z = static_cast<float>(new_val) / 10;
        });

    auto model_offset_box = new QWidget();
    auto model_offset_box_layout = new QVBoxLayout(model_offset_box);
    model_offset_box_layout->addWidget(x_offset_box.widget);
    model_offset_box_layout->addWidget(y_offset_box.widget);
    model_offset_box_layout->addWidget(z_offset_box.widget);

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    // Direct light settings

    auto direct_light_settings_box = new QWidget();
    auto direct_light_settings_box_layout = new QVBoxLayout(direct_light_settings_box);
    auto direct_light_color_selector_box = new QWidget();
    auto direct_light_color_selector_box_layout = new QHBoxLayout(direct_light_color_selector_box);

    auto direct_light_color_selector_r = new QLineEdit(direct_light_color_selector_box);
    direct_light_color_selector_r->setValidator(new QIntValidator(0, 255));
    direct_light_color_selector_r->setText("255");
    QObject::connect(direct_light_color_selector_r, &QLineEdit::editingFinished, [this, direct_light_color_selector_r]() {
        float r = direct_light_color_selector_r->text().toFloat() / 255;
        this->direct.color.setX(r);
    });
    direct_light_color_selector_box_layout->addWidget(direct_light_color_selector_r);

    auto direct_light_color_selector_g = new QLineEdit(direct_light_color_selector_box);
    direct_light_color_selector_g->setValidator(new QIntValidator(0, 255));
    direct_light_color_selector_g->setText("255");
    QObject::connect(direct_light_color_selector_g, &QLineEdit::editingFinished, [this, direct_light_color_selector_g]() {
        float g = direct_light_color_selector_g->text().toFloat() / 255;
        this->direct.color.setY(g);
    });
    direct_light_color_selector_box_layout->addWidget(direct_light_color_selector_g);

    auto direct_light_color_selector_b = new QLineEdit(direct_light_color_selector_box);
    direct_light_color_selector_b->setValidator(new QIntValidator(0, 255));
    direct_light_color_selector_b->setText("255");
    QObject::connect(direct_light_color_selector_b, &QLineEdit::editingFinished, [this, direct_light_color_selector_b]() {
        float b = direct_light_color_selector_b->text().toFloat() / 255;
        this->direct.color.setZ(b);
    });
    direct_light_color_selector_box_layout->addWidget(direct_light_color_selector_b);

    direct_light_color_selector_box_layout->addWidget(createWhiteLabel("direct light color"));

    direct_light_settings_box_layout->addWidget(direct_light_color_selector_box);
    auto direct_light_intensity_box = createSliderBox(0, 255, "direct light intensity");
    QObject::connect(direct_light_intensity_box.slider, &QSlider::valueChanged, [this](int new_val) {
        this->direct.intensity = static_cast<float>(new_val) / 255;
    });
    direct_light_intensity_box.slider->setValue(100);
    direct_light_settings_box_layout->addWidget(direct_light_intensity_box.widget);

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    // Spot light settings

    auto spot_light_settings_box = new QWidget();
    auto spot_light_settings_box_layout = new QVBoxLayout(spot_light_settings_box);
    auto spot_light_color_selector_box = new QWidget();
    auto spot_light_color_selector_box_layout = new QHBoxLayout(spot_light_color_selector_box);

    auto spot_light_color_selector_r = new QLineEdit(spot_light_color_selector_box);
    spot_light_color_selector_r->setValidator(new QIntValidator(0, 255));
    spot_light_color_selector_r->setText("255");
    QObject::connect(spot_light_color_selector_r, &QLineEdit::editingFinished, [this, spot_light_color_selector_r]() {
        float r = spot_light_color_selector_r->text().toFloat() / 255;
        this->spot.color.setX(r);
    });
    spot_light_color_selector_box_layout->addWidget(spot_light_color_selector_r);

    auto spot_light_color_selector_g = new QLineEdit(spot_light_color_selector_box);
    spot_light_color_selector_g->setValidator(new QIntValidator(0, 255));
    spot_light_color_selector_g->setText("255");
    QObject::connect(spot_light_color_selector_g, &QLineEdit::editingFinished, [this, spot_light_color_selector_g]() {
        float g = spot_light_color_selector_g->text().toFloat() / 255;
        this->spot.color.setY(g);
    });
    spot_light_color_selector_box_layout->addWidget(spot_light_color_selector_g);

    auto spot_light_color_selector_b = new QLineEdit(spot_light_color_selector_box);
    spot_light_color_selector_b->setValidator(new QIntValidator(0, 255));
    spot_light_color_selector_b->setText("255");
    QObject::connect(spot_light_color_selector_b, &QLineEdit::editingFinished, [this, spot_light_color_selector_b]() {
        float b = spot_light_color_selector_b->text().toFloat() / 255;
        this->spot.color.setZ(b);
    });
    spot_light_color_selector_box_layout->addWidget(spot_light_color_selector_b);

    spot_light_color_selector_box_layout->addWidget(createWhiteLabel("spot light color"));

    spot_light_settings_box_layout->addWidget(spot_light_color_selector_box);

    auto spot_light_intensity_box = createSliderBox(0, 255, "spot light intensity");
    QObject::connect(spot_light_intensity_box.slider, &QSlider::valueChanged, [this](int new_val) {
        this->spot.intensity = static_cast<float>(new_val) / 255;
    });
    spot_light_intensity_box.slider->setValue(100);
    spot_light_settings_box_layout->addWidget(spot_light_intensity_box.widget);
    auto spot_light_cutoff_box = createSliderBox(0, 255, "cutoff");
    QObject::connect(spot_light_cutoff_box.slider, &QSlider::valueChanged, [this](int new_val) {
        this->spot.cut_off = static_cast<float>(new_val) / 255;
    });
    spot_light_settings_box_layout->addWidget(spot_light_cutoff_box.widget);
    auto spot_light_outer_cutoff_box = createSliderBox(0, 255, "outer cutoff");
    QObject::connect(spot_light_outer_cutoff_box.slider, &QSlider::valueChanged, [this](int new_val) {
        this->spot.outer_cut_off = static_cast<float>(new_val) / 255;
    });
    spot_light_settings_box_layout->addWidget(spot_light_outer_cutoff_box.widget);

    ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

    auto light_settings_box = new QWidget();
    auto light_settings_box_layout = new QVBoxLayout(light_settings_box);
    light_settings_box_layout->addWidget(direct_light_settings_box);
    light_settings_box_layout->addWidget(spot_light_settings_box);


    auto settings_box = new QWidget();
    auto settings_box_layout = new QVBoxLayout(settings_box);
    settings_box->setMaximumWidth(400);
    settings_box_layout->addWidget(light_settings_box);
    settings_box_layout->addWidget(model_offset_box);
    settings_box_layout->addWidget(morphing_settings_box);

    layout->addWidget(fps, 1);
    layout->addWidget(settings_box);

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
        std::make_unique<Model>(":/Models/banana.glb", model_shader_program);
    model->setScale(QVector3D(0.1f, 0.1f, 0.1f));
	model->setPosition(QVector3D(0.0f, 0.0f, 0.0f));

    camera.moveBackward(20);
    direct.direction = camera.getFront();

    opengl_context->functions()->glEnable(GL_DEPTH_TEST);
	opengl_context->functions()->glEnable(GL_CULL_FACE);
	opengl_context->functions()->glCullFace(GL_BACK);
	opengl_context->functions()->glFrontFace(GL_CCW);
    model->setupBuffers(model_shader_program);

    morph_coef_uniform_desc = model_shader_program->uniformLocation("morph_coef");
    r_uniform_desc = model_shader_program->uniformLocation("r");
    sphere_pos_uniform_desc = model_shader_program->uniformLocation("sphere_pos");
    direct.bind_uniforms(model_shader_program);
    spot.bind_uniforms(model_shader_program);

    opengl_context->functions()->glClear(GL_COLOR_BUFFER_BIT |
                                         GL_DEPTH_BUFFER_BIT);
}

void Window::onRender() {
    const auto guard = captureMetrics();

    opengl_context->functions()->glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    model_shader_program->bind();
    // Morphing
    model_shader_program->setUniformValue(morph_coef_uniform_desc, morph_coef);
    model_shader_program->setUniformValue(r_uniform_desc, r);
    model_shader_program->setUniformValue(sphere_pos_uniform_desc, QVector3D(morphing_center_offset_x, morphing_center_offset_y, morphing_center_offset_z));

    // Light
    direct.update(model_shader_program);
    spot.update(model_shader_program);
    model_shader_program->release();
    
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
    if (keys_pressed.contains(Qt::Key_1)) {
        direct.direction = camera.getFront();
    }
    if (keys_pressed.contains(Qt::Key_2)) {
        spot.direction = camera.getFront();
        spot.position = camera.getPosition();
    }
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
