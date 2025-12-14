#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <string>
#include <vector>
#include <array>
#include <chrono>
#include <cmath>
#include "supportheader.h"
#include "gl_shader_display.h"
#include "camera.h"
#include "hittable.h"
#include "hittable_list.h"
#include "sphere.h"
#include "material.h"
#include "color.h"
#include "stb_image.h"
#include "quad.h"
#include "image_texture.h"
#include "checker_texture.h"
#include "obj_loader.h"
#include "bvh.h"
#include "cylinder.h"
#ifdef USE_VULKAN
#include "vk_raytracer.h"
#endif

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <string>
#include <vector>
#include <chrono>
#include <thread>
#include <cmath>
#include <algorithm>

#ifndef APIENTRY
#define APIENTRY __stdcall
#endif




// Minimal GL typedefs and enums to avoid depending on glext.h
typedef char GLchar;
typedef ptrdiff_t GLsizeiptr;

#ifndef GL_COMPILE_STATUS
#define GL_COMPILE_STATUS 0x8B81
#endif
#ifndef GL_LINK_STATUS
#define GL_LINK_STATUS 0x8B82
#endif
#ifndef GL_VERTEX_SHADER
#define GL_VERTEX_SHADER 0x8B31
#endif
#ifndef GL_FRAGMENT_SHADER
#define GL_FRAGMENT_SHADER 0x8B30
#endif
#ifndef GL_ARRAY_BUFFER
#define GL_ARRAY_BUFFER 0x8892
#endif
#ifndef GL_STATIC_DRAW
#define GL_STATIC_DRAW 0x88E4
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0 0x84C0
#endif
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

typedef GLuint (APIENTRY * PFNGLCREATEPROGRAMPROC)(void);
typedef GLuint (APIENTRY * PFNGLCREATESHADERPROC)(GLenum type);
typedef void   (APIENTRY * PFNGLSHADERSOURCEPROC)(GLuint shader, GLsizei count, const GLchar* const* string, const GLint* length);
typedef void   (APIENTRY * PFNGLCOMPILESHADERPROC)(GLuint shader);
typedef void   (APIENTRY * PFNGLGETSHADERIVPROC)(GLuint shader, GLenum pname, GLint* params);
typedef void   (APIENTRY * PFNGLGETSHADERINFOLOGPROC)(GLuint shader, GLsizei bufSize, GLsizei* length, GLchar* infoLog);
typedef void   (APIENTRY * PFNGLATTACHSHADERPROC)(GLuint program, GLuint shader);
typedef void   (APIENTRY * PFNGLLINKPROGRAMPROC)(GLuint program);
typedef void   (APIENTRY * PFNGLGETPROGRAMIVPROC)(GLuint program, GLenum pname, GLint* params);
typedef void   (APIENTRY * PFNGLGETPROGRAMINFOLOGPROC)(GLuint program, GLsizei bufSize, GLsizei* length, GLchar* infoLog);
typedef void   (APIENTRY * PFNGLUSEPROGRAMPROC)(GLuint program);
typedef void   (APIENTRY * PFNGLDELETEPROGRAMPROC)(GLuint program);
typedef void   (APIENTRY * PFNGLDELETESHADERPROC)(GLuint shader);
typedef GLint  (APIENTRY * PFNGLGETUNIFORMLOCATIONPROC)(GLuint program, const GLchar* name);
typedef void   (APIENTRY * PFNGLUNIFORM1IPROC)(GLint location, GLint v0);
typedef void   (APIENTRY * PFNGLUNIFORM1FPROC)(GLint location, GLfloat v0);
typedef void   (APIENTRY * PFNGLUNIFORM2FPROC)(GLint location, GLfloat v0, GLfloat v1);
typedef void   (APIENTRY * PFNGLGENVERTEXARRAYSPROC)(GLsizei n, GLuint* arrays);
typedef void   (APIENTRY * PFNGLBINDVERTEXARRAYPROC)(GLuint array);
typedef void   (APIENTRY * PFNGLGENBUFFERSPROC)(GLsizei n, GLuint* buffers);
typedef void   (APIENTRY * PFNGLBINDBUFFERPROC)(GLenum target, GLuint buffer);
typedef void   (APIENTRY * PFNGLBUFFERDATAPROC)(GLenum target, GLsizeiptr size, const void* data, GLenum usage);
typedef void   (APIENTRY * PFNGLVERTEXATTRIBPOINTERPROC)(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer);
typedef void   (APIENTRY * PFNGLENABLEVERTEXATTRIBARRAYPROC)(GLuint index);
typedef void   (APIENTRY * PFNGLACTIVETEXTUREPROC)(GLenum texture);
typedef void   (APIENTRY * PFNGLDELETEBUFFERSPROC)(GLsizei n, const GLuint* buffers);
typedef void   (APIENTRY * PFNGLDELETEVERTEXARRAYSPROC)(GLsizei n, const GLuint* arrays);
typedef void   (APIENTRY * PFNGLBINDATTRIBLOCATIONPROC)(GLuint program, GLuint index, const GLchar* name);

static PFNGLCREATEPROGRAMPROC         glCreateProgram_ = nullptr;
static PFNGLCREATESHADERPROC          glCreateShader_ = nullptr;
static PFNGLSHADERSOURCEPROC          glShaderSource_ = nullptr;
static PFNGLCOMPILESHADERPROC         glCompileShader_ = nullptr;
static PFNGLGETSHADERIVPROC           glGetShaderiv_ = nullptr;
static PFNGLGETSHADERINFOLOGPROC      glGetShaderInfoLog_ = nullptr;
static PFNGLATTACHSHADERPROC          glAttachShader_ = nullptr;
static PFNGLLINKPROGRAMPROC           glLinkProgram_ = nullptr;
static PFNGLGETPROGRAMIVPROC          glGetProgramiv_ = nullptr;
static PFNGLGETPROGRAMINFOLOGPROC     glGetProgramInfoLog_ = nullptr;
static PFNGLUSEPROGRAMPROC            glUseProgram_ = nullptr;
static PFNGLDELETEPROGRAMPROC         glDeleteProgram_ = nullptr;
static PFNGLDELETESHADERPROC          glDeleteShader_ = nullptr;
static PFNGLGETUNIFORMLOCATIONPROC    glGetUniformLocation_ = nullptr;
static PFNGLUNIFORM1IPROC             glUniform1i_ = nullptr;
static PFNGLUNIFORM1FPROC             glUniform1f_ = nullptr;
static PFNGLUNIFORM2FPROC             glUniform2f_ = nullptr;
static PFNGLGENVERTEXARRAYSPROC       glGenVertexArrays_ = nullptr;
static PFNGLBINDVERTEXARRAYPROC       glBindVertexArray_ = nullptr;
static PFNGLGENBUFFERSPROC            glGenBuffers_ = nullptr;
static PFNGLBINDBUFFERPROC            glBindBuffer_ = nullptr;
static PFNGLBUFFERDATAPROC            glBufferData_ = nullptr;
static PFNGLVERTEXATTRIBPOINTERPROC   glVertexAttribPointer_ = nullptr;
static PFNGLENABLEVERTEXATTRIBARRAYPROC glEnableVertexAttribArray_ = nullptr;
static PFNGLACTIVETEXTUREPROC         glActiveTexture_ = nullptr;
static PFNGLDELETEBUFFERSPROC         glDeleteBuffers_ = nullptr;
static PFNGLDELETEVERTEXARRAYSPROC    glDeleteVertexArrays_ = nullptr;
static PFNGLBINDATTRIBLOCATIONPROC    glBindAttribLocation_ = nullptr;

static void* load_gl_proc(const char* name) {
    void* p = (void*)wglGetProcAddress(name);
    if (!p) {
        HMODULE module = LoadLibraryA("opengl32.dll");
        if (module) p = (void*)GetProcAddress(module, name);
    }
    return p;
}

