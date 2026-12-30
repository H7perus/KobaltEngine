#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION

#include "ModelLoad.h"

#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/quaternion.hpp"
#include "glm/gtc/type_ptr.hpp"

#include <cstdio>
#include <cstring>
#include <utility>

// Temporary: flattens a whole glTF scene into one mesh. Goes away once we have our own file format.
namespace
{
// glTF is Y up, we are Z up
glm::vec3 ToEngineAxes(const glm::vec3& v)
{
    return glm::vec3(-v.x, v.z, v.y);
}

glm::mat4 LocalTransform(const tinygltf::Node& node)
{
    if (node.matrix.size() == 16)
        return glm::mat4(glm::make_mat4(node.matrix.data()));

    glm::mat4 transform(1.f);
    if (node.translation.size() == 3)
        transform = glm::translate(transform, glm::vec3(glm::make_vec3(node.translation.data())));
    if (node.rotation.size() == 4) // stored as x, y, z, w
        transform *= glm::mat4_cast(glm::quat(float(node.rotation[3]), float(node.rotation[0]),
                                              float(node.rotation[1]), float(node.rotation[2])));
    if (node.scale.size() == 3)
        transform = glm::scale(transform, glm::vec3(glm::make_vec3(node.scale.data())));
    return transform;
}

const unsigned char* AccessorData(const tinygltf::Model& model, const tinygltf::Accessor& accessor)
{
    const auto& bufferView = model.bufferViews[accessor.bufferView];
    return model.buffers[bufferView.buffer].data.data() + bufferView.byteOffset + accessor.byteOffset;
}

// Empty if the attribute is missing or not stored as plain floats
template <class V>
std::vector<V> ReadAttribute(const tinygltf::Model& model, const tinygltf::Primitive& primitive, const char* name)
{
    std::vector<V> values;

    auto it = primitive.attributes.find(name);
    if (it == primitive.attributes.end())
        return values;

    const auto& accessor = model.accessors[it->second];
    if (accessor.bufferView < 0 || accessor.componentType != TINYGLTF_COMPONENT_TYPE_FLOAT)
        return values;

    const unsigned char* data   = AccessorData(model, accessor);
    const size_t         stride = accessor.ByteStride(model.bufferViews[accessor.bufferView]);

    values.resize(accessor.count);
    for (size_t i = 0; i < accessor.count; ++i)
        std::memcpy(&values[i], data + i * stride, sizeof(V));
    return values;
}

std::vector<u32> ReadIndices(const tinygltf::Model& model, const tinygltf::Primitive& primitive, size_t vertexCount)
{
    std::vector<u32> indices;

    if (primitive.indices < 0) // not indexed: every three vertices are a triangle
    {
        indices.resize(vertexCount);
        for (size_t i = 0; i < vertexCount; ++i)
            indices[i] = u32(i);
        return indices;
    }

    const auto&          accessor = model.accessors[primitive.indices];
    const unsigned char* data     = AccessorData(model, accessor);

    indices.resize(accessor.count);
    for (size_t i = 0; i < accessor.count; ++i)
    {
        switch (accessor.componentType)
        {
        case TINYGLTF_COMPONENT_TYPE_UNSIGNED_BYTE:
            indices[i] = data[i];
            break;
        case TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT:
            indices[i] = reinterpret_cast<const uint16_t*>(data)[i];
            break;
        case TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT:
            indices[i] = reinterpret_cast<const uint32_t*>(data)[i];
            break;
        }
    }
    return indices;
}

void AddPrimitive(const tinygltf::Model& model, const tinygltf::Primitive& primitive, const glm::mat4& transform,
                  RenderMesh& result)
{
    if (primitive.mode != TINYGLTF_MODE_TRIANGLES)
        return;

    const auto positions = ReadAttribute<glm::vec3>(model, primitive, "POSITION");
    if (positions.empty())
        return;

    const auto normals = ReadAttribute<glm::vec3>(model, primitive, "NORMAL");
    const auto uvs     = ReadAttribute<glm::vec2>(model, primitive, "TEXCOORD_0");

    RenderPrimitive& out = result.primitives.emplace_back();

    if (primitive.material >= 0)
        out.materialName = model.materials[primitive.material].name;

    out.pos.reserve(positions.size());
    for (const glm::vec3& position : positions)
        out.pos.push_back(ToEngineAxes(glm::vec3(transform * glm::vec4(position, 1.f))));

    // Always the same layout, the renderer relies on it. Missing attributes stay zero.
    constexpr u32 stride = 5;
    out.attributes.push_back({"NORMAL", 0u, 3u});
    out.attributes.push_back({"TEXCOORD_0", 3u, 2u});
    out.attrib.resize(positions.size() * stride, 0.f);

    const glm::mat3 normalTransform = glm::transpose(glm::inverse(glm::mat3(transform)));
    for (size_t i = 0; i < normals.size(); ++i)
    {
        const glm::vec3 normal = ToEngineAxes(glm::normalize(normalTransform * normals[i]));
        std::memcpy(&out.attrib[i * stride], &normal, sizeof(normal));
    }
    for (size_t i = 0; i < uvs.size(); ++i)
        std::memcpy(&out.attrib[i * stride + 3], &uvs[i], sizeof(uvs[i]));

    out.indices = ReadIndices(model, primitive, positions.size());

    // a mirroring transform turns the triangles inside out
    if (glm::determinant(glm::mat3(transform)) < 0.f)
    {
        for (size_t i = 0; i + 2 < out.indices.size(); i += 3)
            std::swap(out.indices[i + 1], out.indices[i + 2]);
    }
}

void AddNode(const tinygltf::Model& model, int nodeIndex, const glm::mat4& parentTransform, RenderMesh& result)
{
    const tinygltf::Node& node      = model.nodes[nodeIndex];
    const glm::mat4       transform = parentTransform * LocalTransform(node);

    if (node.mesh >= 0)
    {
        for (const auto& primitive : model.meshes[node.mesh].primitives)
            AddPrimitive(model, primitive, transform, result);
    }

    for (int child : node.children)
        AddNode(model, child, transform, result);
}
} // namespace

std::optional<RenderMesh> LoadGLTFAsRenderMesh(std::string path)
{
    tinygltf::Model    model;
    tinygltf::TinyGLTF loader;
    std::string        error;
    std::string        warn;

    if (!loader.LoadASCIIFromFile(&model, &error, &warn, path) || model.scenes.empty())
    {
        std::printf("Could not load %s: %s\n", path.c_str(), error.c_str());
        return std::nullopt;
    }

    RenderMesh result;

    const auto& scene = model.scenes[model.defaultScene >= 0 ? model.defaultScene : 0];
    for (int node : scene.nodes)
        AddNode(model, node, glm::mat4(1.f), result);

    return result;
}
