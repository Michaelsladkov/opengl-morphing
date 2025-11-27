set(SRCS
    main.cpp
    Model.cpp
    Model.hpp
    Window.cpp
    Window.hpp
    OpenGLContext.cpp
    OpenGLContext.hpp
    Camera.cpp
    Camera.hpp

    Shaders/model.fs
    Shaders/model.vs
    Shaders/skybox.fs
    Shaders/skybox.vs

    Models/sponza.glb
)

find_package(Qt5 COMPONENTS Widgets REQUIRED)

qt_add_big_resources(RES resources.qrc)

add_executable(morphing ${SRCS} ${RES})

# target_compile_options(morphing PRIVATE -fsanitize=address -fsanitize=undefined)
# target_link_options(morphing PRIVATE -fsanitize=address -fsanitize=undefined)

target_link_libraries(morphing
    PRIVATE
        Qt5::Widgets
        FGL::Base
        thirdparty::tinygltf
)