static bool load_gl_functions() {
    glCreateProgram_ = (PFNGLCREATEPROGRAMPROC)load_gl_proc("glCreateProgram");
    glCreateShader_  = (PFNGLCREATESHADERPROC)load_gl_proc("glCreateShader");
    glShaderSource_  = (PFNGLSHADERSOURCEPROC)load_gl_proc("glShaderSource");
    glCompileShader_ = (PFNGLCOMPILESHADERPROC)load_gl_proc("glCompileShader");
    glGetShaderiv_   = (PFNGLGETSHADERIVPROC)load_gl_proc("glGetShaderiv");
    glGetShaderInfoLog_ = (PFNGLGETSHADERINFOLOGPROC)load_gl_proc("glGetShaderInfoLog");
    glAttachShader_  = (PFNGLATTACHSHADERPROC)load_gl_proc("glAttachShader");
    glLinkProgram_   = (PFNGLLINKPROGRAMPROC)load_gl_proc("glLinkProgram");
    glGetProgramiv_  = (PFNGLGETPROGRAMIVPROC)load_gl_proc("glGetProgramiv");
    glGetProgramInfoLog_ = (PFNGLGETPROGRAMINFOLOGPROC)load_gl_proc("glGetProgramInfoLog");
    glUseProgram_    = (PFNGLUSEPROGRAMPROC)load_gl_proc("glUseProgram");
    glDeleteProgram_ = (PFNGLDELETEPROGRAMPROC)load_gl_proc("glDeleteProgram");
    glDeleteShader_  = (PFNGLDELETESHADERPROC)load_gl_proc("glDeleteShader");
    glGetUniformLocation_ = (PFNGLGETUNIFORMLOCATIONPROC)load_gl_proc("glGetUniformLocation");
    glUniform1i_     = (PFNGLUNIFORM1IPROC)load_gl_proc("glUniform1i");
    glUniform1f_     = (PFNGLUNIFORM1FPROC)load_gl_proc("glUniform1f");
    glUniform2f_     = (PFNGLUNIFORM2FPROC)load_gl_proc("glUniform2f");
    glGenVertexArrays_ = (PFNGLGENVERTEXARRAYSPROC)load_gl_proc("glGenVertexArrays");
    glBindVertexArray_ = (PFNGLBINDVERTEXARRAYPROC)load_gl_proc("glBindVertexArray");
    glGenBuffers_    = (PFNGLGENBUFFERSPROC)load_gl_proc("glGenBuffers");
    glBindBuffer_    = (PFNGLBINDBUFFERPROC)load_gl_proc("glBindBuffer");
    glBufferData_    = (PFNGLBUFFERDATAPROC)load_gl_proc("glBufferData");
    glVertexAttribPointer_ = (PFNGLVERTEXATTRIBPOINTERPROC)load_gl_proc("glVertexAttribPointer");
    glEnableVertexAttribArray_ = (PFNGLENABLEVERTEXATTRIBARRAYPROC)load_gl_proc("glEnableVertexAttribArray");
    glActiveTexture_ = (PFNGLACTIVETEXTUREPROC)load_gl_proc("glActiveTexture");
    glDeleteBuffers_ = (PFNGLDELETEBUFFERSPROC)load_gl_proc("glDeleteBuffers");
    glDeleteVertexArrays_ = (PFNGLDELETEVERTEXARRAYSPROC)load_gl_proc("glDeleteVertexArrays");
    glBindAttribLocation_ = (PFNGLBINDATTRIBLOCATIONPROC)load_gl_proc("glBindAttribLocation");

    return glCreateProgram_ && glCreateShader_ && glShaderSource_ && glCompileShader_ &&
           glGetShaderiv_ && glGetShaderInfoLog_ && glAttachShader_ && glLinkProgram_ &&
           glGetProgramiv_ && glGetProgramInfoLog_ && glUseProgram_ && glDeleteProgram_ &&
           glDeleteShader_ && glGetUniformLocation_ && glUniform1i_ && glUniform1f_ &&
           glUniform2f_ && glGenVertexArrays_ && glBindVertexArray_ && glGenBuffers_ &&
           glBindBuffer_ && glBufferData_ && glVertexAttribPointer_ && glEnableVertexAttribArray_ &&
           glActiveTexture_ && glDeleteBuffers_ && glDeleteVertexArrays_;
           
    // glBindAttribLocation is required for deterministic attribute locations
    return glCreateProgram_ && glCreateShader_ && glShaderSource_ && glCompileShader_ &&
           glGetShaderiv_ && glGetShaderInfoLog_ && glAttachShader_ && glLinkProgram_ &&
           glGetProgramiv_ && glGetProgramInfoLog_ && glUseProgram_ && glDeleteProgram_ &&
           glDeleteShader_ && glGetUniformLocation_ && glUniform1i_ && glUniform1f_ &&
           glUniform2f_ && glGenVertexArrays_ && glBindVertexArray_ && glGenBuffers_ &&
           glBindBuffer_ && glBufferData_ && glVertexAttribPointer_ && glEnableVertexAttribArray_ &&
           glActiveTexture_ && glDeleteBuffers_ && glDeleteVertexArrays_ && glBindAttribLocation_;
}

struct GLWin {
    HINSTANCE hInst{};
    HWND hWnd{};
    HDC hDC{};
    HGLRC hRC{};
    int imgW{};
    int imgH{};
    const uint8_t* img{};
    GLuint tex{};
    GLuint vao{};
    GLuint vbo{};
    GLuint prog{};
};

static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CLOSE: PostQuitMessage(0); return 0;
        case WM_KEYDOWN: if (wParam == VK_ESCAPE) { PostQuitMessage(0); return 0; } break;
        case WM_SIZE: {
            RECT rc{}; GetClientRect(hWnd, &rc);
            int w = rc.right - rc.left; int h = rc.bottom - rc.top;
            glViewport(0, 0, w > 0 ? w : 1, h > 0 ? h : 1);
            break; }
    }
    return DefWindowProc(hWnd, msg, wParam, lParam);
}


static bool setup_pf(HDC hdc) {
    PIXELFORMATDESCRIPTOR pfd{}; pfd.nSize=sizeof(pfd); pfd.nVersion=1;
    pfd.dwFlags=PFD_DRAW_TO_WINDOW|PFD_SUPPORT_OPENGL|PFD_DOUBLEBUFFER;
    pfd.iPixelType=PFD_TYPE_RGBA; pfd.cColorBits=24; pfd.cDepthBits=24; pfd.iLayerType=PFD_MAIN_PLANE;
    int pf=ChoosePixelFormat(hdc,&pfd); if(!pf) return false; return SetPixelFormat(hdc,pf,&pfd)!=FALSE;
}

static GLuint build_shader_program() {
    const char* vsSrc = R"GLSL(
        #version 120
        attribute vec2 aPos;
        attribute vec2 aUV;
        varying vec2 vUV;
        void main(){ vUV = aUV; gl_Position = vec4(aPos,0.0,1.0); }
    )GLSL";

    const char* fsSrc = R"GLSL(
        #version 120
        uniform sampler2D uTex;
        varying vec2 vUV;
        // Texture already gamma-corrected on CPU; display directly
        void main(){ vec3 c = texture2D(uTex, vec2(vUV.x, 1.0 - vUV.y)).rgb; gl_FragColor = vec4(c, 1.0); }
    )GLSL";

    auto compile = [&](GLenum type, const char* src)->GLuint{
        GLuint sh = glCreateShader_(type);
        glShaderSource_(sh, 1, &src, nullptr);
        glCompileShader_(sh);
        GLint ok=0; glGetShaderiv_(sh, GL_COMPILE_STATUS, &ok);
        if(!ok){ char log[1024]; GLsizei len=0; glGetShaderInfoLog_(sh, 1024, &len, log); OutputDebugStringA(log); }
        return sh;
    };

    GLuint vs = compile(GL_VERTEX_SHADER, vsSrc);
    GLuint fs = compile(GL_FRAGMENT_SHADER, fsSrc);
    GLuint prog = glCreateProgram_();
    // Bind attribute locations before linking to match our VAO setup
    glAttachShader_(prog, vs);
    glAttachShader_(prog, fs);
    glBindAttribLocation_(prog, 0, "aPos");
    glBindAttribLocation_(prog, 1, "aUV");
    glLinkProgram_(prog);
    GLint linked=0; glGetProgramiv_(prog, GL_LINK_STATUS, &linked);
    glDeleteShader_(vs); glDeleteShader_(fs);
    if(!linked){ char log[1024]; GLsizei len=0; glGetProgramInfoLog_(prog,1024,&len,log); OutputDebugStringA(log); glDeleteProgram_(prog); return 0; }
    return prog;
}

