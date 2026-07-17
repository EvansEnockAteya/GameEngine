
#include <iostream>
#include <fstream>
#include <vector>
#include <cmath>
#include <limits>
#include <algorithm>
#include <random>
#include <numbers>

// ----------------------
// Constants
// ----------------------
constexpr double EPSILON    = 1e-3;
constexpr double INF        = std::numeric_limits<double>::infinity();
constexpr int    MAX_DEPTH  = 5;
constexpr int    COLOR_MAX  = 255;
constexpr double GAMMA      = 2.2;

// ----------------------
// Vector 3D Math
// ----------------------
struct Vec3 {
    double x, y, z;
    Vec3() : x(0), y(0), z(0) {}
    Vec3(double x, double y, double z) : x(x), y(y), z(z) {}

    [[nodiscard]] Vec3 operator+(const Vec3& v) const { return Vec3(x+v.x, y+v.y, z+v.z); }
    [[nodiscard]] Vec3 operator-(const Vec3& v) const { return Vec3(x-v.x, y-v.y, z-v.z); }
    [[nodiscard]] Vec3 operator-() const              { return Vec3(-x, -y, -z); }
    [[nodiscard]] Vec3 operator*(double s) const     { return Vec3(x*s, y*s, z*s); }
    [[nodiscard]] Vec3 operator/(double s) const      { return Vec3(x/s, y/s, z/s); }
    [[nodiscard]] Vec3 operator*(const Vec3& v) const { return Vec3(x*v.x, y*v.y, z*v.z); }

    Vec3& operator+=(const Vec3& v) { x += v.x; y += v.y; z += v.z; return *this; }

    [[nodiscard]] double dot(const Vec3& v) const  { return x*v.x + y*v.y + z*v.z; }
    [[nodiscard]] Vec3 cross(const Vec3& v) const  {
        return Vec3(
            y*v.z - z*v.y,
            z*v.x - x*v.z,
            x*v.y - y*v.x
        );
    }
    [[nodiscard]] double length() const            { return std::sqrt(dot(*this)); }
    [[nodiscard]] Vec3 normalized() const {
        double len = length();
        if (len < 1e-8) return Vec3(0,0,0);
        return *this / len;
    }
};

// Scalar multiplication from left
[[nodiscard]] inline Vec3 operator*(double s, const Vec3& v) { return v * s; }

// ----------------------
// Ray Definition
// ----------------------
struct Ray {
    Vec3 origin;
    Vec3 direction;
    Ray(const Vec3& o = Vec3(), const Vec3& d = Vec3(0,0,1))
        : origin(o), direction(d.normalized()) {}
};

// ----------------------
// Material
// ----------------------
struct Material {
    Vec3  color;
    double reflectivity = 0.0;
    double specular     = 0.5;
    double shininess    = 32.0;

    Material(const Vec3& c = Vec3(1,1,1), double r = 0.0, double s = 0.5, double sh = 32.0)
        : color(c), reflectivity(r), specular(s), shininess(sh) {}
};

// ----------------------
// Hit Record
// ----------------------
struct HitRecord {
    double t       = INF;
    Vec3  point    = {};
    Vec3  normal   = {};
    const Material* mat = nullptr;
};

// ----------------------
// Sphere
// ----------------------
struct Sphere {
    Vec3 center;
    double radius;
    Material mat;

    Sphere(const Vec3& c, double r, const Material& m)
        : center(c), radius(r), mat(m) {}

    [[nodiscard]] bool intersect(const Ray& ray, HitRecord& rec) const {
        Vec3 oc = ray.origin - center;
        double a = ray.direction.dot(ray.direction);
        double b = 2.0 * oc.dot(ray.direction);
        double c = oc.dot(oc) - radius * radius;
        double disc = b*b - 4*a*c;

        if (disc < 0) return false;
        double root = std::sqrt(disc);
        double t1 = (-b - root) / (2*a);
        double t2 = (-b + root) / (2*a);

        double t = (t1 > EPSILON) ? t1 : ((t2 > EPSILON) ? t2 : INF);
        if (t >= INF) return false;

        rec.t = t;
        rec.point = ray.origin + ray.direction * t;
        rec.normal = (rec.point - center).normalized();
        rec.mat = &mat;
        return true;
    }
};

// ----------------------
// Camera
// ----------------------
struct Camera {
    Vec3 pos;
    double fov;
    double aspect;

    Camera(const Vec3& p, double fovDeg, double asp)
        : pos(p), aspect(asp) {
            fov = std::tan((fovDeg * 0.5) * std::numbers::pi / 180.0);
        }

    [[nodiscard]] Ray generateRay(double u, double v) const {
        return Ray(pos, Vec3(u * aspect * fov, v * fov, 1.0).normalized());
    }
};

// ----------------------
// Background
// ----------------------
[[nodiscard]] Vec3 background(const Ray& ray) {
    double t = 0.5 * (ray.direction.y + 1.0);
    return (1.0 - t) * Vec3(1,1,1) + t * Vec3(0.5, 0.7, 1.0);
}

