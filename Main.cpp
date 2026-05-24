#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#define TINYGLTF_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_WRITE_IMPLEMENTATION

#include "tinygltf/tiny_gltf.h"

struct Mesh
{
    GLuint VAO;
    GLuint VBO;
    GLuint EBO;

    int indexCount;

    GLenum indexType;
};

std::vector<Mesh> meshes;

glm::vec3 cameraPos(0.0f, 0.0f, 5.0f);

glm::vec3 cameraUp(0.0f, 1.0f, 0.0f);

float fov = 45.0f;

void scroll_callback(
    GLFWwindow* window,
    double xoffset,
    double yoffset)
{
    fov -= (float)yoffset;

    if (fov < 1.0f)
        fov = 1.0f;

    if (fov > 90.0f)
        fov = 90.0f;
}

std::string readFile(const char* path)
{
    std::ifstream file(path);

    std::stringstream buffer;

    buffer << file.rdbuf();

    return buffer.str();
}

GLuint createShaderProgram(
    const char* vertexPath,
    const char* fragmentPath)
{
    std::string vertexCode =
        readFile(vertexPath);

    std::string fragmentCode =
        readFile(fragmentPath);

    const char* vShaderCode =
        vertexCode.c_str();

    const char* fShaderCode =
        fragmentCode.c_str();

    GLuint vertexShader =
        glCreateShader(GL_VERTEX_SHADER);

    glShaderSource(
        vertexShader,
        1,
        &vShaderCode,
        NULL);

    glCompileShader(vertexShader);

    GLuint fragmentShader =
        glCreateShader(GL_FRAGMENT_SHADER);

    glShaderSource(
        fragmentShader,
        1,
        &fShaderCode,
        NULL);

    glCompileShader(fragmentShader);

    GLuint shaderProgram =
        glCreateProgram();

    glAttachShader(
        shaderProgram,
        vertexShader);

    glAttachShader(
        shaderProgram,
        fragmentShader);

    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);

    glDeleteShader(fragmentShader);

    return shaderProgram;
}

glm::vec3 bezierCurve(
    float t,
    glm::vec3 p0,
    glm::vec3 p1,
    glm::vec3 p2,
    glm::vec3 p3)
{
    float u = 1.0f - t;

    float tt = t * t;

    float uu = u * u;

    float uuu = uu * u;

    float ttt = tt * t;

    glm::vec3 point = uuu * p0;

    point += 3.0f * uu * t * p1;

    point += 3.0f * u * tt * p2;

    point += ttt * p3;

    return point;
}

bool loadGLTFModel(
    const std::string& path)
{
    tinygltf::TinyGLTF loader;

    tinygltf::Model model;

    std::string err;
    std::string warn;

    bool ret;

    ret = loader.LoadASCIIFromFile(
        &model,
        &err,
        &warn,
        path);

    if (!warn.empty())
    {
        std::cout
            << "WARN: "
            << warn
            << std::endl;
    }

    if (!err.empty())
    {
        std::cout
            << "ERROR: "
            << err
            << std::endl;
    }

    if (!ret)
    {
        std::cout
            << "NO SE PUDO CARGAR EL MODELO"
            << std::endl;
        return false;
    }

    std::cout
        << "MODELO CARGADO"
        << std::endl;

    for (const auto& mesh : model.meshes)
    {
        for (const auto& primitive : mesh.primitives)
        {
            if (primitive.attributes.find("POSITION")
                == primitive.attributes.end())
            {
                continue;
            }

            const tinygltf::Accessor& posAccessor =
                model.accessors[
                    primitive.attributes.find("POSITION")->second];

            const tinygltf::BufferView& posView =
                model.bufferViews[
                    posAccessor.bufferView];

            const tinygltf::Buffer& posBuffer =
                model.buffers[
                    posView.buffer];

            std::vector<float> vertices;

            const unsigned char* dataPtr =
                posBuffer.data.data() +
                posView.byteOffset +
                posAccessor.byteOffset;

            size_t stride =
                posAccessor.ByteStride(posView);

            if (stride == 0)
            {
                stride = sizeof(float) * 3;
            }

            for (size_t i = 0;
                i < posAccessor.count;
                i++)
            {
                const float* pos =
                    reinterpret_cast<const float*>(
                        dataPtr + stride * i);

                vertices.push_back(pos[0]);
                vertices.push_back(pos[1]);
                vertices.push_back(pos[2]);
            }

            const tinygltf::Accessor& indexAccessor =
                model.accessors[
                    primitive.indices];

            const tinygltf::BufferView& indexView =
                model.bufferViews[
                    indexAccessor.bufferView];

            const tinygltf::Buffer& indexBuffer =
                model.buffers[
                    indexView.buffer];

            GLuint VAO;
            GLuint VBO;
            GLuint EBO;

            glGenVertexArrays(1, &VAO);

            glGenBuffers(1, &VBO);

            glGenBuffers(1, &EBO);

            glBindVertexArray(VAO);

            glBindBuffer(
                GL_ARRAY_BUFFER,
                VBO);

            glBufferData(
                GL_ARRAY_BUFFER,
                vertices.size() *
                sizeof(float),
                vertices.data(),
                GL_STATIC_DRAW);

            glBindBuffer(
                GL_ELEMENT_ARRAY_BUFFER,
                EBO);

            glBufferData(
                GL_ELEMENT_ARRAY_BUFFER,
                indexView.byteLength,
                &indexBuffer.data[
                    indexView.byteOffset +
                        indexAccessor.byteOffset],
                GL_STATIC_DRAW);

            glVertexAttribPointer(
                0,
                3,
                GL_FLOAT,
                GL_FALSE,
                3 * sizeof(float),
                (void*)0);

            glEnableVertexAttribArray(0);

            Mesh newMesh;

            newMesh.VAO = VAO;
            newMesh.VBO = VBO;
            newMesh.EBO = EBO;

            newMesh.indexCount =
                indexAccessor.count;

            if (indexAccessor.componentType
                == TINYGLTF_COMPONENT_TYPE_UNSIGNED_SHORT)
            {
                newMesh.indexType =
                    GL_UNSIGNED_SHORT;
            }
            else if (indexAccessor.componentType
                == TINYGLTF_COMPONENT_TYPE_UNSIGNED_INT)
            {
                newMesh.indexType =
                    GL_UNSIGNED_INT;
            }
            else
            {
                newMesh.indexType =
                    GL_UNSIGNED_BYTE;
            }

            meshes.push_back(newMesh);

            std::cout
                << "Mesh cargado: "
                << newMesh.indexCount
                << " indices"
                << std::endl;
        }
    }

    return true;
}