static void init_quad(GLWin& w) {
    // Fullscreen quad (two triangles), NDC positions and UVs interleaved
    float verts[] = {
        //  pos     // uv
        -1.f, -1.f, 0.f, 0.f,
         1.f, -1.f, 1.f, 0.f,
         1.f,  1.f, 1.f, 1.f,
        -1.f, -1.f, 0.f, 0.f,
         1.f,  1.f, 1.f, 1.f,
        -1.f,  1.f, 0.f, 1.f,
    };

    glGenVertexArrays_(1, &w.vao);
    glBindVertexArray_(w.vao);
    glGenBuffers_(1, &w.vbo);
    glBindBuffer_(GL_ARRAY_BUFFER, w.vbo);
    glBufferData_(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);

    // Attribute arrays: location 0 = aPos, 1 = aUV
    glVertexAttribPointer_(0, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), (void*)0);
    glEnableVertexAttribArray_(0);
    glVertexAttribPointer_(1, 2, GL_FLOAT, GL_FALSE, 4*sizeof(float), (void*)(2*sizeof(float)));
    glEnableVertexAttribArray_(1);
}

static void upload_texture(GLWin& w) {
    if (w.tex == 0) glGenTextures(1, &w.tex);
    glBindTexture(GL_TEXTURE_2D, w.tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    // Ensure pixel rows are tightly packed for GL_RGB uploads
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w.imgW, w.imgH, 0, GL_RGB, GL_UNSIGNED_BYTE, w.img);
}

