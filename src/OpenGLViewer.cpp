#include "Viewer/OpenGLViewer.h"
#include "Logger.h" // ★ロガーをインクルード
#include <fstream>
#include <sstream>
#include <thread>   // ★std::this_thread::get_id() のために追加

// OpenGLエラーチェック用のヘルパー関数 (ロガー使用)
void checkGlError(const char* checkpoint) {
    GLenum err;
    while ((err = glGetError()) != GL_NO_ERROR) {
        std::string error_msg = "OpenGL Error at " + std::string(checkpoint) + ": " + std::to_string(err);
        Logger::GetInstance().Log(error_msg);
    }
}


GLuint compileShader(const char* shaderPath, GLenum type) {
    GLuint shader = glCreateShader(type);
    std::ifstream file(shaderPath, std::ios::in);
    if (!file.is_open()) {
        Logger::GetInstance().Log("ERROR::SHADER::FILE_NOT_FOUND: " + std::string(shaderPath));
        return 0;
    }
    std::stringstream stream;
    stream << file.rdbuf();
    file.close();
    std::string code = stream.str();
    const char* source = code.c_str();
    glShaderSource(shader, 1, &source, NULL);
    glCompileShader(shader);
    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, NULL, infoLog);
        std::string error_msg = "ERROR::SHADER::COMPILATION_FAILED: " + std::string(shaderPath) + "\n" + infoLog;
        Logger::GetInstance().Log(error_msg);
        return 0;
    }
    return shader;
}

GLuint createShaderProgram(const char* vsPath, const char* fsPath) {
    GLuint vs = compileShader(vsPath, GL_VERTEX_SHADER);
    GLuint fs = compileShader(fsPath, GL_FRAGMENT_SHADER);
    if (vs == 0 || fs == 0) return 0;
    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    int success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char infoLog[512];
        glGetProgramInfoLog(program, 512, NULL, infoLog);
        std::string error_msg = "ERROR::SHADER::PROGRAM::LINKING_FAILED\n" + std::string(infoLog);
        Logger::GetInstance().Log(error_msg);
        return 0;
    }
    glDeleteShader(vs);
    glDeleteShader(fs);
    return program;
}


OpenGLViewer::OpenGLViewer(ViewerContext* _ctx, LTSCameraSubsystem* _camera, LTSImageHdr hdr, int byteperpixel) {
    m_ctx = _ctx;
    m_camera = _camera;
    m_hdr = hdr, m_byteperpixel = byteperpixel;
    m_width = hdr.GetWidth();
    m_height = hdr.GetHeight();
    m_numpixels = m_width * m_height;
    m_pixeldata = new uint16_t[m_numpixels];
    for (int i = 0; i < m_numpixels; i++) {
        m_pixeldata[i] = 500;
    }
    m_minVal = 0.0f;
    m_maxVal = 1023.0f / 65535.0f;
    // 注: スレッド管理はオリジナルのコードに戻していますが、安全な終了処理のためには
    // 以前提案したstd::atomicやjoin()を使った方法が依然として推奨されます。
}

bool OpenGLViewer::StartViewer() {
    Logger::GetInstance().Log("StartViewer called.");
    if (!Initialize()) {
        Logger::GetInstance().Log("FATAL: OpenGLViewer initialization failed. Viewer not started.");
        m_running = false;
        return false;
    }
    Logger::GetInstance().Log("Releasing OpenGL context from main thread.");
    SDL_GL_MakeCurrent(m_ctx->window, nullptr);
    m_running = true;
    Logger::GetInstance().Log("Initialization successful. Starting threads.");
    std::thread eventThread(&OpenGLViewer::SDLEventLoop, this);
    std::thread renderThread(&OpenGLViewer::RenderLoop, this);
    eventThread.detach();
    renderThread.detach();
    return true;
}

void OpenGLViewer::Shutdown() {
    Logger::GetInstance().Log("Shutdown called.");
    m_running = false;
    while (m_eventLoopRunning || m_renderLoopRunning) {
        SDL_Delay(10);
    }
    Close();
    Logger::GetInstance().Log("Shutdown complete.");
}

void OpenGLViewer::RenderLoop() {
    std::stringstream ss;
    ss << "RenderLoop started on thread ID: " << std::this_thread::get_id();
    Logger::GetInstance().Log(ss.str());

    if (SDL_GL_MakeCurrent(m_ctx->window, m_ctx->context) != 0) {
        Logger::GetInstance().Log("FATAL: SDL_GL_MakeCurrent FAILED in RenderLoop: " + std::string(SDL_GetError()));
        m_renderLoopRunning = false;
        return;
    }
    Logger::GetInstance().Log("RenderLoop started.");
    LTSImage img(&m_hdr);
    m_renderLoopRunning = true;
    while (m_running) {
        if (m_camera->GetDisplayFrame(img)) {
            Render(img.GetDataPtr());
        }
        SDL_Delay(16);
    }
    m_renderLoopRunning = false;
    Logger::GetInstance().Log("RenderLoop finished.");
}

void OpenGLViewer::SDLEventLoop() {
    Logger::GetInstance().Log("SDLEventLoop started.");
    SDL_Event event;
    m_eventLoopRunning = true;
    while (m_running) {
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_QUIT) {
                m_running = false;
            }
        }
        SDL_Delay(5);
    }
    m_eventLoopRunning = false;
    Logger::GetInstance().Log("SDLEventLoop finished.");
}

