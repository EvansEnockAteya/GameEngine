QT       += core gui widgets

TARGET = RayTracerQt
TEMPLATE = app

SOURCES += main.cpp \
           MainWindow.cpp \
           Renderer.cpp \
           Physics.cpp

HEADERS += \
        include/Types.h \
        include/Vec3.h \
        include/Ray.h \
        include/Hit.h \
        include/Material.h \
        include/Sphere.h \
        include/Plane.h \
        include/Box.h \
        include/SceneObject.h \
        include/Camera.h \
        include/Scene.h \
        include/Renderer.h \
        include/Rigidbody.h \
        include/Physics.h \
        include/Clock.h \
        include/RenderView.h \
        include/MainWindow.h

QMAKE_CXXFLAGS += -std=c++20 -O2
LIBS += -lm -lpthread

CONFIG += c++20