// ----------------------
// Random for Anti-Aliasing
// ----------------------
std::random_device rd;
std::mt19937 gen(rd());
std::uniform_real_distribution<double> dist(0.0, 1.0);

// ----------------------
// Trace Function
// ----------------------
[[nodiscard]] Vec3 trace(const Ray& ray, const std::vector<Sphere>& scene, const Vec3& lightPos, int depth = 0) {
    if (depth > MAX_DEPTH) return background(ray);

    HitRecord rec;
    bool hitAnything = false;
    for (const auto& s : scene) {
        if (s.intersect(ray, rec)) hitAnything = true;
    }
    if (!hitAnything) return background(ray);

    // --- Lighting ---
    Vec3 lightDir = (lightPos - rec.point).normalized();
    double lightDistSq = (lightPos - rec.point).dot(lightPos - rec.point);

    // Ambient
    Vec3 ambient = 0.1 * rec.mat->color;

    // Diffuse
    double diffuse = std::max(0.0, rec.normal.dot(lightDir));

    // Shadow
    double shadow = 1.0;
    Ray shadowRay(rec.point + rec.normal * EPSILON, lightDir);
    HitRecord shadowRec;
    for (const auto& s : scene) {
        if (s.intersect(shadowRay, shadowRec)) {
            if (shadowRec.t * shadowRec.t < lightDistSq) {
                shadow = 0.2;
                break;
            }
        }
    }

    // Specular
    Vec3 viewDir = (ray.origin - rec.point).normalized();
    Vec3 reflectLight = lightDir - 2.0 * rec.normal * rec.normal.dot(lightDir);
    double spec = std::pow(std::max(0.0, viewDir.dot(reflectLight)), rec.mat->shininess);
    Vec3 specular = Vec3(1,1,1) * spec * rec.mat->specular;

    // Local color
    Vec3 local = ambient + rec.mat->color * diffuse * shadow + specular;

    // --- Reflection ---
    Vec3 reflection(0,0,0);
    if (rec.mat->reflectivity > 0.0) {
        Vec3 reflectDir = ray.direction - 2.0 * rec.normal * rec.normal.dot(ray.direction);
        Ray reflectRay(rec.point + rec.normal * EPSILON, reflectDir);
        reflection = trace(reflectRay, scene, lightPos, depth + 1) * rec.mat->reflectivity;
    }

    // Combine correctly
    return local * (1.0 - rec.mat->reflectivity) + reflection;
}

// ----------------------
// Main Render
// ----------------------
int main() {
    constexpr int width  = 800;
    constexpr int height = 600;
    constexpr double aspect = static_cast<double>(width) / height;
    constexpr int samplesPerPixel = 4;

    Camera camera(Vec3(0, 0, -5), 60.0, aspect);
    Vec3 lightPos(5, 10, -3);

    // Scene
    std::vector<Sphere> scene;
    scene.emplace_back(Vec3(0, -0.5, 0), 1.0,   Material(Vec3(1, 0.2, 0.2), 0.1));
    scene.emplace_back(Vec3(1.5, 0, 1),  0.6,   Material(Vec3(0.2, 1, 0.2), 0.0, 0.3, 16));
    scene.emplace_back(Vec3(-1.5, 0, 1), 0.6,   Material(Vec3(0.8, 0.8, 1),  0.5, 0.8, 64));
    scene.emplace_back(Vec3(0, -100.5, 0), 100, Material(Vec3(0.9, 0.9, 0.9), 0.3, 0.4, 24));

    std::ofstream out("raytracer_improved.ppm");
    out << "P3\n" << width << " " << height << "\n" << COLOR_MAX << "\n";

    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            Vec3 color(0,0,0);
            for (int s = 0; s < samplesPerPixel; ++s) {
                double u = (2.0 * (x + dist(gen)) / width  - 1.0);
                double v = (1.0 - 2.0 * (y + dist(gen)) / height);
                Ray ray = camera.generateRay(u, v);
                color += trace(ray, scene, lightPos);
            }
            color = color / samplesPerPixel;

            // Gamma correction
            color.x = std::pow(std::clamp(color.x, 0.0, 1.0), 1.0 / GAMMA);
            color.y = std::pow(std::clamp(color.y, 0.0, 1.0), 1.0 / GAMMA);
            color.z = std::pow(std::clamp(color.z, 0.0, 1.0), 1.0 / GAMMA);

            // Convert to 0-255
            int r = static_cast<int>(color.x * COLOR_MAX + 0.5);
            int g = static_cast<int>(color.y * COLOR_MAX + 0.5);
            int b = static_cast<int>(color.z * COLOR_MAX + 0.5);
            out << r << " " << g << " " << b << "\n";
        }
    }

    out.close();
    std::cout << "Render complete! Saved as raytracer_improved.ppm\n";
    return 0;
}
