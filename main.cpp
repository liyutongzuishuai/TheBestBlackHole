#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <cstdlib>
#include <chrono>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

// 🌌 完美的单三角形大算法
const char* vertexShaderSource = R"(
#version 330 core
out vec2 v_TexCoords;
void main() {
    float x = (gl_VertexID == 2) ? 3.0 : -1.0;
    float y = (gl_VertexID == 1) ? 3.0 : -1.0;
    v_TexCoords = vec2(x * 0.5 + 0.5, y * 0.5 + 0.5);
    gl_Position = vec4(x, y, 0.0, 1.0);
}
)";

const char* fragmentShaderSource = R"(
#version 330 core
in vec2 v_TexCoords;
out vec4 FragColor;

uniform sampler2D u_Texture;
uniform vec2 u_Center;
uniform float u_Radius;
uniform float u_Distortion;

void main() {
    vec2 dir = v_TexCoords - u_Center;
    float dist = length(dir);

    if (dist < u_Radius) {
        FragColor = vec4(0.0, 0.0, 0.0, 1.0); // 黑洞中心
    } else {
        float factor = 1.0 - (u_Distortion * (u_Radius / dist));
        vec2 distorted_coords = u_Center + dir * factor;
        vec2 clamped_coords = clamp(distorted_coords, vec2(0.0), vec2(1.0));
        FragColor = texture(u_Texture, clamped_coords);
    }
}
)";

void checkShaderErrors(GLuint shader, std::string type) {
    GLint success;
    char infoLog[1024];
    if (type != "PROGRAM") {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success) {
            glGetShaderInfoLog(shader, 1024, NULL, infoLog);
            std::cerr << "❌ 着色器编译错误 (" << type << "):\n" << infoLog << std::endl;
        }
    } else {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success) {
            glGetProgramInfoLog(shader, 1024, NULL, infoLog);
            std::cerr << "❌ 着色器链接错误:\n" << infoLog << std::endl;
        }
    }
}

int main() {
    if (!glfwInit()) return -1;
    std::cout << "✅ GLFW 初始化成功。" << std::endl;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_DECORATED, GLFW_FALSE);           
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, GLFW_TRUE); 

    // 🌟 允许鼠标穿过窗口点击后面的应用（如果需要完全当背景，可以开启，这里先注释掉）
    // glfwWindowHint(GLFW_MOUSE_PASSTHROUGH, GLFW_TRUE);

    GLFWmonitor* primary = glfwGetPrimaryMonitor();
    int screenWidth = 1920, screenHeight = 1080;
    if (primary) {
        const GLFWvidmode* mode = glfwGetVideoMode(primary);
        if (mode) {
            screenWidth = mode->width;
            screenHeight = mode->height;
        }
    }

    GLFWwindow* window = glfwCreateWindow(screenWidth, screenHeight, "niri-blackhole-cpp", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    std::cout << "✅ GLFW 窗口创建成功。" << std::endl;
    glfwMakeContextCurrent(window);

    glewExperimental = GL_TRUE;
    glewInit(); 

    // 📸 调用 grim 截取屏幕
    std::cout << "📸 正在调用 grim 截取屏幕..." << std::endl;
    int screenshot_status = std::system("grim /tmp/niri_bh.png");
    std::cout << "📸 截图指令执行返回码: " << screenshot_status << std::endl;
    
    stbi_set_flip_vertically_on_load(true);
    int imgWidth, imgHeight, channels;
    unsigned char* imgData = stbi_load("/tmp/niri_bh.png", &imgWidth, &imgHeight, &channels, 4);
    
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    
    if (imgData) {
        std::cout << "✅ 成功加载截图纹理尺寸: " << imgWidth << "x" << imgHeight << std::endl;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, imgWidth, imgHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, imgData);
        stbi_image_free(imgData);
    } else {
        std::cout << "⚠️ 无法读取截图文件，启用红色调试背景。" << std::endl;
        unsigned char redFallback[16] = {
            255, 0, 0, 255,  255, 0, 0, 255,
            255, 0, 0, 255,  255, 0, 0, 255
        };
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 2, 2, 0, GL_RGBA, GL_UNSIGNED_BYTE, redFallback);
    }

    // 编译与链接着色器
    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);
    glCompileShader(vertexShader);
    checkShaderErrors(vertexShader, "VERTEX");

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);
    glCompileShader(fragmentShader);
    checkShaderErrors(fragmentShader, "FRAGMENT");

    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);
    checkShaderErrors(shaderProgram, "PROGRAM");

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLuint vao;
    glGenVertexArrays(1, &vao);
    glBindVertexArray(vao);

    GLint uCenterLoc = glGetUniformLocation(shaderProgram, "u_Center");
    GLint uRadiusLoc = glGetUniformLocation(shaderProgram, "u_Radius");
    GLint uDistortionLoc = glGetUniformLocation(shaderProgram, "u_Distortion");

    std::cout << "🚀 开始进入渲染主循环（鼠标追踪模式已开启）..." << std::endl;

    while (!glfwWindowShouldClose(window)) {
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, true);
        }

        // 1. 获取当前窗口的实际平铺尺寸
        int displayWidth, displayHeight;
        glfwGetFramebufferSize(window, &displayWidth, &displayHeight);
        glViewport(0, 0, displayWidth, displayHeight);

        // 2. 🪐 获取鼠标当前在窗口内的像素坐标
        double mouseX, mouseY;
        glfwGetCursorPos(window, &mouseX, &mouseY);

        // 3. 📐 关键一步：将鼠标坐标转换为 OpenGL 的 0.0~1.0 纹理坐标系（反转 Y 轴）
        float centerX = static_cast<float>(mouseX) / static_cast<float>(displayWidth);
        float centerY = 1.0f - (static_cast<float>(mouseY) / static_cast<float>(displayHeight));

        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shaderProgram);
        
        // 传递鼠标转换后的中心点
        glUniform2f(uCenterLoc, centerX, centerY);
        glUniform1f(uRadiusLoc, 0.08f);       // 黑洞视界半径
        glUniform1f(uDistortionLoc, 0.6f);    // 扭曲强度

        glBindTexture(GL_TEXTURE_2D, texture);
        glDrawArrays(GL_TRIANGLES, 0, 3);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &vao);
    glDeleteTextures(1, &texture);
    glDeleteProgram(shaderProgram);
    glfwTerminate();
    std::cout << "👋 程序安全退出。" << std::endl;
    return 0;
}
