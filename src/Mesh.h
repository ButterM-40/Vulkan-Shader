#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

#define GLM_FORCE_RADIANS
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <vulkan/vulkan.h>

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec3 tangent;
    glm::vec2 uv;

    static VkVertexInputBindingDescription bindingDescription() {
        VkVertexInputBindingDescription binding{};
        binding.binding = 0;
        binding.stride = sizeof(Vertex);
        binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
        return binding;
    }

    static std::array<VkVertexInputAttributeDescription, 4> attributeDescriptions() {
        std::array<VkVertexInputAttributeDescription, 4> attrs{};
        attrs[0] = {0, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, position)};
        attrs[1] = {1, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, normal)};
        attrs[2] = {2, 0, VK_FORMAT_R32G32B32_SFLOAT, offsetof(Vertex, tangent)};
        attrs[3] = {3, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(Vertex, uv)};
        return attrs;
    }
};

struct MeshData {
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};

// Generates a unit UV sphere (radius 1, centered at origin) with analytic
// normals/tangents so it can be shaded with normal mapping immediately.
inline MeshData generateUVSphere(uint32_t stacks = 48, uint32_t slices = 48) {
    MeshData mesh;
    mesh.vertices.reserve((stacks + 1) * (slices + 1));

    for (uint32_t i = 0; i <= stacks; ++i) {
        float v = static_cast<float>(i) / static_cast<float>(stacks);
        float phi = v * glm::pi<float>(); // 0 at north pole, pi at south pole

        for (uint32_t j = 0; j <= slices; ++j) {
            float u = static_cast<float>(j) / static_cast<float>(slices);
            float theta = u * 2.0f * glm::pi<float>();

            float sinPhi = std::sin(phi);
            float cosPhi = std::cos(phi);
            float sinTheta = std::sin(theta);
            float cosTheta = std::cos(theta);

            Vertex vert{};
            vert.position = glm::vec3(sinPhi * cosTheta, cosPhi, sinPhi * sinTheta);
            vert.normal = vert.position; // unit sphere: normal == position
            vert.tangent = glm::normalize(glm::vec3(-sinPhi * sinTheta, 0.0f, sinPhi * cosTheta));
            vert.uv = glm::vec2(u, v);
            mesh.vertices.push_back(vert);
        }
    }

    uint32_t rowStride = slices + 1;
    for (uint32_t i = 0; i < stacks; ++i) {
        for (uint32_t j = 0; j < slices; ++j) {
            uint32_t a = i * rowStride + j;
            uint32_t b = a + rowStride;

            mesh.indices.push_back(a);
            mesh.indices.push_back(b);
            mesh.indices.push_back(a + 1);

            mesh.indices.push_back(a + 1);
            mesh.indices.push_back(b);
            mesh.indices.push_back(b + 1);
        }
    }

    return mesh;
}