bool OpenGLViewer::Initialize() {
    Logger::GetInstance().Log("Initializing SDL and OpenGL...");
    SDL_Init(SDL_INIT_VIDEO);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    m_ctx->window = SDL_CreateWindow("SSG Viewer", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 800, 600, SDL_WINDOW_OPENGL);
    if (!m_ctx->window) {
        Logger::GetInstance().Log("SDL_CreateWindow error: " + std::string(SDL_GetError()));
        return false;
    }
    m_ctx->context = SDL_GL_CreateContext(m_ctx->window);
    if (!m_ctx->context) {
        Logger::GetInstance().Log("SDL_GL_CreateContext error: " + std::string(SDL_GetError()));
        return false;
    }
    if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
        Logger::GetInstance().Log("Failed to initialize GLAD");
        return false;
    }
    glViewport(0, 0, 800, 600);
    Logger::GetInstance().Log("SDL and GLAD initialized successfully.");

    m_ctx->shaderProgram = createShaderProgram("shaders/image.vert", "shaders/image.frag");
    checkGlError("createShaderProgram");
    if (m_ctx->shaderProgram == 0) return false;
    Logger::GetInstance().Log("Shader program created successfully.");

    float vertices[] = {
         1.0f,  1.0f, 0.0f,   1.0f, 1.0f, // TexCoords
         1.0f, -1.0f, 0.0f,   1.0f, 0.0f,
        -1.0f, -1.0f, 0.0f,   0.0f, 0.0f,
        -1.0f,  1.0f, 0.0f,   0.0f, 1.0f
    };
    unsigned int indices[] = { 0, 1, 3, 1, 2, 3 };
    glGenVertexArrays(1, &m_ctx->VAO);
    glGenBuffers(1, &m_ctx->VBO);
    glGenBuffers(1, &m_ctx->EBO);
    glBindVertexArray(m_ctx->VAO);

    glBindBuffer(GL_ARRAY_BUFFER, m_ctx->VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ctx->EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    // 位置属性
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    // テクスチャ座標属性
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glGenTextures(1, &m_ctx->textureID);
    glBindTexture(GL_TEXTURE_2D, m_ctx->textureID);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    m_internalFormat = GL_R16;
    m_dataFormat = GL_RED;

    // 初期テクスチャを生成
    glTexImage2D(GL_TEXTURE_2D, 0, m_internalFormat, m_width, m_height, 0, m_dataFormat, GL_UNSIGNED_SHORT, m_pixeldata);
    checkGlError("Initial glTexImage2D");

    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0); // 念のためテクスチャもバインド解除

    Logger::GetInstance().Log("VAO, VBO, and Texture setup complete.");
    return true;
}

bool OpenGLViewer::Render(const byte* image_data) {
    std::stringstream ss;
    ss << "Render function on thread ID: " << std::this_thread::get_id();

    glClearColor(0.0f, 0.0f, 0.0f, 1.0f); // 背景は黒に戻す
    glClear(GL_COLOR_BUFFER_BIT);
    checkGlError("glClear");

    ConvertData(image_data);

    glBindTexture(GL_TEXTURE_2D, m_ctx->textureID);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, m_width, m_height, m_dataFormat, GL_UNSIGNED_SHORT, m_pixeldata);
    checkGlError("glTexSubImage2D");

    glUseProgram(m_ctx->shaderProgram);

    glUniform1f(glGetUniformLocation(m_ctx->shaderProgram, "u_minVal"), m_minVal);
    glUniform1f(glGetUniformLocation(m_ctx->shaderProgram, "u_maxVal"), m_maxVal);
    glUniform1i(glGetUniformLocation(m_ctx->shaderProgram, "u_channels"), 1);
    glUniform1i(glGetUniformLocation(m_ctx->shaderProgram, "u_texture"), 0);
    glUniform1i(glGetUniformLocation(m_ctx->shaderProgram, "screenTexture"), 0);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_ctx->textureID);

    glBindVertexArray(m_ctx->VAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

    SDL_GL_SwapWindow(m_ctx->window);
    return true;
}

void OpenGLViewer::Close() {
    Logger::GetInstance().Log("Close called. Deleting OpenGL resources.");
    // クリーンアップ処理にもコンテキストが必要
    SDL_GL_MakeCurrent(m_ctx->window, m_ctx->context);
    glDeleteVertexArrays(1, &m_ctx->VAO);
    glDeleteBuffers(1, &m_ctx->VBO);
    glDeleteBuffers(1, &m_ctx->EBO);
    glDeleteProgram(m_ctx->shaderProgram);
    // glDeleteTextures(1, &m_ctx->textureID); // テクスチャは使っていないのでコメントアウト
    SDL_GL_DeleteContext(m_ctx->context);
    SDL_DestroyWindow(m_ctx->window);
    SDL_Quit();
    Logger::GetInstance().Log("Resources deleted.");
}

// ConvertDataは現在使われていないので、そのまま
void OpenGLViewer::ConvertData(const byte* data) {
    for (int i = 0; i < m_numpixels; ++i) {
        m_pixeldata[i] = (static_cast<uint16_t>(data[i * 2 + 1]) << 8) | data[i * 2];
    }
}












