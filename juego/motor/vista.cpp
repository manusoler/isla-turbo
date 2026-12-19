#include "vista.h"
#include "modelos.h"
#include <zlib.h>
#include <cstddef>
extern "C" const unsigned char font_start[], font_end[];
namespace isla {
static const char* const worldVert = R"(#version 300 es
precision highp float;
layout(location=0) in vec3 position;
layout(location=1) in vec4 paint;
layout(location=2) in vec4 normal;
layout(location=3) in vec2 st;
uniform mat4 vp;
uniform vec3 eye;
out highp vec3 pos;
out highp vec3 norm;
out highp vec2 uv;
out highp vec3 color;

flat out highp int kind;
void main(){
    gl_Position=vp*vec4(position,1.0);
    pos=position;
    norm=normal.xyz;
    color=paint.rgb;
    kind=int(paint.w*255.0+0.5);
    uv=st;

}
)";
static const char* const worldFrag = R"(#version 300 es
precision highp float;
precision highp sampler2DShadow;
in vec3 pos;
in vec3 norm;
in vec2 uv;
in vec3 color;

flat in int kind;
uniform sampler2D font;
uniform sampler2DShadow shadows;
uniform vec3 eye;
uniform float time;
uniform float winter;
uniform float hasMap;
uniform float opacity;
// Centro proyectado del piloto y distancia límite de los objetos de primer plano.
// Un límite negativo marca los monstruos que se dibujan con transparencia parcial.
uniform vec4 viewPort;
out vec4 outColor;
float grain(vec2 a) {
    vec3 p=fract(vec3(a.xyx)*vec3(.1031,.1030,.0973));
    p+=dot(p,p.yzx+33.33);
    return fract((p.x+p.y)*p.z);
}
void main() {
    if(viewPort.w*gl_FragCoord.w>1. && pos.y>.39){
        vec2 st=(gl_FragCoord.xy-viewPort.xy)*viewPort.z;
        float d2=dot(st,st);
        if(d2<.84)discard;
    }
    vec3 haze=mix(vec3(.735,.9,.988),vec3(.86,.91,.96),winter);
    float dist=length(pos-eye);
    float t=clamp(dist*.0046,0.,1.);
    float fog=t*(.17+.678*t);
    if(kind==7)fog=.49;
    if(kind==10)fog=.092;
    if(kind==5)fog=smoothstep(35.,351.,dist);
    vec3 c=color;
    vec3 N=norm;
    if(kind==11){
        vec2 st=abs(uv*2.-1.);
        float dark=1.-smoothstep(.41,1.,dot(st*st,st*st));
        outColor=vec4(c,dark*.48);
        return;
    }
    if(kind==6){
        if(texture(font,uv).r<.37)discard;
    }
    if(kind==5){
        vec2 a=pos.xz;
        float b=sin(a.x*1.637+time)*.245+sin(a.y*3.1+time*1.481)*.28+sin(a.x*.643+a.y*4.52-time*.46)*.26;
        float foam=clamp(1.-(max(abs(a.x),abs(a.y))-180.)*.091,0.,1.);
        c=mix(vec3(.067,.553,.821),vec3(.141,.842,.862),.18+.75*foam+b*.255);
        c+=.39*smoothstep(.555,.721,b)+.32*smoothstep(.93,1.,foam+.15*b);
        c=mix(c,vec3(.74,.88,.95)+.1*smoothstep(.3,.7,b),winter*.85);
    }else if(kind==10){
        c=mix(vec3(.737,.901,1.),c,smoothstep(-.86,.47,N.y));
    }else if(kind!=1 && kind!=6){
        const vec3 sun=vec3(-.413,.829,.377);
        float lit=max(dot(sun,N),0.);
        float shade=1.;
        if(hasMap>0. && kind!=7 && kind!=12){
            vec2 st=(pos.xz-vec2(-.5,.455)*pos.y)/404.+.5;
            float depth=1.-(pos.y+2.+.128+.069*(1.-lit))/54.;
            shade=texture(shadows,vec3(st,depth));
        }
        if(kind==3||kind==4||kind==9||kind==13){
            vec2 a=pos.xz;
            float fade=clamp(1.-fog*6.66,0.,1.);
            c+=(grain(floor(a*15.28))-.5)*fade*(kind==3?.047:.031);
            if(kind==13){
                vec2 p=abs(fract(a*.554)-.5);
                c-=.094*smoothstep(.484,.497,max(p.x,p.y))*fade;
            }else if(kind==3){
                float lane=min(abs(mod(a.x,60.)-30.),abs(mod(a.y,60.)-30.));
                c+=.028*(1.-smoothstep(.2,2.,abs(lane-3.5)));
            }else if(kind==4){
                c+=.019*step(.5,fract((a.x+a.y*.365)/6.7));
            }
        }
        vec3 ambient=vec3(.716,.774,.867)+.061*N.y;
        vec3 light=ambient+vec3(.318,.286,.22)*lit*shade;
        light*=mix(vec3(.876,.921,.96),vec3(1.),shade);
        if(kind==12)light=vec3(.96)+.25*lit;
        if(kind==2||kind==8||kind==15){
            vec3 V=normalize(eye-pos);
            vec3 refl=reflect(-V,N);
            float rim=1.-abs(dot(N,V));
            float spec=pow(max(0.,dot(refl,sun)),36.);
            if(kind==2){
                float top=smoothstep(-.39,.855,refl.y);
                c=mix(c*.669,vec3(.43,.817,.988),top*.866);
                c+=.115*rim+.061*step(.883,fract((pos.x+pos.z+pos.y*.528)*.44));
                c*=.936+.15*shade;
            }
            if(kind==8){
                c+=vec3(.118,.157,.189)*(rim*rim+.42*max(refl.y,0.))+.55*spec*shade;
                light+=.082;
            }
            if(kind==15)c=mix(c,vec3(.246,.463,.613),smoothstep(.39,.66,-refl.y)*.65)+spec*.76;
        }
        c*=light;
        if(kind==7)c+=.031*N.y;
    }
    float alpha=opacity;
    if(viewPort.w<0.){
        vec2 st=(gl_FragCoord.xy-viewPort.xy)*viewPort.z;
        st.x*=1.24;
        alpha=mix(opacity,1.,smoothstep(.72,2.38,dot(st,st)));
    }
    outColor=vec4(mix(c,haze,fog),alpha);
}
)";
static const char* const shadowVert = R"(#version 300 es
precision highp float;
layout(location=0) in vec3 p;
void main(){
    gl_Position=vec4((p.xz-vec2(-.50,.455)*p.y)/202.,1.-2.*(p.y+2.)/54.,1.);
}
)";
static const char* const shadowFrag = R"(#version 300 es
precision mediump float;
void main(){}
)";
static const char* const skyVert = R"(#version 300 es
precision highp float;
uniform vec3 forward,side,up;
out highp vec3 ray;
void main(){
    vec2 p=vec2(gl_VertexID==1?3.:-1.,gl_VertexID==2?3.:-1.);
    ray=forward+p.x*side+p.y*up;
    gl_Position=vec4(p,.999,1.);
}
)";
static const char* const skyFrag = R"(#version 300 es
precision highp float;
in vec3 ray;
out vec4 outColor;
uniform float winter;
void main(){
    vec3 d=normalize(ray);
    vec3 sky=mix(vec3(.817,.95,1.),vec3(.09,.676,1.),smoothstep(-.12,.484,d.y));
    sky=mix(sky,vec3(.087,.442,.958),smoothstep(.32,1.,d.y));
    sky=mix(sky,mix(vec3(.9,.93,.97),vec3(.56,.68,.86),smoothstep(-.1,.9,d.y)),winter*.85);
    float a=dot(d,normalize(vec3(-.45,.53,.55)));
    sky+=vec3(1.,.844,.535)*(.224*pow(max(a,0.),16.)+smoothstep(.9957,.997,a));
    outColor=vec4(sky,1.);
}
)";
static const char* const overlayVert = R"(#version 300 es
precision highp float;
layout(location=0) in vec2 position;
layout(location=1) in vec4 paint;
layout(location=2) in vec2 st;
uniform vec2 size;
out highp vec4 color;
out highp vec2 uv;
void main(){
    gl_Position=vec4(position*vec2(2.,-2.)/size+vec2(-1.,1.),0.,1.);
    uv=st;color=paint;
}
)";
static const char* const overlayFrag = R"(#version 300 es
precision highp float;
in vec4 color;
in vec2 uv;
uniform sampler2D font;
uniform sampler2D portraits;
out vec4 outColor;
void main(){
    outColor=color;
    if(uv.x>1.5){
        vec4 portrait=texture(portraits,uv-vec2(2.,0.));
        outColor.rgb*=portrait.rgb/max(.001,portrait.a);
        outColor.a*=portrait.a;
    }else if(uv.x>=0.)outColor.a*=texture(font,uv).r;
}
)";
static GLuint program(const char* vs, const char* fs) {
    auto compile = [](GLenum type, const char* str) {
        GLuint id = glCreateShader(type);
        glShaderSource(id, 1, &str, nullptr);
        glCompileShader(id);
        GLint ok;
        glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
        if (!ok) {
            char msg[2048]{};
            glGetShaderInfoLog(id, sizeof(msg), nullptr, msg);
            INFO("GLSL: %s", msg);
        }
        return id;
    };
    GLuint v = compile(GL_VERTEX_SHADER, vs), f = compile(GL_FRAGMENT_SHADER, fs);
    GLuint id = glCreateProgram();
    glAttachShader(id, v);
    glAttachShader(id, f);
    glLinkProgram(id);
    glDeleteShader(v);
    glDeleteShader(f);
    GLint ok;
    glGetProgramiv(id, GL_LINK_STATUS, &ok);
    if (!ok) {
        char msg[2048]{};
        glGetProgramInfoLog(id, sizeof(msg), nullptr, msg);
        INFO("GL: %s", msg);
        glDeleteProgram(id);
        return 0;
    }
    return id;
}
static void attr(GLuint index, GLint count, GLenum type, bool normalized, int step, size_t offset) {
    glVertexAttribPointer(index, count, type, normalized, step, reinterpret_cast<const void*>(offset));
    glEnableVertexAttribArray(index);
}
void Render::Batch::bind(const Mesh& m, bool dyn) {
    n = m.indices.size();
    if (!n)
        return;
    if (!vao) {
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glGenBuffers(1, &ibo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
        attr(0, 3, GL_FLOAT, false, sizeof(Vert), 0);
        attr(1, 4, GL_UNSIGNED_BYTE, true, sizeof(Vert), offsetof(Vert, color));
        attr(2, 4, GL_BYTE, true, sizeof(Vert), offsetof(Vert, nx));
        attr(3, 2, GL_UNSIGNED_SHORT, true, sizeof(Vert), offsetof(Vert, u));
    } else {
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
    }
    GLenum how = dyn ? GL_STREAM_DRAW : GL_STATIC_DRAW;
    glBufferData(GL_ARRAY_BUFFER, m.vertices.size() * sizeof(Vert), m.vertices.data(), how);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, n * sizeof(uint32_t), m.indices.data(), how);
}
void Render::Batch::draw() const {
    if (n) {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, n, GL_UNSIGNED_INT, nullptr);
    }
}
void Render::Batch::range(int start, int count) const {
    if (count <= 0)
        return;
    glBindVertexArray(vao);
    glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_INT,
                   reinterpret_cast<const void*>(sizeof(uint32_t) * size_t(start)));
}
void Render::lightMap() {
    int maxSize = 0;
    glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxSize);
    GLuint fb;
    glGenFramebuffers(1, &fb);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glGenTextures(1, &map);
    glBindTexture(GL_TEXTURE_2D, map);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    for (int res : {3072, 2048, 1024, 1}) {
        if (res > maxSize)
            continue;
        glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT16, res, res, 0, GL_DEPTH_COMPONENT,
                     GL_UNSIGNED_SHORT, nullptr);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, map, 0);
        GLenum none = GL_NONE;
        glDrawBuffers(1, &none);
        glReadBuffer(GL_NONE);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
            shadowRes = res;
            break;
        }
    }
    if (shadowRes > 1 && shadow) {
        glUseProgram(shadow);
        glViewport(0, 0, shadowRes, shadowRes);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glClearDepthf(1);
        glClear(GL_DEPTH_BUFFER_BIT);
        for (auto& part : parts)
            if (part.radius > 0)
                part.data.draw();
    } else
        shadowRes = 0;
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteFramebuffers(1, &fb);
}
// Al viajar de isla se vuelve a subir el paisaje, que conserva el mismo número de piezas.
void Render::reload(Island& land) {
    for (size_t i = 0; i < land.scenes.size(); i++) {
        auto& s = land.scenes[i];
        if (i >= parts.size())
            parts.push_back({});
        parts[i].center = s.center;
        parts[i].radius = s.extent;
        parts[i].covers = std::move(s.mesh.covers);
        parts[i].data.bind(s.mesh);
        s.mesh.free();
    }
    winter = land.theme;
    if (map)
        glDeleteTextures(1, &map);
    map = 0;
    lightMap();
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}
bool Render::init(Island& land) {
    // Esta función se ejecuta una vez por contexto EGL.
    *this = Render();
    INFO("GL %s, %s", glGetString(GL_VERSION), glGetString(GL_RENDERER));
    world = program(worldVert, worldFrag);
    sky = program(skyVert, skyFrag);
    overlay = program(overlayVert, overlayFrag);
    shadow = program(shadowVert, shadowFrag);
    if (!world || !sky || !overlay)
        return false;
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glDisable(GL_DITHER);
    vector<uint8_t> bytes(2048 * 1024);
    unsigned long n = bytes.size();
    if (uncompress(bytes.data(), &n, font_start, (uintptr_t)font_end - (uintptr_t)font_start) != Z_OK)
        return false;
    glGenTextures(1, &atlas);
    glBindTexture(GL_TEXTURE_2D, atlas);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, 2048, 1024, 0, GL_RED, GL_UNSIGNED_BYTE, bytes.data());
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glGenerateMipmap(GL_TEXTURE_2D);
    winter = land.theme;
    for (auto& s : land.scenes) {
        parts.push_back({{}, s.center, s.extent, std::move(s.mesh.covers)});
        parts.back().data.bind(s.mesh);
        s.mesh.free();
    }
    lightMap();
    glGenVertexArrays(1, &hudVao);
    glBindVertexArray(hudVao);
    glGenBuffers(1, &hudVbo);
    glBindBuffer(GL_ARRAY_BUFFER, hudVbo);
    attr(0, 2, GL_FLOAT, false, sizeof(Pixel), 0);
    attr(1, 4, GL_UNSIGNED_BYTE, true, sizeof(Pixel), offsetof(Pixel, color));
    attr(2, 2, GL_FLOAT, false, sizeof(Pixel), offsetof(Pixel, u));
    glUseProgram(world);
    glUniform1i(glGetUniformLocation(world, "font"), 0);
    glUniform1i(glGetUniformLocation(world, "shadows"), 1);
    glUniform1f(glGetUniformLocation(world, "hasMap"), shadowRes ? 1 : 0);
    glUseProgram(overlay);
    glUniform1i(glGetUniformLocation(overlay, "font"), 0);
    glUniform1i(glGetUniformLocation(overlay, "portraits"), 2);
    makePortraits();
    glBindVertexArray(0);
    return true;
}
static void uniform3(GLuint prog, const char* key, V3 value) {
    glUniform3f(glGetUniformLocation(prog, key), value.x, value.y, value.z);
}
// Se renderizan una vez por contexto. En cada cuadro del vestuario solo se anima el modelo central.
void Render::makePortraits() {
    constexpr int tile = 192, side = tile * 4;
    GLuint fb, depth;
    glGenFramebuffers(1, &fb);
    glBindFramebuffer(GL_FRAMEBUFFER, fb);
    glGenRenderbuffers(1, &depth);
    glBindRenderbuffer(GL_RENDERBUFFER, depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT16, side, side);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depth);
    glActiveTexture(GL_TEXTURE2);
    glGenTextures(1, &portraits);
    glBindTexture(GL_TEXTURE_2D, portraits);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, side, side, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, portraits, 0);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE) {
        glClearColor(0, 0, 0, 0);
        glDepthMask(GL_TRUE);
        glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
        glEnable(GL_DEPTH_TEST);
        glUseProgram(world);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, map);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, atlas);
        glUniform1f(glGetUniformLocation(world, "hasMap"), 0);
        glUniform1f(glGetUniformLocation(world, "opacity"), 1);
        Mesh hero;
        for (int i = 0; i < outfitCount; ++i) {
            hero.clear();
            hero.pose = Pose{}.yaw(PI - (i == 12 ? .528f : .229f));
            walker(hero, 0, 0, 1.18f, paints[0], i);
            moving.bind(hero, true);
            glViewport((i % 4) * tile, (i / 4) * tile, tile, tile);
            float zoom = i == 11 ? 24.7f : i == 4 || i == 10 || i == 9 || i == 12 ? 22.4f : 20.48f;
            V3 eye{0, 1.916f, 4.14f}, aim{0, i == 4 || i == 10 || i == 9 || i == 12 ? 1.716f : 1.591f, 0};
            Mat vp = Mat::perspective(tanf(zoom * DEG * .5f), 1) * Mat::view(eye, aim - eye);
            glUniformMatrix4fv(glGetUniformLocation(world, "vp"), 1, GL_FALSE, vp.v);
            uniform3(world, "eye", eye);
            moving.draw();
        }
        glUniform1f(glGetUniformLocation(world, "hasMap"), shadowRes ? 1 : 0);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glDeleteRenderbuffers(1, &depth);
    glDeleteFramebuffers(1, &fb);
    glActiveTexture(GL_TEXTURE2);
    glGenerateMipmap(GL_TEXTURE_2D);
    glActiveTexture(GL_TEXTURE0);
}
void Render::frame(Camera cam, Screen s, const Mesh& m, const Mesh& shadows, const Canvas& ui, float time) {
    cam.aspect = s.w / s.h;
    glViewport(0, 0, s.width, s.height);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    glClear(GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT);
    V3 f = cam.front(), r = cam.right(), up = cross(r, f);
    glDisable(GL_DEPTH_TEST);
    glUseProgram(sky);
    uniform3(sky, "forward", f);
    uniform3(sky, "side", r * (cam.aspect * cam.tangent()));
    uniform3(sky, "up", up * cam.tangent());
    glUniform1f(glGetUniformLocation(sky, "winter"), winter);
    glBindVertexArray(0);
    glDrawArrays(GL_TRIANGLES, 0, 3);
    glUseProgram(world);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LEQUAL);
    auto projection = Mat::perspective(cam.tangent(), cam.aspect);
    projection.v[8] = -cam.offset;
    Mat vp = projection * Mat::view(cam.p, f);
    glUniformMatrix4fv(glGetUniformLocation(world, "vp"), 1, GL_FALSE, vp.v);
    uniform3(world, "eye", cam.p);
    glUniform1f(glGetUniformLocation(world, "winter"), winter);
    glUniform1f(glGetUniformLocation(world, "time"), time);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, map);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, atlas);
    V3 left = (f * (cam.tangent() * cam.aspect * (1 + cam.offset)) + r).unit(),
       right = (f * (cam.tangent() * cam.aspect * (1 - cam.offset)) - r).unit();
    struct Near {
        const Batch* data;
        int first, count;
        float alpha;
    };
    array<Near, 32> fronts{};
    int nfronts = 0;
    GLint alpha = glGetUniformLocation(world, "opacity");
    glUniform1f(alpha, 1);
    GLint cut = glGetUniformLocation(world, "viewPort");
    V screenPos;
    const bool protect = cam.guard > 0 && cam.project(cam.subject, screenPos, s);
    if (protect) {
        glUniform4f(cut, screenPos.x * s.px, (s.h - screenPos.z) * s.px, 1.f / (cam.guard * s.height),
                    dot(f, cam.subject - cam.p) - .207f);
    } else
        glUniform4f(cut, 0, 0, 0, 0);
    for (auto& b : parts) {
        if (b.radius > 0 && b.radius < 110) {
            V3 delta = at(b.center, 13.8f) - cam.p;
            if (delta.len2() > sq(257 + b.radius))
                continue;
            if (dot(delta, left) < -b.radius - 14 || dot(delta, right) < -b.radius - 14)
                continue;
        }
        int start = 0;
        if (cam.guard > 0 && (b.center - cam.p.flat()).len2() < sq(b.radius + 18.f)) {
            for (const auto& item : b.covers) {
                if (nfronts >= int(fronts.size()) || (item.center - cam.p).len2() > sq(27.f))
                    continue;
                // Distancia de la línea de visión a la copa, sombrilla o toldo.
                float d = 2.54f;
                for (int i = 0; i < 14; i++) {
                    V3 p = mix(cam.p, cam.subject, i / 14.f) - item.center;
                    float gap = std::max(
                        {fabsf(p.x) - item.half.x, fabsf(p.y) - item.half.y, fabsf(p.z) - item.half.z});
                    d = std::min(d, gap);
                }
                if (d > 1.17f)
                    continue;
                b.data.range(start, item.first - start);
                start = item.first + item.count;
                fronts[nfronts++] = {&b.data, item.first, item.count,
                                     .105f + .895f * smooth((d - .062f) / 1.108f)};
            }
        }
        b.data.range(start, b.data.n - start);
    }
    glUniform4f(cut, 0, 0, 0, 0);
    moving.bind(m, true);
    // Los monstruos pueden rodear al protagonista. Atenuar solo los que se interponen
    // entre él y la cámara, sin girarla ni alterar el movimiento del joystick.
    int from = 0;
    const int staticCount = nfronts;
    if (protect) {
        const float distance = std::max(.1f, dot(cam.subject - cam.p, f));
        for (const auto& item : m.covers) {
            if (nfronts == int(fronts.size()))
                break;
            const V3 d = item.center - cam.subject;
            const float ahead = -dot(d, f);
            if (ahead <= 0)
                continue;
            const float scale = sat(1 - ahead / distance);
            const float side = item.half.x + .94f * scale - fabsf(dot(d, r));
            const float height = item.half.y + 1.29f * scale - fabsf(dot(d, up));
            const float overlap = smooth(ahead / .87f) * smooth(std::min(side, height) / .84f);
            if (overlap < .004f)
                continue;
            moving.range(from, item.first - from);
            from = item.first + item.count;
            fronts[nfronts++] = {&moving, item.first, item.count, 1.f - .853f * overlap};
        }
    }
    moving.range(from, moving.n - from);
    glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    shades.bind(shadows, true);
    shades.draw();
    if (nfronts) {
        // Una sola cara por píxel, incluso en las copas con muchas hojas.
        glDepthMask(GL_TRUE);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        for (int i = 0; i < nfronts; i++)
            fronts[i].data->range(fronts[i].first, fronts[i].count);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glDepthMask(GL_FALSE);
        glDepthFunc(GL_EQUAL);
        for (int i = 0; i < nfronts; i++) {
            const auto& c = fronts[i];
            if (i == staticCount)
                glUniform4f(cut, screenPos.x * s.px, (s.h - screenPos.z) * s.px,
                            1.f / (cam.guard * s.height), -1.f);
            glUniform1f(alpha, c.alpha);
            c.data->range(c.first, c.count);
        }
        glDepthFunc(GL_LEQUAL);
    }
    glDisable(GL_DEPTH_TEST);
    if (!ui.points.empty()) {
        glUseProgram(overlay);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, portraits);
        glActiveTexture(GL_TEXTURE0);
        glUniform2f(glGetUniformLocation(overlay, "size"), s.w, s.h);
        glBindVertexArray(hudVao);
        glBindBuffer(GL_ARRAY_BUFFER, hudVbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(Pixel) * ui.points.size(), ui.points.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, ui.points.size());
    }
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}
} // namespace isla