bool gl_shader_show_image(const uint8_t* image_rgb, int width, int height, const char* title) {
    GLWin w{}; w.hInst = GetModuleHandle(nullptr); w.img = image_rgb; w.imgW = width; w.imgH = height;

    WNDCLASSW wc{}; wc.style=CS_OWNDC; wc.lpfnWndProc=WndProc; wc.hInstance=w.hInst; wc.hCursor=LoadCursor(nullptr,IDC_ARROW); wc.lpszClassName=L"PKRTX_GL_SH";
    if(!RegisterClassW(&wc)) return false;

    DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
    RECT rect{0,0,width,height}; AdjustWindowRect(&rect, style, FALSE);
    w.hWnd = CreateWindowW(wc.lpszClassName, L"", style, CW_USEDEFAULT, CW_USEDEFAULT, rect.right-rect.left, rect.bottom-rect.top, nullptr, nullptr, w.hInst, nullptr);
    if(!w.hWnd) return false;

    if (title) {
        int wlen = MultiByteToWideChar(CP_UTF8, 0, title, -1, nullptr, 0);
        std::wstring wtitle; wtitle.resize(wlen ? (wlen - 1) : 0);
        if (wlen > 1) MultiByteToWideChar(CP_UTF8, 0, title, -1, &wtitle[0], wlen);
        SetWindowTextW(w.hWnd, wtitle.c_str());
    } else {
        SetWindowTextW(w.hWnd, L"PKRTX - Shader Display");
    }

    w.hDC = GetDC(w.hWnd); if(!setup_pf(w.hDC)) return false;
    w.hRC = wglCreateContext(w.hDC); if(!w.hRC) return false; if(!wglMakeCurrent(w.hDC, w.hRC)) return false;

    // Load required GL functions
    if(!load_gl_functions()) {
        MessageBoxA(w.hWnd, "Required GL functions not available.", "GL Error", MB_OK);
        return false;
    }

    // Build shader program and buffers
    w.prog = build_shader_program(); if(!w.prog) return false;
    init_quad(w);
    upload_texture(w);

    // Set initial viewport to image size (WM_SIZE will update on resize)
    glViewport(0, 0, w.imgW, w.imgH);

    glUseProgram_(w.prog);
    glActiveTexture_(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, w.tex);
    GLint loc = glGetUniformLocation_(w.prog, "uTex");
    if (loc >= 0) glUniform1i_(loc, 0);

    // Main loop
    bool running = true;
    while (running) {
        MSG msg; while (PeekMessage(&msg, nullptr, 0,0, PM_REMOVE)) { if (msg.message==WM_QUIT){ running=false; break;} TranslateMessage(&msg); DispatchMessage(&msg);} if(!running) break;

        glClearColor(0,0,0,1); glClear(GL_COLOR_BUFFER_BIT);
        glBindVertexArray_(w.vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        SwapBuffers(w.hDC);
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
    }

    // Cleanup
    glUseProgram_(0);
    if (w.prog) glDeleteProgram_(w.prog);
    if (w.vbo) glDeleteBuffers_(1, &w.vbo);
    if (w.vao) glDeleteVertexArrays_(1, &w.vao);
    if (w.tex) glDeleteTextures(1, &w.tex);
    wglMakeCurrent(nullptr, nullptr);
    if (w.hRC) wglDeleteContext(w.hRC);
    if (w.hWnd && w.hDC) ReleaseDC(w.hWnd, w.hDC);

    return true;
}

// --- Interactive path tracing viewer (CPU, low SPP per refresh) ---
bool gl_shader_interactive_pathtrace(camera& cam,
                                     const hittable& world,
                                     int preview_width,
                                     int preview_spp,
                                     const char* title) {
    GLWin w{}; w.hInst = GetModuleHandle(nullptr);

    // Fix preview size from camera aspect
    double aspect = cam.aspect_ratio > 0.0 ? cam.aspect_ratio : 16.0/9.0;
    int width  = std::max(64, preview_width);
    int height = std::max(36, int(std::round(width / aspect)));

    // Window + GL setup
    WNDCLASSW wc{}; wc.style=CS_OWNDC; wc.lpfnWndProc=WndProc; wc.hInstance=w.hInst; wc.hCursor=LoadCursor(nullptr,IDC_ARROW); wc.lpszClassName=L"PKRTX_GL_INTERACTIVE";
    if(!RegisterClassW(&wc)) return false;
    DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
    RECT rect{0,0,width,height}; AdjustWindowRect(&rect, style, FALSE);
    w.hWnd = CreateWindowW(wc.lpszClassName, L"", style, CW_USEDEFAULT, CW_USEDEFAULT, rect.right-rect.left, rect.bottom-rect.top, nullptr, nullptr, w.hInst, nullptr);
    if(!w.hWnd) return false;
    if (title) {
        int wlen = MultiByteToWideChar(CP_UTF8, 0, title, -1, nullptr, 0);
        std::wstring wtitle; wtitle.resize(wlen ? (wlen - 1) : 0);
        if (wlen > 1) MultiByteToWideChar(CP_UTF8, 0, title, -1, &wtitle[0], wlen);
        SetWindowTextW(w.hWnd, wtitle.c_str());
    } else {
        SetWindowTextW(w.hWnd, L"PKRTX - Interactive");
    }
    w.hDC = GetDC(w.hWnd); if(!setup_pf(w.hDC)) return false;
    w.hRC = wglCreateContext(w.hDC); if(!w.hRC) return false; if(!wglMakeCurrent(w.hDC, w.hRC)) return false;
    if(!load_gl_functions()) return false;

    w.imgW = width; w.imgH = height; w.img = nullptr;
    w.prog = build_shader_program(); if(!w.prog) return false;
    init_quad(w);

    // Create texture once; we'll update each refresh
    glGenTextures(1, &w.tex);
    glBindTexture(GL_TEXTURE_2D, w.tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w.imgW, w.imgH, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);

    glViewport(0,0,w.imgW,w.imgH);
    glUseProgram_(w.prog);
    glActiveTexture_(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, w.tex);
    GLint loc = glGetUniformLocation_(w.prog, "uTex"); if(loc>=0) glUniform1i_(loc,0);

    // Interactive camera control setup
    // Maintain yaw/pitch from current camera look direction
    vec3 dir = unit_vector(cam.lookat - cam.lookfrom);
    double yaw = std::atan2(dir.z(), dir.x());
    double pitch = std::asin(std::clamp(dir.y(), -1.0, 1.0));
    POINT lastMouse{}; GetCursorPos(&lastMouse);
    bool firstFrame = true;
    auto lastTick = std::chrono::high_resolution_clock::now();
    // FPS counter
    double fps_accum = 0.0; int fps_frames = 0; auto fps_last = lastTick;
    const double target_fps = 60.0;
    const double target_frame_time = 1.0 / target_fps;

    // Stash and override camera preview settings
    int    orig_width = cam.image_width;
    int    orig_spp   = cam.samples_per_pixel;
    int    orig_depth = cam.max_depth;
    double orig_aspect= cam.aspect_ratio;
    cam.image_width = width;
    cam.aspect_ratio = aspect;
    cam.samples_per_pixel = std::max(1, preview_spp);
    cam.max_depth = std::min(orig_depth, 25);

    std::vector<unsigned char> rgb;
    int out_w=0, out_h=0;

    // Show controls popup
    /*
    MessageBoxW(w.hWnd, 
        L"Controls:\n"
        L"W, A, S, D : Move Camera\n"
        L"Space : Move Up\n"
        L"Ctrl : Move Down\n"
        L"Arrow Keys : Look Around\n"
        L"Right Mouse Button (Hold) : Mouse Look\n",
        L"Camera Controls", MB_OK | MB_ICONINFORMATION);
    */

    bool running = true;
    while (running) {
        // Pump window messages
        MSG msg; while (PeekMessage(&msg, nullptr, 0,0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { running = false; break; }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        if (!running) break;

        auto frame_start = std::chrono::high_resolution_clock::now();

        // Delta time
        auto now = std::chrono::high_resolution_clock::now();
        double dt = std::chrono::duration<double>(now - lastTick).count();
        lastTick = now;

        // Poll input for movement
        bool changed = false;
        // Mouse look (RMB)
        SHORT rmb = GetAsyncKeyState(VK_RBUTTON);
        POINT cur{}; GetCursorPos(&cur);
        if (rmb & 0x8000) {
            double dx = double(cur.x - lastMouse.x);
            double dy = double(cur.y - lastMouse.y);
            const double sens = 0.0025; // radians per pixel
            yaw   += dx * sens;
            pitch -= dy * sens;
            const double lim = (89.0 * 3.14159265358979323846 / 180.0);
            if (pitch >  lim) pitch =  lim;
            if (pitch < -lim) pitch = -lim;
            changed = true;
        }
        lastMouse = cur;

        // Recompute direction from yaw/pitch
        dir = vec3(std::cos(pitch)*std::cos(yaw), std::sin(pitch), std::cos(pitch)*std::sin(yaw));
        dir = unit_vector(dir);

        // Movement (WASD + QE) in world space
        double speed = 2.5; if (GetAsyncKeyState(VK_SHIFT) & 0x8000) speed *= 4.0; // boost
        vec3 forward = dir;
        vec3 right   = unit_vector(cross(forward, vec3(0,1,0)));
        vec3 up      = vec3(0,1,0);
        vec3 delta(0,0,0);
        if (GetAsyncKeyState('W') & 0x8000) delta += forward;
        if (GetAsyncKeyState('S') & 0x8000) delta = delta - forward;
        if (GetAsyncKeyState('D') & 0x8000) delta += right;
        if (GetAsyncKeyState('A') & 0x8000) delta = delta - right;
        if (GetAsyncKeyState('E') & 0x8000) delta += up;
        if (GetAsyncKeyState('Q') & 0x8000) delta = delta - up;
        if (delta.length_squared() > 0) {
            delta = unit_vector(delta) * (speed * dt);
            cam.lookfrom += delta;
            changed = true;
        }
        if (changed || firstFrame) {
            cam.lookat = cam.lookfrom + dir;
            cam.render_to_rgb8(world, rgb, out_w, out_h);
            // Update texture
            glBindTexture(GL_TEXTURE_2D, w.tex);
            glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, out_w, out_h, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
            firstFrame = false;
        }

        // Draw
        glClearColor(0,0,0,1); glClear(GL_COLOR_BUFFER_BIT);
        glBindVertexArray_(w.vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        SwapBuffers(w.hDC);

        auto frame_end = std::chrono::high_resolution_clock::now();
        double frame_time = std::chrono::duration<double>(frame_end - frame_start).count();
        if (frame_time < target_frame_time) {
            std::this_thread::sleep_for(std::chrono::duration<double>(target_frame_time - frame_time));
        }

        // FPS update once per second
        fps_frames++;
        fps_accum += dt;
        if (std::chrono::duration<double>(now - fps_last).count() >= 1.0) {
            double fps = fps_frames / std::max(0.0001, fps_accum);
            fps_frames = 0; fps_accum = 0.0; fps_last = now;
            if (title) {
                char buf[256]; snprintf(buf, sizeof(buf), "%s | %.1f FPS", title, fps);
                int wlen = MultiByteToWideChar(CP_UTF8, 0, buf, -1, nullptr, 0);
                std::wstring wtitle; wtitle.resize(wlen ? (wlen - 1) : 0);
                if (wlen > 1) MultiByteToWideChar(CP_UTF8, 0, buf, -1, &wtitle[0], wlen);
                SetWindowTextW(w.hWnd, wtitle.c_str());
            }
        }
    }

    // Restore camera settings
    cam.image_width = orig_width;
    cam.samples_per_pixel = orig_spp;
    cam.max_depth = orig_depth;
    cam.aspect_ratio = orig_aspect;

    // Cleanup
    glUseProgram_(0);
    if (w.prog) glDeleteProgram_(w.prog);
    if (w.vbo) glDeleteBuffers_(1, &w.vbo);
    if (w.vao) glDeleteVertexArrays_(1, &w.vao);
    if (w.tex) glDeleteTextures(1, &w.tex);
    wglMakeCurrent(nullptr, nullptr);
    if (w.hRC) wglDeleteContext(w.hRC);
    if (w.hWnd && w.hDC) ReleaseDC(w.hWnd, w.hDC);
    return true;
}

#ifdef USE_VULKAN
// --- Vulkan-backed interactive viewer ---
bool gl_shader_interactive_vulkan(int width,
                                  int height,
                                  const char* title) {
    GLWin w{}; w.hInst = GetModuleHandle(nullptr);
    // Window + GL setup
    WNDCLASSW wc{}; wc.style=CS_OWNDC; wc.lpfnWndProc=WndProc; wc.hInstance=w.hInst; wc.hCursor=LoadCursor(nullptr,IDC_ARROW); wc.lpszClassName=L"PKRTX_GL_VK";
    if(!RegisterClassW(&wc)) return false;
    DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;
    RECT rect{0,0,width,height}; AdjustWindowRect(&rect, style, FALSE);
    w.hWnd = CreateWindowW(wc.lpszClassName, L"", style, CW_USEDEFAULT, CW_USEDEFAULT, rect.right-rect.left, rect.bottom-rect.top, nullptr, nullptr, w.hInst, nullptr);
    if(!w.hWnd) return false;
    if (title) {
        int wlen = MultiByteToWideChar(CP_UTF8, 0, title, -1, nullptr, 0);
        std::wstring wtitle; wtitle.resize(wlen ? (wlen - 1) : 0);
        if (wlen > 1) MultiByteToWideChar(CP_UTF8, 0, title, -1, &wtitle[0], wlen);
        SetWindowTextW(w.hWnd, wtitle.c_str());
    }
    w.hDC = GetDC(w.hWnd); if(!setup_pf(w.hDC)) return false;
    w.hRC = wglCreateContext(w.hDC); if(!w.hRC) return false; if(!wglMakeCurrent(w.hDC, w.hRC)) return false;
    if(!load_gl_functions()) return false;

    w.imgW = width; w.imgH = height; w.img = nullptr;
    w.prog = build_shader_program(); if(!w.prog) return false;
    init_quad(w);

    glGenTextures(1, &w.tex);
    glBindTexture(GL_TEXTURE_2D, w.tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, w.imgW, w.imgH, 0, GL_RGB, GL_UNSIGNED_BYTE, nullptr);

    glViewport(0,0,w.imgW,w.imgH);
    glUseProgram_(w.prog);
    glActiveTexture_(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, w.tex);
    GLint loc = glGetUniformLocation_(w.prog, "uTex"); if(loc>=0) glUniform1i_(loc,0);

    std::vector<uint8_t> rgba;
    // Camera state - Showcase Scene Defaults
    // cam.lookfrom = point3(1.8,2.3,-5.2);
    // cam.lookat   = point3(0.1,1.2,0.3);
    float cam_origin[3] = { 0.0f, 5.0f, -7.0f }; // Whole room view
    float cam_lookat[3] = { 0.0f, 2.0f, 0.0f };  // Looking at center
    float cam_fov = 60.0f;
    
    // Calculate initial yaw/pitch from lookat vector to prevent snapping
    float dx = cam_lookat[0] - cam_origin[0];
    float dy = cam_lookat[1] - cam_origin[1];
    float dz = cam_lookat[2] - cam_origin[2];
    float len = sqrtf(dx*dx + dy*dy + dz*dz);
    float dir[3] = { dx/len, dy/len, dz/len };
    
    float pitch = asinf(dir[1]);
    float yaw = atan2f(dir[2], dir[0]); // usually -Z is forward, but here we just follow the vector

    auto compute_lookat = [&](){
        // Build direction from yaw/pitch
        float cy = cosf(yaw), sy = sinf(yaw);
        float cp = cosf(pitch), sp = sinf(pitch);
        float dir[3] = { cp*cy, sp, -cp*sy };
        cam_lookat[0] = cam_origin[0] + dir[0];
        cam_lookat[1] = cam_origin[1] + dir[1];
        cam_lookat[2] = cam_origin[2] + dir[2];
    };
    compute_lookat();
    bool mouseCaptured = false;
    POINT lastMouse{};
    auto lastTick = std::chrono::high_resolution_clock::now();
    double fps_accum = 0.0; int fps_frames = 0; auto fps_last = lastTick;
    const double target_fps = 60.0;
    const double target_frame_time = 1.0 / target_fps;

    // Accumulation state
    // std::vector<double> accum_buffer; // Removed: GPU Accumulation
    // double total_samples = 0.0;       // Removed: GPU Accumulation
    float last_cam_origin[3] = {0};
    float last_cam_lookat[3] = {0};
    int frame_counter = 0;

    // Load Poster Texture
    int tex_w = 0, tex_h = 0, tex_c = 0;
    unsigned char* tex_data = stbi_load("resources/field-with-purple-clouds.jpg", &tex_w, &tex_h, &tex_c, 4);
    if (!tex_data) tex_data = stbi_load("../resources/field-with-purple-clouds.jpg", &tex_w, &tex_h, &tex_c, 4);
    if (!tex_data) tex_data = stbi_load("src/field-with-purple-clouds.jpg", &tex_w, &tex_h, &tex_c, 4); // Fallback for dev
    
    // Fallback if load fails
    std::vector<unsigned char> fallback_tex;
    if (!tex_data) {
        printf("Failed to load field-with-purple-clouds.jpg from all paths. Using fallback.\n");
        tex_w = 256; tex_h = 256; tex_c = 4;
        fallback_tex.resize(tex_w * tex_h * 4);
        for (int y = 0; y < tex_h; ++y) {
            for (int x = 0; x < tex_w; ++x) {
                bool check = ((x / 32) + (y / 32)) % 2 == 0;
                int idx = (y * tex_w + x) * 4;
                fallback_tex[idx+0] = check ? 255 : 0;   // R
                fallback_tex[idx+1] = check ? 0 : 255;   // G
                fallback_tex[idx+2] = 0;                 // B
                fallback_tex[idx+3] = 255;               // A
            }
        }
        tex_data = fallback_tex.data();
    } else {
        printf("Loaded field-with-purple-clouds.jpg: %dx%d\n", tex_w, tex_h);
    }

    // Load Monitor Texture (NeonCity.png)
    int mon_w = 0, mon_h = 0, mon_c = 0;
    unsigned char* mon_data = stbi_load("resources/NeonCity.png", &mon_w, &mon_h, &mon_c, 4);
    if (!mon_data) mon_data = stbi_load("../resources/NeonCity.png", &mon_w, &mon_h, &mon_c, 4);
    if (!mon_data) mon_data = stbi_load("src/NeonCity.png", &mon_w, &mon_h, &mon_c, 4);
    
    if (mon_data) {
        // Flip vertically
        int row_bytes = mon_w * 4;
        for (int y = 0; y < mon_h / 2; y++) {
            unsigned char* r1 = mon_data + y * row_bytes;
            unsigned char* r2 = mon_data + (mon_h - 1 - y) * row_bytes;
            std::swap_ranges(r1, r1 + row_bytes, r2);
        }
    }

    std::vector<unsigned char> fallback_mon;
    if (!mon_data) {
        printf("Failed to load NeonCity.png. Using fallback.\n");
        mon_w = 256; mon_h = 256; mon_c = 4;
        fallback_mon.resize(mon_w * mon_h * 4, 255); // White fallback
        mon_data = fallback_mon.data();
    } else {
        printf("Loaded NeonCity.png: %dx%d\n", mon_w, mon_h);
    }

    // Show controls popup
    // MessageBoxW(w.hWnd, 
    //     L"Controls:\n"
    //     L"W, A, S, D : Move Camera\n"
    //     L"Space : Move Up\n"
    //     L"Ctrl : Move Down\n"
    //     L"Arrow Keys : Look Around\n"
    //     L"Right Mouse Button (Hold) : Mouse Look\n",
    //     L"Camera Controls", MB_OK | MB_ICONINFORMATION);

    bool running = true;
    while (running) {
        MSG msg; while (PeekMessage(&msg, nullptr, 0,0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) { running = false; break; }
            TranslateMessage(&msg); DispatchMessage(&msg);
        }
        if (!running) break;

        auto frame_start = std::chrono::high_resolution_clock::now();

        auto now = std::chrono::high_resolution_clock::now();
        double dt = std::chrono::duration<double>(now - lastTick).count();
        lastTick = now;

        // Input: WASD + Space/Ctrl for up/down, Right Mouse for look
        const float moveSpeed = 3.0f; // units per second
        const float lookSpeed = 0.0025f; // radians per pixel
        const float keyLookSpeed = 2.0f; // radians per second for arrow keys
        
        // Compute forward/right/up vectors from current yaw/pitch
        float cy = cosf(yaw), sy = sinf(yaw);
        float cp = cosf(pitch), sp = sinf(pitch);
        float fwd[3] = { cp*cy, sp, -cp*sy };
        float up[3]  = { 0.0f, 1.0f, 0.0f };
        float right[3] = { up[1]*fwd[2] - up[2]*fwd[1], up[2]*fwd[0] - up[0]*fwd[2], up[0]*fwd[1] - up[1]*fwd[0] };
        // Normalize right
        float rl = sqrtf(right[0]*right[0]+right[1]*right[1]+right[2]*right[2]); if (rl>1e-6f){ right[0]/=rl; right[1]/=rl; right[2]/=rl; }
        // Keyboard state
        auto key = [](int vk){ return (GetAsyncKeyState(vk) & 0x8000) != 0; };
        float step = (float)(moveSpeed * dt);
        float lookStep = (float)(keyLookSpeed * dt);
        bool moved = false;
        
        // Movement
        if (key('W')) { cam_origin[0]+=fwd[0]*step; cam_origin[1]+=fwd[1]*step; cam_origin[2]+=fwd[2]*step; moved=true; }
        if (key('S')) { cam_origin[0]-=fwd[0]*step; cam_origin[1]-=fwd[1]*step; cam_origin[2]-=fwd[2]*step; moved=true; }
        if (key('D')) { cam_origin[0]-=right[0]*step; cam_origin[1]-=right[1]*step; cam_origin[2]-=right[2]*step; moved=true; }
        if (key('A')) { cam_origin[0]+=right[0]*step; cam_origin[1]+=right[1]*step; cam_origin[2]+=right[2]*step; moved=true; }
        if (key(VK_SPACE)) { cam_origin[1]+=step; moved=true; }
        if (key(VK_CONTROL)) { cam_origin[1]-=step; moved=true; }
        
        // Arrow Key Rotation
        if (key(VK_UP))    { pitch += lookStep; moved=true; }
        if (key(VK_DOWN))  { pitch -= lookStep; moved=true; }
        if (key(VK_LEFT))  { yaw   += lookStep; moved=true; }
        if (key(VK_RIGHT)) { yaw   -= lookStep; moved=true; }

        // Mouse look when RMB held
        SHORT rmb = GetAsyncKeyState(VK_RBUTTON);
        if ((rmb & 0x8000) != 0) {
            if (!mouseCaptured) { GetCursorPos(&lastMouse); mouseCaptured = true; }
            POINT cur; GetCursorPos(&cur);
            int dx = cur.x - lastMouse.x;
            int dy = cur.y - lastMouse.y;
            if (dx!=0 || dy!=0) moved=true;
            lastMouse = cur;
            yaw   -= dx * lookSpeed;
            pitch -= dy * lookSpeed;
        } else {
            mouseCaptured = false;
        }
        
        // Clamp pitch
        const float maxPitch = 1.55f; if (pitch>maxPitch) pitch=maxPitch; if (pitch<-maxPitch) pitch=-maxPitch;
        
        compute_lookat();

        // Check for camera change or resize
        if(moved) {
            frame_counter = 0; // Reset accumulation
        }

        // Dynamic sample count: Low when moving (for responsiveness), Higher when still (for accumulation speed)
        // "Smooth Mode": Use 2 samples when moving (high quality), but shader will reduce bounces to compensate.
        // Reduced static sample count to prevent TDR (Timeout Detection and Recovery)
        int sample_count = moved ? 2 : 8;

        // Run Vulkan compute; if it fails, keep last frame or clear
        if (!vk_run_raytrace(w.imgW, w.imgH, cam_origin, cam_lookat, cam_fov, frame_counter++, sample_count, tex_data, tex_w, tex_h, mon_data, mon_w, mon_h, rgba)) {
            if (rgba.empty()) {
                rgba.resize(static_cast<size_t>(w.imgW)*w.imgH*4, 0);
            }
            static bool warned = false;
            if (!warned) {
                MessageBoxW(w.hWnd, L"Vulkan raytracer failed to run. Ensure raytrace.spv is present in resources/shaders.", L"Vulkan Error", MB_OK | MB_ICONWARNING);
                warned = true;
            }
        }
        
        // Convert RGBA -> RGB (GPU already accumulated and averaged)
        std::vector<uint8_t> rgb; rgb.resize(static_cast<size_t>(w.imgW)*w.imgH*3);
        
        size_t pixel_count = static_cast<size_t>(w.imgW) * w.imgH;
        
        const uint8_t* src = rgba.data();
        uint8_t* dst = rgb.data();
        
        for(size_t i=0; i<pixel_count; ++i) {
            dst[0] = src[0];
            dst[1] = src[1];
            dst[2] = src[2];
            
            src += 4;
            dst += 3;
        }
        
        // Upload texture
        glBindTexture(GL_TEXTURE_2D, w.tex);
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, w.imgW, w.imgH, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());

        glClearColor(0,0,0,1); glClear(GL_COLOR_BUFFER_BIT);
        glBindVertexArray_(w.vao);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        SwapBuffers(w.hDC);

        auto frame_end = std::chrono::high_resolution_clock::now();
        double frame_time = std::chrono::duration<double>(frame_end - frame_start).count();
        if (frame_time < target_frame_time) {
            std::this_thread::sleep_for(std::chrono::duration<double>(target_frame_time - frame_time));
        }

        // FPS update once per second
        fps_frames++; fps_accum += dt;
        if (std::chrono::duration<double>(now - fps_last).count() >= 1.0) {
            double fps = fps_frames / std::max(0.0001, fps_accum);
            fps_frames = 0; fps_accum = 0.0; fps_last = now;
            if (title) {
                char buf[256]; snprintf(buf, sizeof(buf), "%s | %.1f FPS", title, fps);
                int wlen = MultiByteToWideChar(CP_UTF8, 0, buf, -1, nullptr, 0);
                std::wstring wtitle; wtitle.resize(wlen ? (wlen - 1) : 0);
                if (wlen > 1) MultiByteToWideChar(CP_UTF8, 0, buf, -1, &wtitle[0], wlen);
                SetWindowTextW(w.hWnd, wtitle.c_str());
            }
        }
    }

    glUseProgram_(0);
    if (w.prog) glDeleteProgram_(w.prog);
    if (w.vbo) glDeleteBuffers_(1, &w.vbo);
    if (w.vao) glDeleteVertexArrays_(1, &w.vao);
    if (w.tex) glDeleteTextures(1, &w.tex);
    wglMakeCurrent(nullptr, nullptr);
    if (w.hRC) wglDeleteContext(w.hRC);
    if (w.hWnd && w.hDC) ReleaseDC(w.hWnd, w.hDC);
    return true;
}
#endif

// Helper to create a box from quads
shared_ptr<hittable_list> make_box(point3 p0, point3 p1, shared_ptr<material> mat) {
    auto sides = make_shared<hittable_list>();
    vec3 min_p = point3(fmin(p0.x(), p1.x()), fmin(p0.y(), p1.y()), fmin(p0.z(), p1.z()));
    vec3 max_p = point3(fmax(p0.x(), p1.x()), fmax(p0.y(), p1.y()), fmax(p0.z(), p1.z()));

    vec3 dx = vec3(max_p.x() - min_p.x(), 0, 0);
    vec3 dy = vec3(0, max_p.y() - min_p.y(), 0);
    vec3 dz = vec3(0, 0, max_p.z() - min_p.z());

    sides->add(make_shared<quad>(point3(min_p.x(), min_p.y(), max_p.z()), dx, dy, mat)); // Front
    sides->add(make_shared<quad>(point3(max_p.x(), min_p.y(), min_p.z()), -dx, dy, mat)); // Back
    sides->add(make_shared<quad>(point3(max_p.x(), min_p.y(), max_p.z()), -dz, dy, mat)); // Right
    sides->add(make_shared<quad>(point3(min_p.x(), min_p.y(), min_p.z()), dz, dy, mat)); // Left
    sides->add(make_shared<quad>(point3(min_p.x(), max_p.y(), max_p.z()), dx, -dz, mat)); // Top
    sides->add(make_shared<quad>(point3(min_p.x(), min_p.y(), min_p.z()), dx, dz, mat)); // Bottom

    return sides;
}

// Build a minimal world and camera and launch the interactive path tracer
bool gl_shader_run_default_pathtrace(int preview_width, int preview_spp, const char* title) {
    // Scene
    hittable_list world;

    // Materials (CPU approximated to match GPU brightness/colors)
    auto mat_wall_gray     = make_shared<lambertian>(color(0.23, 0.24, 0.26));
    auto mat_platform      = make_shared<lambertian>(color(0.32, 0.33, 0.35));
    auto mat_desk_wood     = make_shared<lambertian>(color(0.4, 0.2, 0.1));
    auto mat_chair_black   = make_shared<lambertian>(color(0.1, 0.1, 0.1));
    auto mat_water_body    = make_shared<dielectric>(1.33);
    auto mat_bottle_cap    = make_shared<lambertian>(color(0.1, 0.1, 0.8));
    auto mat_monitor_black = make_shared<lambertian>(color(0.05, 0.05, 0.05));
    auto mat_keys_grey     = make_shared<lambertian>(color(0.2, 0.2, 0.2));
    auto mat_book_blue     = make_shared<lambertian>(color(0.1, 0.1, 0.8));
    auto mat_book_green    = make_shared<lambertian>(color(0.1, 0.8, 0.1));
    auto mat_book_red      = make_shared<lambertian>(color(0.8, 0.1, 0.1));
    auto mat_gold          = make_shared<metal>(color(0.8, 0.6, 0.2), 0.1);
    auto mat_mouse_body    = make_shared<lambertian>(color(0.05, 0.05, 0.05));
    auto mat_mouse_wheel   = make_shared<metal>(color(0.5, 0.5, 0.5), 0.3);
    auto mat_checker       = make_shared<checker_texture>(color(0.0, 0.0, 0.0),
                                                          color(0.9, 0.9, 0.9), 0.32);
    auto mat_glass         = make_shared<dielectric>(1.5);

    // Emissive (diffuse_light) materials – tuned for CPU brightness
    const double L = 0.05; // global emissive scale

    auto mat_led_strip = make_shared<diffuse_light>(color(20.0 * L, 18.0 * L, 10.0 * L));
    auto mat_led_green   = make_shared<diffuse_light>(color(0.1 * L, 0.75 * L, 0.1 * L));
    auto mat_neon_pink   = make_shared<diffuse_light>(color(1.0 * L, 0.1 * L, 2.0 * L));
    auto mat_neon_blue   = make_shared<diffuse_light>(color(0.01 * L, 0.1 * L, 0.25 * L));
    auto mat_neon_orange = make_shared<diffuse_light>(color(0.25 * L, 0.075 * L, 0.01 * L));
    auto mat_neon_purple = make_shared<diffuse_light>(color(1.0 * L, 0.1 * L, 2.0 * L));
    auto mat_exterior_light = make_shared<diffuse_light>(color(1.0 * L, 1.0 * L, 1.0 * L));

    // Room Shell
    float room_size = 8.0;
    // Floor (Normal UP)
    world.add(make_shared<quad>(point3(-room_size,0,-room_size), vec3(0,0,2*room_size), vec3(2*room_size,0,0), mat_wall_gray));
    // Ceiling (Normal DOWN)
    world.add(make_shared<quad>(point3(-room_size,room_size,-room_size), vec3(2*room_size,0,0), vec3(0,0,2*room_size), mat_wall_gray));
    
    // Left Wall (Solid) (Normal RIGHT)
    world.add(make_shared<quad>(point3(-room_size,0,-room_size), vec3(0,room_size,0), vec3(0,0,2*room_size), mat_wall_gray));

    // Right Wall (Windowed) (Normal LEFT)
    // Bottom
    world.add(make_shared<quad>(point3(8,0,-8), vec3(0,0,16), vec3(0,1.5,0), mat_wall_gray));
    // Top
    world.add(make_shared<quad>(point3(8,6.5,-8), vec3(0,0,16), vec3(0,1.5,0), mat_wall_gray));
    // Back Pillar
    world.add(make_shared<quad>(point3(8,1.5,-8), vec3(0,0,2), vec3(0,5,0), mat_wall_gray));
    // Front Pillar
    world.add(make_shared<quad>(point3(8,1.5,6), vec3(0,0,2), vec3(0,5,0), mat_wall_gray));
    // Glass
    world.add(make_shared<quad>(point3(8,1.5,-6), vec3(0,0,12), vec3(0,5,0), mat_glass));

    // Back Wall (Windowed) (Normal FORWARD)
    // Bottom
    world.add(make_shared<quad>(point3(-8,0,-8), vec3(16,0,0), vec3(0,1.5,0), mat_wall_gray));
    // Top
    world.add(make_shared<quad>(point3(-8,6.5,-8), vec3(16,0,0), vec3(0,1.5,0), mat_wall_gray));
    // Left Pillar
    world.add(make_shared<quad>(point3(-8,1.5,-8), vec3(2,0,0), vec3(0,5,0), mat_wall_gray));
    // Right Pillar
    world.add(make_shared<quad>(point3(6,1.5,-8), vec3(2,0,0), vec3(0,5,0), mat_wall_gray));
    // Glass
    world.add(make_shared<quad>(point3(-6,1.5,-8), vec3(12,0,0), vec3(0,5,0), mat_glass));

    // Front Wall (Windowed) (Normal BACK)
    // Bottom
    world.add(make_shared<quad>(point3(-8,0,8), vec3(0,1.5,0), vec3(16,0,0), mat_wall_gray));
    // Top
    world.add(make_shared<quad>(point3(-8,6.5,8), vec3(0,1.5,0), vec3(16,0,0), mat_wall_gray));
    // Left Pillar
    world.add(make_shared<quad>(point3(-8,1.5,8), vec3(0,5,0), vec3(2,0,0), mat_wall_gray));
    // Right Pillar
    world.add(make_shared<quad>(point3(6,1.5,8), vec3(0,5,0), vec3(2,0,0), mat_wall_gray));
    // Glass
    world.add(make_shared<quad>(point3(-6,1.5,8), vec3(0,5,0), vec3(12,0,0), mat_glass));

    // Lights
    // Ceiling LED Strips
    world.add(make_shared<quad>(point3(-6.0, room_size-0.05, -3.0), vec3(12.0,0,0), vec3(0,0,0.5), mat_led_strip));
    world.add(make_shared<quad>(point3(-6.0, room_size-0.05, 3.0), vec3(12.0,0,0), vec3(0,0,0.5), mat_led_strip));
    // Exterior Light (Behind Back Wall Window) (Normal FORWARD)
    world.add(make_shared<quad>(point3(-1.5, 2.0, -8.25), vec3(3.0,0,0), vec3(0,2.0,0), mat_exterior_light));

    // Desk
    world.add(make_box(point3(-2.0, 1.15, 1.0), point3(2.0, 1.25, 3.0), mat_desk_wood)); // Tabletop
    world.add(make_box(point3(-1.9, 0.0, 1.1), point3(-1.7, 1.15, 1.3), mat_desk_wood)); // Legs
    world.add(make_box(point3(1.7, 0.0, 1.1), point3(1.9, 1.15, 1.3), mat_desk_wood));
    world.add(make_box(point3(-1.9, 0.0, 2.7), point3(-1.7, 1.15, 2.9), mat_desk_wood));
    world.add(make_box(point3(1.7, 0.0, 2.7), point3(1.9, 1.15, 2.9), mat_desk_wood));

    // Chair
    world.add(make_box(point3(-0.5, 0.65, -0.5), point3(0.5, 0.75, 0.5), mat_chair_black)); // Seat
    world.add(make_box(point3(-0.5, 0.75, -0.5), point3(0.5, 1.5, -0.4), mat_chair_black)); // Backrest
    world.add(make_box(point3(-0.45, 0.0, -0.45), point3(-0.35, 0.65, -0.35), mat_chair_black)); // Legs
    world.add(make_box(point3(0.35, 0.0, -0.45), point3(0.45, 0.65, -0.35), mat_chair_black));
    world.add(make_box(point3(-0.45, 0.0, 0.35), point3(-0.35, 0.65, 0.45), mat_chair_black));
    world.add(make_box(point3(0.35, 0.0, 0.35), point3(0.45, 0.65, 0.45), mat_chair_black));

    // Water Bottle
    world.add(make_shared<cylinder>(point3(1.2, 0.0, 2.0), 0.1, 1.25, 1.65, mat_water_body));
    world.add(make_shared<cylinder>(point3(1.2, 0.0, 2.0), 0.03, 1.65, 1.7, mat_bottle_cap));

    // Computer Setup
    // Monitor Stand
    world.add(make_box(point3(-0.15, 1.25, 2.6), point3(0.15, 1.5, 2.7), mat_monitor_black));
    // Monitor Panel
    world.add(make_box(point3(-0.8, 1.5, 2.65), point3(0.8, 2.1, 2.75), mat_monitor_black));
    // Monitor Screen (Neon City - Placeholder Color)
    world.add(make_shared<quad>(
        point3(-0.75, 1.55, 2.64),
        vec3(1.5, 0, 0),
        vec3(0, 0.5, 0),
        make_shared<diffuse_light>(color(0.5 * L, 0.5 * L, 0.5 * L))));

    // PC Case
    world.add(make_box(point3(-1.8, 1.25, 2.2), point3(-1.3, 1.85, 2.8), mat_monitor_black));
    // PC Power Button
    world.add(make_shared<sphere>(point3(-1.55, 1.75, 2.19), 0.02, mat_led_green));

    // Keyboard
    world.add(make_box(point3(-0.6, 1.25, 1.8), point3(0.6, 1.28, 2.2), mat_monitor_black));
    // Keys (Simplified Block)
    world.add(make_box(point3(-0.55, 1.28, 1.85), point3(0.25, 1.30, 2.15), mat_keys_grey));
    world.add(make_box(point3(0.3, 1.28, 1.85), point3(0.55, 1.30, 2.15), mat_keys_grey));

    // Mouse
    world.add(make_box(point3(0.7, 1.25, 1.9), point3(0.9, 1.29, 2.15), mat_mouse_body));
    world.add(make_box(point3(0.78, 1.28, 1.92), point3(0.82, 1.30, 1.98), mat_mouse_wheel));

    // Books
    world.add(make_box(point3(-1.2, 1.25, 1.8), point3(-0.8, 1.29, 2.2), mat_book_blue));
    world.add(make_box(point3(-1.22, 1.29, 1.82), point3(-0.82, 1.33, 2.18), mat_book_green));
    world.add(make_box(point3(-1.18, 1.33, 1.85), point3(-0.78, 1.37, 2.15), mat_book_red));
    // Gold Symbol
    world.add(make_shared<cylinder>(point3(-0.98, 0.0, 2.0), 0.08, 1.37, 1.38, mat_gold));

    // Wall Art (Neon Wave Slats)
    for(int i=0; i<15; i++) {
        float z_center = -2.0 + float(i) * 0.3;
        for(int j=0; j<4; j++) {
            float y_bottom = 2.0 + float(j) * 0.6;
            float y_top = y_bottom + 0.55;
            float wave = sin(z_center * 2.0 + y_bottom * 3.0) * 0.3 + 
                         sin(z_center * 5.0 - y_bottom * 2.0) * 0.1 + 0.4;
            float x_depth = -7.95 + wave;
            world.add(make_box(point3(-8.0, y_bottom, z_center), point3(x_depth, y_top, z_center + 0.2), mat_neon_pink));
        }
    }

    // Spheres in Corners
    world.add(make_shared<sphere>(point3(-6.0, 1.0, 6.0), 1.0, mat_neon_orange)); // Front Left
    
    auto earth_tex = make_shared<image_texture>("resources/earthmap.jpg");
    auto earth_mat = make_shared<lambertian>(earth_tex);
    world.add(make_shared<sphere>(point3(6.0, 1.0, 6.0), 1.0, earth_mat)); // Front Right (Poster Texture)

    world.add(make_shared<sphere>(point3(-6.0, 1.0, -6.0), 1.0, mat_glass)); // Back Left (Fluid Art -> Glass)
    
    auto checker_mat = make_shared<lambertian>(mat_checker);
    world.add(make_shared<sphere>(point3(6.0, 1.0, -6.0), 1.0, checker_mat)); // Back Right (Checkerboard)

    // CSG Sculptures (Approximated with Spheres for now)
    world.add(make_shared<sphere>(point3(-5.0, 6.5, 5.0), 1.0, mat_gold));
    world.add(make_shared<sphere>(point3(5.0, 6.5, 5.0), 1.0, mat_gold));
    world.add(make_shared<sphere>(point3(-5.0, 6.5, -5.0), 1.0, mat_gold));
    world.add(make_shared<sphere>(point3(5.0, 6.5, -5.0), 1.0, mat_gold));

    // BVH Acceleration
    auto bvh_world = make_shared<bvh_node>(world);

    camera cam;
    cam.aspect_ratio = 16.0/9.0;
    cam.image_width = preview_width;
    cam.samples_per_pixel = std::max(1, preview_spp);
    cam.max_depth = 20;
    cam.vfov = 60;
    cam.lookfrom = point3(0.0, 5.0, -7.0);
    cam.lookat   = point3(0.0, 2.0, 0.0);
    cam.vup      = vec3(0,1,0);
    cam.enable_smoothing = true;
    cam.smoothing_radius = 1;

    return gl_shader_interactive_pathtrace(cam, *bvh_world, preview_width, preview_spp, title);
}

bool gl_shader_run_feature_demo_scene(int preview_width, int preview_spp, const char* title) {
    hittable_list world;

    // 1. Materials
    auto mat_ground = make_shared<lambertian>(color(0.8, 0.8, 0.0));
    auto mat_center = make_shared<lambertian>(color(0.1, 0.2, 0.5));
    auto mat_left   = make_shared<dielectric>(1.5);
    auto mat_right  = make_shared<metal>(color(0.8, 0.6, 0.2), 0.0);
    auto mat_light  = make_shared<diffuse_light>(color(4, 4, 4)); // Emissive

    // Texture
    auto earth_texture = make_shared<image_texture>("resources/earthmap.jpg");
    auto mat_earth = make_shared<lambertian>(earth_texture);

    // Checker Texture
    auto checker = make_shared<checker_texture>(color(.2, .3, .1), color(.9, .9, .9), 0.32);
    auto mat_checker = make_shared<lambertian>(checker);

    // 2. Objects

    // Floor (Textured/Procedural)
    world.add(make_shared<sphere>(point3(0,-1000,0), 1000, mat_checker));

    // Spheres (Diffuse, Dielectric, Metal, Textured)
    // 1. Diffuse (Lambertian) - Left
    world.add(make_shared<sphere>(point3(-4, 1, 0), 1.0, mat_center)); 
    
    // 2. Dielectric (Glass) - Center Left
    world.add(make_shared<sphere>(point3(-1.5, 1, 0), 1.0, mat_left)); 
    world.add(make_shared<sphere>(point3(-1.5, 1, 0), -0.9, mat_left)); // Bubble effect

    // 3. Specular (Metal) - Center Right
    world.add(make_shared<sphere>(point3(1.5, 1, 0), 1.0, mat_right)); 

    // 4. Textured - Right
    world.add(make_shared<sphere>(point3(4, 1, 0), 1.0, mat_earth));

    // Emissive Object (Light)
    // world.add(make_shared<sphere>(point3(0, 7, 0), 2.0, mat_light));
    // world.add(make_shared<quad>(point3(3, 1, -2), vec3(2, 0, 0), vec3(0, 2, 0), mat_light)); // Emissive Quad

    // Manual Triangle (Textured)
    // Triangle vertices
    point3 v0(-2, 0.5, -2);
    point3 v1(0, 2.5, -2);
    point3 v2(2, 0.5, -2);
    // UVs
    vec3 uv0(0, 0, 0);
    vec3 uv1(0.5, 1, 0);
    vec3 uv2(1, 0, 0);
    // Normals (flat)
    vec3 n(0, 0, 1);
    world.add(make_shared<triangle>(v0, v1, v2, uv0, uv1, uv2, n, n, n, mat_earth));

    // Mesh Loading (Triangle Mesh)
    // Load simple_cube.obj
    // Scale it and move it
    // auto cube_mat = make_shared<lambertian>(color(0.8, 0.1, 0.1));
    // auto mesh = obj_loader::load("resources/models/simple_cube.obj", cube_mat, 0.5, point3(-3, 0.5, -2));
    // world.add(mesh);

    // 3. BVH Acceleration Structure
    auto bvh_world = make_shared<bvh_node>(world);

    // 4. Camera Configuration
    camera cam;
    cam.aspect_ratio      = 16.0 / 9.0;
    cam.image_width       = preview_width;
    cam.samples_per_pixel = std::max(1, preview_spp);
    cam.max_depth         = 50;
    cam.vfov              = 40; // Field of view
    cam.lookfrom          = point3(0, 3, 12); // Position
    cam.lookat            = point3(0, 1, 0);  // Orientation (target)
    cam.vup               = vec3(0, 1, 0);
    cam.defocus_angle     = 0.0;
    cam.enable_smoothing  = true;

    // Environment Map
    auto env_tex = make_shared<image_texture>("resources/field-with-purple-clouds.jpg");
    cam.environment_tex = env_tex;

    return gl_shader_interactive_pathtrace(cam, *bvh_world, preview_width, preview_spp, title);
}


