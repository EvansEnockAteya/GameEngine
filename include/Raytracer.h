
#ifndef RAYTRACER_H
#define RAYTRACER_H

#include <vector>
#include <cmath>
#include <limits>
#include <algorithm>
#include <random>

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
struct Vec3
{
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
    [[nodiscard]] Vec3 cross(const Vec3& v) const
    {
        return Vec3(y*v.z - z*v.y, z*v.x - x*v.z, x*v.y - y*v.x);
    }
    [[nodiscard]] double length() const            { return std::sqrt(dot(*this)); }
    [[nodiscard]] Vec3 normalized() const
    {
        double len = length();
        if (len < 1e-8) return Vec3(0,0,0);
        return *this / len;
    }
};

[[nodiscard]] inline Vec3 operator*(double s, const Vec3& v) { return v * s; }

// ----------------------
// Ray
// ----------------------
struct Ray
{
    Vec3 origin;
    Vec3 direction;
    Ray(const Vec3& o = Vec3(), const Vec3& d = Vec3(0,0,1))
        : origin(o), direction(d.normalized()) {}
};

// ----------------------
// Material
// ----------------------
struct Material
{
    Vec3  color;
    double reflectivity = 0.0;
    double specular     = 0.5;
    double shininess    = 32.0;

    Material(const Vec3& c = Vec3(1,1,1), double r = 0.0, double s = 0.5, double sh = 32.0)
        : color(c), reflectivity(r), specular(s), shininess(sh) {}
};

// ----------------------
// HitRecord
// ----------------------
struct HitRecord
{
    double t       = INF;
    Vec3  point    = {};
    Vec3  normal   = {};
    const Material* mat = nullptr;
};

// ----------------------
// Sphere
// ----------------------
struct Sphere
{
    Vec3 center;
    double radius;
    Material mat;
    int materialIndex = -1; // index into the shared materials list (UI-side); -1 = no shared material

    Sphere(const Vec3& c = Vec3(), double r = 1.0, const Material& m = Material(), int matIdx = -1)
        : center(c), radius(r), mat(m), materialIndex(matIdx) {}

    [[nodiscard]] bool intersect(const Ray& ray, HitRecord& rec) const
    {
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
        if (t >= rec.t) return false; // not closer than the current closest hit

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
struct Camera
{
    Vec3 pos;
    double fov;
    double aspect;

    Camera(const Vec3& p = Vec3(0,0,-5), double fovDeg = 60.0, double asp = 1.3333)
        : pos(p), aspect(asp)
    {
        fov = std::tan((fovDeg * 0.5) * M_PI / 180.0);
    }

    [[nodiscard]] Ray generateRay(double u, double v) const
    {
        return Ray(pos, Vec3(u * aspect * fov, v * fov, 1.0).normalized());
    }
};

// ----------------------
// Background
// ----------------------
[[nodiscard]] inline Vec3 background(const Ray& ray)
{
    double t = 0.5 * (ray.direction.y + 1.0);
    return (1.0 - t) * Vec3(1,1,1) + t * Vec3(0.5, 0.7, 1.0);
}

// ----------------------
// Trace
// ----------------------
[[nodiscard]] inline Vec3 trace(const Ray& ray, const std::vector<Sphere>& scene, const Vec3& lightPos, int depth = 0)
{
    if (depth > MAX_DEPTH) return background(ray);

    HitRecord rec;
    bool hitAnything = false;
    for (const auto& s : scene)
    {
        if (s.intersect(ray, rec)) hitAnything = true;
    }
    if (!hitAnything) return background(ray);

    Vec3 lightDir = (lightPos - rec.point).normalized();
    double lightDistSq = (lightPos - rec.point).dot(lightPos - rec.point);

    Vec3 ambient = 0.1 * rec.mat->color;
    double diffuse = std::max(0.0, rec.normal.dot(lightDir));

    double shadow = 1.0;
    Ray shadowRay(rec.point + rec.normal * EPSILON, lightDir);
    HitRecord shadowRec;
    for (const auto& s : scene)
    {
        if (s.intersect(shadowRay, shadowRec))
        {
            if (shadowRec.t * shadowRec.t < lightDistSq)
            {
                shadow = 0.2;
                break;
            }
        }
    }

    Vec3 viewDir = (ray.origin - rec.point).normalized();
    Vec3 reflectLight = lightDir - 2.0 * rec.normal * rec.normal.dot(lightDir);
    double spec = std::pow(std::max(0.0, viewDir.dot(reflectLight)), rec.mat->shininess);
    Vec3 specular = Vec3(1,1,1) * spec * rec.mat->specular;

    Vec3 local = ambient + rec.mat->color * diffuse * shadow + specular;

    Vec3 reflection(0,0,0);
    if (rec.mat->reflectivity > 0.0)
    {
        Vec3 reflectDir = ray.direction - 2.0 * rec.normal * rec.normal.dot(ray.direction);
        Ray reflectRay(rec.point + rec.normal * EPSILON, reflectDir);
        reflection = trace(reflectRay, scene, lightPos, depth + 1) * rec.mat->reflectivity;
    }

    return local * (1.0 - rec.mat->reflectivity) + reflection;
}

// ----------------------
// Render function
// ----------------------
inline std::vector<unsigned char> renderImage(int width, int height, const Camera& cam, const std::vector<Sphere>& scene, const Vec3& lightPos, int samples = 4)
{
    static std::mt19937 gen(std::random_device{}());
    static std::uniform_real_distribution<double> dist(0.0, 1.0);

    std::vector<unsigned char> pixels(width * height * 3);

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            Vec3 color;
            for (int s = 0; s < samples; ++s)
            {
                double u = (2.0 * (x + dist(gen)) / width  - 1.0);
                double v = (1.0 - 2.0 * (y + dist(gen)) / height);
                Ray ray = cam.generateRay(u, v);
                color += trace(ray, scene, lightPos);
            }
            color = color / samples;

            color.x = std::pow(std::clamp(color.x, 0.0, 1.0), 1.0 / GAMMA);
            color.y = std::pow(std::clamp(color.y, 0.0, 1.0), 1.0 / GAMMA);
            color.z = std::pow(std::clamp(color.z, 0.0, 1.0), 1.0 / GAMMA);

            int idx = (y * width + x) * 3;
            pixels[idx + 0] = static_cast<unsigned char>(color.x * 255 + 0.5);
            pixels[idx + 1] = static_cast<unsigned char>(color.y * 255 + 0.5);
            pixels[idx + 2] = static_cast<unsigned char>(color.z * 255 + 0.5);
        }
    }
    return pixels;
}

#endif // RAYTRACER_H
