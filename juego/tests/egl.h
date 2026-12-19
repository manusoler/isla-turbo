#pragma once
#define EGL_NO_PLATFORM_SPECIFIC_TYPES
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <png.h>
#include <vector>
#include <cstdlib>
#include <cstdio>
class DisplayTest {
    EGLDisplay d = EGL_NO_DISPLAY;
    EGLConfig cfg = nullptr;
    EGLSurface p = EGL_NO_SURFACE;
    EGLContext ctx = EGL_NO_CONTEXT;
    int w, h;
    GLuint dst = 0, ms = 0;
    static void check(bool ok, const char* msg) {
        if (!ok) {
            fprintf(stderr, "EGL %s (%04x)\n", msg, eglGetError());
            std::exit(1);
        }
    }

  public:
    DisplayTest(int width, int height, int aa = 4) : w(width), h(height) {
        setenv("EGL_PLATFORM", "surfaceless", 1);
        setenv("LIBGL_ALWAYS_SOFTWARE", "1", 1);
        d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
        check(eglInitialize(d, nullptr, nullptr), "init");
        check(eglBindAPI(EGL_OPENGL_ES_API), "GLES");
        EGLint args[] = {EGL_SURFACE_TYPE,
                         EGL_PBUFFER_BIT,
                         EGL_RENDERABLE_TYPE,
                         EGL_OPENGL_ES3_BIT,
                         EGL_RED_SIZE,
                         8,
                         EGL_GREEN_SIZE,
                         8,
                         EGL_BLUE_SIZE,
                         8,
                         EGL_ALPHA_SIZE,
                         8,
                         EGL_DEPTH_SIZE,
                         24,
                         EGL_SAMPLES,
                         0,
                         EGL_NONE};
        int n = 0;
        check(eglChooseConfig(d, args, &cfg, 1, &n) && n > 0, "config");
        EGLint screen[] = {EGL_WIDTH, width, EGL_HEIGHT, height, EGL_NONE};
        p = eglCreatePbufferSurface(d, cfg, screen);
        check(p != EGL_NO_SURFACE, "pbuffer");
        EGLint request[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
        ctx = eglCreateContext(d, cfg, EGL_NO_CONTEXT, request);
        check(ctx != EGL_NO_CONTEXT, "context");
        check(eglMakeCurrent(d, p, p, ctx), "current");
        if (aa > 0) {
            auto makeFbo = [&](GLuint& fb, int samples) {
                glGenFramebuffers(1, &fb);
                glBindFramebuffer(GL_FRAMEBUFFER, fb);
                GLuint r[2];
                glGenRenderbuffers(2, r);
                for (int i = 0; i < 2; i++) {
                    glBindRenderbuffer(GL_RENDERBUFFER, r[i]);
                    glRenderbufferStorageMultisample(GL_RENDERBUFFER, samples,
                                                     i ? GL_DEPTH_COMPONENT24 : GL_RGBA8, w, h);
                    glFramebufferRenderbuffer(GL_FRAMEBUFFER, i ? GL_DEPTH_ATTACHMENT : GL_COLOR_ATTACHMENT0,
                                              GL_RENDERBUFFER, r[i]);
                }
                check(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE, "fbo");
            };
            makeFbo(dst, 0);
            makeFbo(ms, aa);
        }
        GLint samples = 0;
        glGetIntegerv(GL_SAMPLES, &samples);
        fprintf(stderr, "%dx%d, MSAA %d\n", width, height, samples);
    }
    void bind() { glBindFramebuffer(GL_FRAMEBUFFER, ms); }
    std::vector<unsigned char> pixels() {
        std::vector<unsigned char> data(4 * w * h);
        if (ms) {
            glBindFramebuffer(GL_READ_FRAMEBUFFER, ms);
            glBindFramebuffer(GL_DRAW_FRAMEBUFFER, dst);
            glBlitFramebuffer(0, 0, w, h, 0, 0, w, h, GL_COLOR_BUFFER_BIT, GL_NEAREST);
            glBindFramebuffer(GL_FRAMEBUFFER, dst);
        }
        glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, data.data());
        bind();
        auto err = glGetError();
        if (err != GL_NO_ERROR) {
            fprintf(stderr, "GL Error %04x\n", err);
            exit(1);
        }
        return data;
    }
    void capture(const char* dest) {
        auto data = pixels();
        if (!dest) {
            for (int y = h - 1; y >= 0; y--)
                fwrite(&data[4 * w * y], 4, w, stdout);
            return;
        }
        png_image img{};
        img.version = PNG_IMAGE_VERSION;
        img.width = w;
        img.height = h;
        img.format = PNG_FORMAT_RGBA;
        if (!png_image_write_to_file(&img, dest, 0, data.data(), -w * 4, nullptr)) {
            fprintf(stderr, "Error PNG %s\n", img.message);
            exit(1);
        }
    }
    ~DisplayTest() {
        eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        eglDestroySurface(d, p);
        eglDestroyContext(d, ctx);
        eglTerminate(d);
    }
};
