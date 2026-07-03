#pragma once

#define GLM_FORCE_RADIANS
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

// Simple mouse-driven orbit camera: drag to rotate, scroll to zoom.
class OrbitCamera {
public:
    void orbit(float deltaYaw, float deltaPitch) {
        yaw += deltaYaw;
        pitch = glm::clamp(pitch + deltaPitch, -1.5f, 1.5f);
    }

    void zoom(float delta) {
        distance = glm::clamp(distance - delta, 1.0f, 20.0f);
    }

    glm::vec3 position() const {
        return target + distance * glm::vec3(
            std::cos(pitch) * std::sin(yaw),
            std::sin(pitch),
            std::cos(pitch) * std::cos(yaw));
    }

    glm::mat4 viewMatrix() const {
        return glm::lookAt(position(), target, glm::vec3(0.0f, 1.0f, 0.0f));
    }

    glm::mat4 projectionMatrix(float aspect) const {
        glm::mat4 proj = glm::perspective(glm::radians(fovDegrees), aspect, nearPlane, farPlane);
        proj[1][1] *= -1.0f; // Vulkan clip space has inverted Y compared to OpenGL
        return proj;
    }

    glm::vec3 target{0.0f, 0.0f, 0.0f};
    float distance = 4.0f;
    float yaw = 0.0f;
    float pitch = 0.3f;
    float fovDegrees = 45.0f;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;
};
