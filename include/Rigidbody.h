
#pragma once

#include "Vec3.h"

namespace RT
{
    // Attaching a Rigidbody to a SceneObject makes it dynamic: it falls
    // under gravity and pushes/gets pushed by things it collides with.
    // Objects with no Rigidbody (the default) are treated as immovable,
    // infinite-mass geometry — e.g. the ground Plane.
    struct Rigidbody
    {
        Vec3  Velocity{ 0.0f, 0.0f, 0.0f };
        float Mass        = 1.0f;
        float Restitution = 0.4f;  // 0 = no bounce, 1 = perfectly elastic
        float Drag        = 0.02f; // fraction of velocity damped per second
    };
}
