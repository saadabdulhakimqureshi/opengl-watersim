#pragma once

#include "scene/object.h"

class Cube : public Object
{
public:
    explicit Cube(const glm::vec3 &position);
};
