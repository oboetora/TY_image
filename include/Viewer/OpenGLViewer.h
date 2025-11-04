#pragma once

#define SDL_MAIN_HANDLED
#include <glad/glad.h>
#include <SDL2/SDL.h>


struct ViewerContext {
    SDL_Window* window;
    SDL_GLContext context;
    GLuint shaderProgram;
    GLuint VAO, VBO, EBO;
    GLuint textureID;
};

class OpenGLViewer {
    ViewerContext* m_ctx;

    int width = 0.0;
    int height = 0.0;

    uint16_t* m_pixeldata = nullptr;
    float m_minVal = 0.0f;
    float m_maxVal = 1023.0f / 65535.0f;
    float m_fps = 60.0f;
    int m_byteperpixel = 2;
    bool m_running = true;
    bool m_eventLoopRunning = false;
    bool m_renderLoopRunning = false;

    int m_width;
    int m_height;
    int m_numpixels;

    GLenum m_internalFormat = GL_R16; 
    GLenum m_dataFormat = GL_RED;

public:
    OpenGLViewer(ViewerContext* _ctx, LTSCameraSubsystem * _camera, LTSImageHdr hdr, int byteperpixel);

    void SetContrast(float minVal, float maxVal);
    void SetBytePerPixel(int byteperpixel);

    bool StartViewer();
    void Shutdown();

private:
    bool Initialize();
    void ConvertData(const byte* data);
    bool Render(const byte* image_data);
    void RenderLoop();
    void SDLEventLoop();
    void Close();
};