int main()
{

    glfwInit();

    glfwWindowHint(
        GLFW_CONTEXT_VERSION_MAJOR,
        3);

    glfwWindowHint(
        GLFW_CONTEXT_VERSION_MINOR,
        3);

    glfwWindowHint(
        GLFW_OPENGL_PROFILE,
        GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window =
        glfwCreateWindow(
            1280,
            720,
            "GLTF Viewer",
            NULL,
            NULL);

    if (!window)
    {
        std::cout
            << "ERROR CREANDO VENTANA"
            << std::endl;

        glfwTerminate();

        return -1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGLLoader(
        (GLADloadproc)
        glfwGetProcAddress))
    {
        std::cout
            << "ERROR GLAD"
            << std::endl;

        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    glfwSetScrollCallback(
        window,
        scroll_callback);

    GLuint shaderProgram =
        createShaderProgram(
            "shaders/vertex.glsl",
            "shaders/fragment.glsl");

    int modelLoc =
        glGetUniformLocation(
            shaderProgram,
            "model");

    int viewLoc =
        glGetUniformLocation(
            shaderProgram,
            "view");

    int projectionLoc =
        glGetUniformLocation(
            shaderProgram,
            "projection");

    loadGLTFModel(
        "models/scene.gltf");

    glm::vec3 p0(-4.0f, 2.0f, 4.0f);

    glm::vec3 p1(-2.0f, 4.0f, 0.0f);

    glm::vec3 p2(2.0f, 4.0f, 0.0f);

    glm::vec3 p3(4.0f, 2.0f, 4.0f);

    while (!glfwWindowShouldClose(window))
    {

        glClearColor(
            0.15f,
            0.15f,
            0.2f,
            1.0f);

        glClear(
            GL_COLOR_BUFFER_BIT |
            GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        float t =
            (sin(glfwGetTime() * 0.3f)
                + 1.0f) / 2.0f;

        cameraPos =
            bezierCurve(
                t,
                p0,
                p1,
                p2,
                p3);

        glm::mat4 view =
            glm::lookAt(
                cameraPos,
                glm::vec3(0.0f),
                cameraUp);

        glm::mat4 projection =
            glm::perspective(
                glm::radians(fov),
                1280.0f / 720.0f,
                0.1f,
                100.0f);

        glUniformMatrix4fv(
            viewLoc,
            1,
            GL_FALSE,
            glm::value_ptr(view));

        glUniformMatrix4fv(
            projectionLoc,
            1,
            GL_FALSE,
            glm::value_ptr(projection));

        glm::mat4 model =
            glm::mat4(1.0f);

        model =
            glm::scale(
                model,
                glm::vec3(1.0f));

        glUniformMatrix4fv(
            modelLoc,
            1,
            GL_FALSE,
            glm::value_ptr(model));

        for (auto& mesh : meshes)
        {
            glBindVertexArray(mesh.VAO);

            glDrawElements(
                GL_TRIANGLES,
                mesh.indexCount,
                mesh.indexType,
                (void*)0);
        }

        glfwSwapBuffers(window);

        glfwPollEvents();
    }

    for (auto& mesh : meshes)
    {
        glDeleteVertexArrays(
            1,
            &mesh.VAO);

        glDeleteBuffers(
            1,
            &mesh.VBO);

        glDeleteBuffers(
            1,
            &mesh.EBO);
    }

    glDeleteProgram(shaderProgram);

    glfwTerminate();

    return 0;
}