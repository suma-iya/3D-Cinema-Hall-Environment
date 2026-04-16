/*
 * 3D CINEMA HALL  –  Enhanced with Large Popcorn Stall + 4-Mode Texture Mapping
 *                    + Washroom behind stall back wall with animated door (key P)
 *
 * TEXTURE MODES:
 *   Mode 0 : No texture — flat color only
 *   Mode 1 : Raw texture, no lighting
 *   Mode 2 : Fragment Phong + texture blended with objectColor
 *   Mode 3 : Gouraud vertex lighting + texture
 *
 * CONTROLS:
 *   W/S/A/D   move  |  E/Q up/down  |  X/C pitch  |  Y/H yaw  |  Z/V roll
 *   1 Dir  2 Point  3 Spot  5 Ambient  6 Diffuse  7 Specular  8 Emissive
 *   9  cycle viewports
 *   T/F/N/U  raw-texture toggles
 *   4        washroom ceiling light on/off
 *   P        open / close washroom door
 *   ESC      quit
 */

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cmath>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "washroom.h"

// ─── Camera ───────────────────────────────────────────────────────────────────
glm::vec3 cameraPos   = glm::vec3(0.0f, 3.0f, 10.0f);
glm::vec3 cameraFront = glm::vec3(0.0f, -0.2f, -1.0f);
glm::vec3 cameraUp    = glm::vec3(0.0f,  1.0f,  0.0f);
float pitch = -10.0f, yaw = -90.0f, roll = 0.0f;

// ─── Default camera position for reset ────────────────────────────────────────
static const glm::vec3 DEFAULT_CAMERA_POS   = glm::vec3(0.0f, 3.0f, 10.0f);
static const glm::vec3 DEFAULT_CAMERA_FRONT = glm::vec3(0.0f, -0.2f, -1.0f);
static const float     DEFAULT_PITCH = -10.0f, DEFAULT_YAW = -90.0f, DEFAULT_ROLL = 0.0f;

// ─── Camera modes ─────────────────────────────────────────────────────────────
enum class CameraMode { FREE, ORBIT, TOP_VIEW };
static CameraMode cameraMode = CameraMode::FREE;
static float orbitAngle = 0.0f;
static float orbitRadius = 15.0f;
static float orbitHeight = 5.0f;

// ─── Lighting toggles ─────────────────────────────────────────────────────────
bool directionalLightOn = true, pointLightsOn = true, spotLightOn = true;
bool ambientOn = true, diffuseOn = true, specularOn = true, emissiveOn = false;

// ─── Raw-texture toggles ──────────────────────────────────────────────────────
bool screenRawTex = true;
bool floorRawTex  = false;
bool coneRawTex   = false;
bool wallRawTex   = false;

// ─── Washroom door state ──────────────────────────────────────────────────────
static const float WDOOR_LO  = -31.5f;
static const float WDOOR_HI  = -28.5f;
static const float WDOOR_H   =  4.67f;
static const float WDOOR_Z   = -20.0f;

static bool  wdoorOpen       = false;
static float wdoorAngle      = 0.0f;
static bool  wdoorAnimating  = false;

// ─── Hall ↔ Stall swing gate ──────────────────────────────────────────────────
static bool  gateOpen      = false;
static float gateAngle     = 0.0f;      // current interpolated angle  (degrees)
static float gateTarget    = 0.0f;      // target: 0 = closed, 90 = open
static bool  gateAnimating = false;

// ─── Solar System Animation State ─────────────────────────────────────────
static bool solarAnimPaused = false;
static float solarTime = 0.0f;

struct Planet {
    float orbitRadius;
    float size;
    float orbitSpeed;
    float rotSpeed;
    glm::vec3 color;
    unsigned int texture;
    bool hasRing;
};
static Planet planets[8] = {
    {0.7f,  0.12f, 4.0f, 3.0f, {0.7f,  0.35f, 0.15f}, 0, false},   // Mercury - fastest
    {1.1f,  0.18f, 3.0f, 2.5f, {0.85f, 0.65f, 0.25f}, 0, false},  // Venus - very fast
    {1.6f,  0.20f, 2.5f, 2.0f, {0.2f,  0.4f,  0.8f }, 0, false}, // Earth - moderate
    {2.1f,  0.14f, 2.0f, 1.8f, {0.65f, 0.25f, 0.15f}, 0, false}, // Mars - slower
    {2.9f,  0.38f, 1.2f, 1.5f, {0.85f, 0.75f, 0.55f}, 0, false},  // Jupiter - slow
    {3.8f,  0.32f, 1.0f, 1.2f, {0.82f, 0.71f, 0.45f}, 0, true},  // Saturn - slower
    {4.7f,  0.22f, 0.7f, 0.9f, {0.55f, 0.78f, 0.85f}, 0, false},  // Uranus - very slow
    {5.5f,  0.21f, 0.5f, 0.8f, {0.25f, 0.40f, 0.80f}, 0, false}   // Neptune - slowest
};

// ─── Forward declarations ──────────────────────────────────────────────────
void updateWashroomFan();
void updateWashroomDoorAnim();
void updateGateAnim();

int   activeViewport = 0;
float deltaTime = 0.0f, lastFrame = 0.0f;

const unsigned int SCR_WIDTH  = 1280;
const unsigned int SCR_HEIGHT = 720;
int framebufferWidth = SCR_WIDTH, framebufferHeight = SCR_HEIGHT;

// ─── Texture handles ──────────────────────────────────────────────────────────
unsigned int tex_brick   = 0;
unsigned int tex_carpet  = 0;
unsigned int tex_ceiling = 0;
unsigned int tex_screen  = 0;
unsigned int tex_wood    = 0;
unsigned int tex_green   = 0;
unsigned int tex_traffic = 0;
unsigned int tex_tile    = 0;
unsigned int tex_mercury = 0;
unsigned int tex_venus   = 0;
unsigned int tex_earth   = 0;
unsigned int tex_mars    = 0;
unsigned int tex_jupiter = 0;
unsigned int tex_saturn  = 0;
unsigned int tex_uranus  = 0;
unsigned int tex_neptune = 0;
unsigned int tex_sun     = 0;

// ─── Geometry buffers ─────────────────────────────────────────────────────────
std::vector<float>        sphereVertices;
std::vector<unsigned int> sphereIndices;
unsigned int sphereVAO, sphereVBO, sphereEBO;

std::vector<float>        coneVertices;
std::vector<unsigned int> coneIndices;
unsigned int coneVAO, coneVBO, coneEBO;

std::vector<float> cylVertices;
unsigned int cylVAO2, cylVBO2;
int cylCount2 = 0;

unsigned int texCubeVAO, texCubeVBO, texCubeEBO;

// ═════════════════════════════════════════════════════════════════════════════
//  TEXTURE LOADER
// ═════════════════════════════════════════════════════════════════════════════
unsigned int loadTexture(const char* path){
    unsigned int id; glGenTextures(1,&id);
    int w,h,ch; stbi_set_flip_vertically_on_load(true);
    unsigned char* data=stbi_load(path,&w,&h,&ch,0);
    if(data){
        GLenum fmt=(ch==1)?GL_RED:(ch==3)?GL_RGB:GL_RGBA;
        glBindTexture(GL_TEXTURE_2D,id);
        glTexImage2D(GL_TEXTURE_2D,0,fmt,w,h,0,fmt,GL_UNSIGNED_BYTE,data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
        std::cout<<"Loaded texture: "<<path<<" ("<<w<<"x"<<h<<")\n";
    } else {
        std::cout<<"WARNING: texture not found: "<<path<<" — using flat color\n";
        unsigned char white[]={255,255,255};
        glBindTexture(GL_TEXTURE_2D,id);
        glTexImage2D(GL_TEXTURE_2D,0,GL_RGB,1,1,0,GL_RGB,GL_UNSIGNED_BYTE,white);
    }
    stbi_image_free(data); return id;
}

// ═════════════════════════════════════════════════════════════════════════════
//  TEXTURED CUBE SETUP
// ═════════════════════════════════════════════════════════════════════════════
void setupTexturedCube(){
    float v[]={
        -0.5f,-0.5f, 0.5f,  0,0,1,  0,0,
         0.5f,-0.5f, 0.5f,  0,0,1,  1,0,
         0.5f, 0.5f, 0.5f,  0,0,1,  1,1,
        -0.5f, 0.5f, 0.5f,  0,0,1,  0,1,
        -0.5f,-0.5f,-0.5f,  0,0,-1, 1,0,
         0.5f,-0.5f,-0.5f,  0,0,-1, 0,0,
         0.5f, 0.5f,-0.5f,  0,0,-1, 0,1,
        -0.5f, 0.5f,-0.5f,  0,0,-1, 1,1,
        -0.5f, 0.5f,-0.5f,  0,1,0,  0,1,
         0.5f, 0.5f,-0.5f,  0,1,0,  1,1,
         0.5f, 0.5f, 0.5f,  0,1,0,  1,0,
        -0.5f, 0.5f, 0.5f,  0,1,0,  0,0,
        -0.5f,-0.5f,-0.5f,  0,-1,0, 0,0,
         0.5f,-0.5f,-0.5f,  0,-1,0, 1,0,
         0.5f,-0.5f, 0.5f,  0,-1,0, 1,1,
        -0.5f,-0.5f, 0.5f,  0,-1,0, 0,1,
         0.5f,-0.5f,-0.5f,  1,0,0,  0,0,
         0.5f, 0.5f,-0.5f,  1,0,0,  0,1,
         0.5f, 0.5f, 0.5f,  1,0,0,  1,1,
         0.5f,-0.5f, 0.5f,  1,0,0,  1,0,
        -0.5f,-0.5f,-0.5f, -1,0,0,  1,0,
        -0.5f, 0.5f,-0.5f, -1,0,0,  1,1,
        -0.5f, 0.5f, 0.5f, -1,0,0,  0,1,
        -0.5f,-0.5f, 0.5f, -1,0,0,  0,0,
    };
    unsigned int idx[]={
         0, 1, 2, 2, 3, 0,   4, 5, 6, 6, 7, 4,
         8, 9,10,10,11, 8,  12,13,14,14,15,12,
        16,17,18,18,19,16,  20,21,22,22,23,20
    };
    glGenVertexArrays(1,&texCubeVAO); glGenBuffers(1,&texCubeVBO); glGenBuffers(1,&texCubeEBO);
    glBindVertexArray(texCubeVAO);
    glBindBuffer(GL_ARRAY_BUFFER,texCubeVBO);
    glBufferData(GL_ARRAY_BUFFER,sizeof(v),v,GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,texCubeEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(idx),idx,GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0);                glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

// ═════════════════════════════════════════════════════════════════════════════
//  GEOMETRY GENERATORS
// ═════════════════════════════════════════════════════════════════════════════
void generateSphere(float radius,int sectors,int stacks){
    sphereVertices.clear(); sphereIndices.clear();
    float sStep=2.f*3.14159265f/sectors, tStep=3.14159265f/stacks, inv=1.f/radius;
    for(int i=0;i<=stacks;++i){
        float ta=3.14159265f/2.f-i*tStep, xy=radius*cosf(ta), z=radius*sinf(ta);
        for(int j=0;j<=sectors;++j){
            float sa=j*sStep, x=xy*cosf(sa), y=xy*sinf(sa);
            sphereVertices.insert(sphereVertices.end(),{x,z,y, x*inv,z*inv,y*inv, (float)j/sectors,(float)i/stacks});
        }
    }
    for(int i=0;i<stacks;++i){
        int k1=i*(sectors+1), k2=k1+sectors+1;
        for(int j=0;j<sectors;++j,++k1,++k2){
            if(i!=0)        sphereIndices.insert(sphereIndices.end(),{(unsigned)k1,(unsigned)k2,(unsigned)k1+1});
            if(i!=stacks-1) sphereIndices.insert(sphereIndices.end(),{(unsigned)k1+1,(unsigned)k2,(unsigned)k2+1});
        }
    }
}
void setupSphereBuffers(){
    glGenVertexArrays(1,&sphereVAO); glGenBuffers(1,&sphereVBO); glGenBuffers(1,&sphereEBO);
    glBindVertexArray(sphereVAO);
    glBindBuffer(GL_ARRAY_BUFFER,sphereVBO);
    glBufferData(GL_ARRAY_BUFFER,sphereVertices.size()*sizeof(float),&sphereVertices[0],GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,sphereEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,sphereIndices.size()*sizeof(unsigned int),&sphereIndices[0],GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0);                glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}
void generateCone(float radius,float height,int sectors){
    coneVertices.clear(); coneIndices.clear();
    float step=2.f*3.14159265f/sectors;
    float sl=sqrtf(radius*radius+height*height), nby=radius/sl, nLen=height/sl;
    coneVertices.insert(coneVertices.end(),{0,height,0, 0,1,0, 0.5f,1.0f});
    for(int i=0;i<=sectors;++i){
        float a=i*step, x=radius*cosf(a), z=radius*sinf(a);
        coneVertices.insert(coneVertices.end(),{x,0,z, cosf(a)*nLen,nby,sinf(a)*nLen, (float)i/sectors,0.f});
    }
    for(int i=1;i<=sectors;++i)
        coneIndices.insert(coneIndices.end(),{0,(unsigned)i,(unsigned)i+1});
    int bc=(int)(coneVertices.size()/8);
    coneVertices.insert(coneVertices.end(),{0,0,0, 0,-1,0, 0.5f,0.5f});
    for(int i=1;i<=sectors;++i)
        coneIndices.insert(coneIndices.end(),{(unsigned)bc,(unsigned)i+1,(unsigned)i});
}
void setupConeBuffers(){
    glGenVertexArrays(1,&coneVAO); glGenBuffers(1,&coneVBO); glGenBuffers(1,&coneEBO);
    glBindVertexArray(coneVAO);
    glBindBuffer(GL_ARRAY_BUFFER,coneVBO);
    glBufferData(GL_ARRAY_BUFFER,coneVertices.size()*sizeof(float),&coneVertices[0],GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,coneEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,coneIndices.size()*sizeof(unsigned int),&coneIndices[0],GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0);                glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}
void generateCylinder(int segs){
    cylVertices.clear();
    const float r=0.5f, h=1.0f, PI=3.14159265f;
    for(int i=0;i<segs;++i){
        float t0=2.f*PI*(float)i/segs, t1=2.f*PI*(float)(i+1)/segs;
        float x0=r*cosf(t0),z0=r*sinf(t0), x1=r*cosf(t1),z1=r*sinf(t1);
        float u0=(float)i/segs, u1=(float)(i+1)/segs;
        auto push=[&](float x,float y,float z,float nx,float ny,float nz,float u,float v){
            cylVertices.insert(cylVertices.end(),{x,y,z,nx,ny,nz,u,v});
        };
        push(x0,-h/2,z0,x0,0,z0,u0,0); push(x1,-h/2,z1,x1,0,z1,u1,0);
        push(x0, h/2,z0,x0,0,z0,u0,1); push(x1,-h/2,z1,x1,0,z1,u1,0);
        push(x1, h/2,z1,x1,0,z1,u1,1); push(x0, h/2,z0,x0,0,z0,u0,1);
        push(0,h/2,0,0,1,0,0.5f,0.5f);
        push(x0,h/2,z0,0,1,0,0.5f+x0*0.5f,0.5f+z0*0.5f);
        push(x1,h/2,z1,0,1,0,0.5f+x1*0.5f,0.5f+z1*0.5f);
        push(0,-h/2,0,0,-1,0,0.5f,0.5f);
        push(x1,-h/2,z1,0,-1,0,0.5f+x1*0.5f,0.5f+z1*0.5f);
        push(x0,-h/2,z0,0,-1,0,0.5f+x0*0.5f,0.5f+z0*0.5f);
    }
    cylCount2=(int)(cylVertices.size()/8);
}
void setupCylinderBuffers(){
    glGenVertexArrays(1,&cylVAO2); glGenBuffers(1,&cylVBO2);
    glBindVertexArray(cylVAO2);
    glBindBuffer(GL_ARRAY_BUFFER,cylVBO2);
    glBufferData(GL_ARRAY_BUFFER,cylVertices.size()*sizeof(float),cylVertices.data(),GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)0);                glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float))); glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}

// ═════════════════════════════════════════════════════════════════════════════
//  SHADER / WINDOW HELPERS
// ═════════════════════════════════════════════════════════════════════════════
void framebuffer_size_callback(GLFWwindow*,int w,int h){
    framebufferWidth=w; framebufferHeight=h; glViewport(0,0,w,h);
}
std::string readShaderFile(const char* p){
    std::ifstream f; std::stringstream ss;
    f.exceptions(std::ifstream::failbit|std::ifstream::badbit);
    try{ f.open(p); ss<<f.rdbuf(); f.close(); return ss.str(); }
    catch(...){ std::cout<<"ERROR: cannot read "<<p<<"\n"; return ""; }
}
unsigned int compileShader(const char* code,GLenum type){
    unsigned int s=glCreateShader(type);
    glShaderSource(s,1,&code,NULL); glCompileShader(s);
    int ok; char log[512]; glGetShaderiv(s,GL_COMPILE_STATUS,&ok);
    if(!ok){ glGetShaderInfoLog(s,512,NULL,log); std::cout<<"Shader:\n"<<log<<"\n"; }
    return s;
}
unsigned int createShaderProgram(const char* vp,const char* fp){
    std::string vc=readShaderFile(vp), fc=readShaderFile(fp);
    unsigned int v=compileShader(vc.c_str(),GL_VERTEX_SHADER);
    unsigned int f=compileShader(fc.c_str(),GL_FRAGMENT_SHADER);
    unsigned int p=glCreateProgram();
    glAttachShader(p,v); glAttachShader(p,f); glLinkProgram(p);
    int ok; char log[512]; glGetProgramiv(p,GL_LINK_STATUS,&ok);
    if(!ok){ glGetProgramInfoLog(p,512,NULL,log); std::cout<<"Link:\n"<<log<<"\n"; }
    glDeleteShader(v); glDeleteShader(f); return p;
}

// ═════════════════════════════════════════════════════════════════════════════
//  MATH HELPERS
// ═════════════════════════════════════════════════════════════════════════════
glm::mat4 myRotate(const glm::mat4& m,float angle,const glm::vec3& axis){
    float c=cos(angle),s=sin(angle),omc=1-c; glm::vec3 a=glm::normalize(axis);
    float x=a.x,y=a.y,z=a.z; glm::mat4 r(1);
    r[0][0]=c+x*x*omc; r[0][1]=x*y*omc-z*s; r[0][2]=x*z*omc+y*s;
    r[1][0]=y*x*omc+z*s; r[1][1]=c+y*y*omc; r[1][2]=y*z*omc-x*s;
    r[2][0]=z*x*omc-y*s; r[2][1]=z*y*omc+x*s; r[2][2]=c+z*z*omc;
    return m*r;
}
glm::mat4 myProjection(float fov,float asp,float n,float f){
    float t=tan(fov/2); glm::mat4 r(0);
    r[0][0]=1/(asp*t); r[1][1]=1/t; r[2][2]=-(f+n)/(f-n);
    r[2][3]=-1; r[3][2]=-2*f*n/(f-n); return r;
}
glm::mat4 myOrthographic(float l,float r,float b,float t,float n,float f){
    glm::mat4 m(1);
    m[0][0]=2/(r-l); m[1][1]=2/(t-b); m[2][2]=-2/(f-n);
    m[3][0]=-(r+l)/(r-l); m[3][1]=-(t+b)/(t-b); m[3][2]=-(f+n)/(f-n);
    return m;
}

// ═════════════════════════════════════════════════════════════════════════════
//  DRAW HELPERS
// ═════════════════════════════════════════════════════════════════════════════
inline void bindTex(unsigned int sp, unsigned int tex, int mode){
    glUniform1i(glGetUniformLocation(sp,"useTexture"),mode);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glUniform1i(glGetUniformLocation(sp,"texture1"),0);
}

void drawTexCube(unsigned int sp,glm::mat4 view,glm::mat4 proj,
                 float x,float y,float z,float sx,float sy,float sz,
                 glm::vec3 color, unsigned int tex=0, int mode=0,
                 float angle=0.f,glm::vec3 axis={0,1,0}){
    glm::mat4 model=glm::translate(glm::mat4(1),{x,y,z});
    if(angle!=0) model=myRotate(model,angle,axis);
    model=glm::scale(model,{sx,sy,sz});
    glUniformMatrix4fv(glGetUniformLocation(sp,"model"),     1,GL_FALSE,glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sp,"view"),      1,GL_FALSE,glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sp,"projection"),1,GL_FALSE,glm::value_ptr(proj));
    glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(color));
    bindTex(sp,tex,mode);
    glBindVertexArray(texCubeVAO); glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
}

void drawCube(unsigned int VAO,unsigned int sp,glm::mat4 view,glm::mat4 proj,
              float x,float y,float z,float sx,float sy,float sz,
              glm::vec3 color,float angle=0.f,glm::vec3 axis={0,1,0}){
    glm::mat4 model=glm::translate(glm::mat4(1),{x,y,z});
    if(angle!=0) model=myRotate(model,angle,axis);
    model=glm::scale(model,{sx,sy,sz});
    glUniformMatrix4fv(glGetUniformLocation(sp,"model"),     1,GL_FALSE,glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sp,"view"),      1,GL_FALSE,glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sp,"projection"),1,GL_FALSE,glm::value_ptr(proj));
    glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(color));
    glUniform1i(glGetUniformLocation(sp,"useTexture"),0);
    glBindVertexArray(VAO); glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
}

void drawSphereScaled(unsigned int sp,glm::mat4 view,glm::mat4 proj,
                      float x,float y,float z,float sx,float sy,float sz,
                      glm::vec3 color, unsigned int tex=0, int mode=0){
    glm::mat4 model=glm::scale(glm::translate(glm::mat4(1),{x,y,z}),{sx,sy,sz});
    glUniformMatrix4fv(glGetUniformLocation(sp,"model"),     1,GL_FALSE,glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sp,"view"),      1,GL_FALSE,glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sp,"projection"),1,GL_FALSE,glm::value_ptr(proj));
    glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(color));
    bindTex(sp,tex,mode);
    glBindVertexArray(sphereVAO);
    glDrawElements(GL_TRIANGLES,(int)sphereIndices.size(),GL_UNSIGNED_INT,0);
}
void drawSphere(unsigned int sp,glm::mat4 view,glm::mat4 proj,
                float x,float y,float z,float r,glm::vec3 color){
    drawSphereScaled(sp,view,proj,x,y,z,r,r,r,color,0,0);
}

void drawPillowCylinder(unsigned int sp,glm::mat4 view,glm::mat4 proj,
                        float cx,float cy,float cz,
                        float diameter,float length,glm::vec3 color,
                        unsigned int tex=0,int mode=0){
    glm::mat4 model=glm::translate(glm::mat4(1.f),{cx,cy,cz});
    model=glm::rotate(model,glm::radians(90.f),{0.f,0.f,1.f});
    model=glm::scale(model,{diameter,length,diameter});
    glUniformMatrix4fv(glGetUniformLocation(sp,"model"),     1,GL_FALSE,glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sp,"view"),      1,GL_FALSE,glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sp,"projection"),1,GL_FALSE,glm::value_ptr(proj));
    glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(color));
    bindTex(sp,tex,mode);
    glBindVertexArray(cylVAO2); glDrawArrays(GL_TRIANGLES,0,cylCount2);
}
void drawCylinderUpright(unsigned int sp,glm::mat4 view,glm::mat4 proj,
                         float cx,float cy,float cz,
                         float diameter,float height,glm::vec3 color,
                         unsigned int tex=0,int mode=0){
    glm::mat4 model=glm::translate(glm::mat4(1.f),{cx,cy,cz});
    model=glm::scale(model,{diameter,height,diameter});
    glUniformMatrix4fv(glGetUniformLocation(sp,"model"),     1,GL_FALSE,glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sp,"view"),      1,GL_FALSE,glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sp,"projection"),1,GL_FALSE,glm::value_ptr(proj));
    glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(color));
    bindTex(sp,tex,mode);
    glBindVertexArray(cylVAO2); glDrawArrays(GL_TRIANGLES,0,cylCount2);
}

void drawTrafficCone(unsigned int VAO,unsigned int sp,glm::mat4 view,glm::mat4 proj,
                     float x,float z,float baseY=0.f){
    int coneBodyMode = coneRawTex ? 1 : 2;
    glm::mat4 model=glm::scale(glm::translate(glm::mat4(1.f),{x,baseY,z}),{0.18f,0.55f,0.18f});
    glUniformMatrix4fv(glGetUniformLocation(sp,"model"),1,GL_FALSE,glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sp,"view"),1,GL_FALSE,glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sp,"projection"),1,GL_FALSE,glm::value_ptr(proj));
    // ── Traffic cone: deep amber-orange body, clean white band ──────────────
    glUniform3f(glGetUniformLocation(sp,"objectColor"), 0.847f, 0.318f, 0.059f);
    bindTex(sp,tex_traffic, coneBodyMode);
    glBindVertexArray(coneVAO);
    glDrawElements(GL_TRIANGLES,(int)coneIndices.size(),GL_UNSIGNED_INT,0);
    model=glm::scale(glm::translate(glm::mat4(1.f),{x,baseY+0.18f,z}),{0.13f,0.06f,0.13f});
    glUniformMatrix4fv(glGetUniformLocation(sp,"model"),1,GL_FALSE,glm::value_ptr(model));
    glUniform3f(glGetUniformLocation(sp,"objectColor"), 0.949f, 0.945f, 0.933f);
    bindTex(sp,tex_traffic,1);
    glBindVertexArray(coneVAO);
    glDrawElements(GL_TRIANGLES,(int)coneIndices.size(),GL_UNSIGNED_INT,0);
    // Base: very dark charcoal
    drawCube(VAO,sp,view,proj,x,baseY+0.04f,z,0.24f,0.08f,0.24f,{0.094f,0.086f,0.082f});
}

void drawCeilingLEDLight(unsigned int sp, glm::mat4 view, glm::mat4 proj,
                         float cx, float cy, float cz, float panelRadius)
{
    // ── Material palette ──────────────────────────────────────────────────
    glm::vec3 housingOuter {0.220f, 0.218f, 0.212f};  // dark gunmetal housing
    glm::vec3 housingInner {0.310f, 0.306f, 0.298f};  // slightly lighter inner rim
    glm::vec3 bezelRing    {0.480f, 0.472f, 0.455f};  // polished pewter bezel
    glm::vec3 diffuserOuter{0.880f, 0.862f, 0.820f};  // warm off-white diffuser edge
    glm::vec3 diffuserMid  {0.968f, 0.952f, 0.900f};  // bright diffuser body
    glm::vec3 hotSpot      {1.000f, 0.992f, 0.960f};  // near-white hot centre
    glm::vec3 glowHalo     {0.996f, 0.960f, 0.820f};  // amber-tinted halo
    glm::vec3 ceilingBloom {0.980f, 0.945f, 0.780f};  // very soft bloom on ceiling

    const float houseH   = 0.28f;   // housing depth
    const float bezelH   = 0.08f;   // bezel lip height
    const float diffH    = 0.06f;   // diffuser panel thickness
    const float housingR = panelRadius + 0.30f;

    // 1. Recessed housing cylinder (dark outer shell)
    drawSphereScaled(sp, view, proj,
        cx, cy, cz,
        housingR, houseH, housingR, housingOuter);

    // 2. Inner housing (slightly inset, lighter)
    drawSphereScaled(sp, view, proj,
        cx, cy - houseH * 0.15f, cz,
        panelRadius + 0.14f, houseH * 0.85f, panelRadius + 0.14f, housingInner);

    // 3. Polished bezel ring — segmented for a faceted look
    const int bezelSegs = 40;
    for (int i = 0; i < bezelSegs; ++i) {
        float a = (float)i / bezelSegs * 2.f * 3.14159265f;
        float bx = cx + (panelRadius + 0.10f) * cosf(a);
        float bz = cz + (panelRadius + 0.10f) * sinf(a);
        drawSphereScaled(sp, view, proj,
            bx, cy - houseH * 0.05f, bz,
            0.18f, bezelH, 0.18f, bezelRing);
    }

    // 4. Outer diffuser disc (warm off-white, slightly below bezel) — use cube for visibility
    drawTexCube(sp, view, proj,
        cx, cy - houseH * 0.20f, cz,
        panelRadius * 2.0f, diffH, panelRadius * 2.0f,
        diffuserOuter, 0, 0);

    // 5. Mid diffuser layer (brighter, slightly raised) — use cube
    drawTexCube(sp, view, proj,
        cx, cy - houseH * 0.18f + diffH * 0.5f, cz,
        panelRadius * 1.56f, diffH * 0.8f, panelRadius * 1.56f,
        diffuserMid, 0, 0);

    // 6. Hot-spot centre (brightest, punchy) — use cube
    drawTexCube(sp, view, proj,
        cx, cy - houseH * 0.16f + diffH, cz,
        panelRadius * 0.76f, diffH * 0.7f, panelRadius * 0.76f,
        hotSpot, 0, 0);

    // 7. Subtle glow halo just outside the diffuser (bloom suggestion)
    drawSphereScaled(sp, view, proj,
        cx, cy - houseH * 0.30f, cz,
        panelRadius * 1.35f, diffH * 0.25f, panelRadius * 1.35f, glowHalo);

    // 8. Very faint ceiling bloom disc (light spilling onto ceiling surface)
    drawTexCube(sp, view, proj,
        cx, cy + 0.01f, cz,
        panelRadius * 4.4f, 0.012f, panelRadius * 4.4f,
        ceilingBloom, 0, 0);
}
void drawCeilingLights(unsigned int sp,glm::mat4 view,glm::mat4 proj){
    // drawCeilingLEDLight(sp,view,proj, 0.f,9.78f,-0.3f,2.8f);
}

// ═════════════════════════════════════════════════════════════════════════════
//  CINEMA HALL
// ═════════════════════════════════════════════════════════════════════════════
void drawFloor(unsigned int V,unsigned int sp,glm::mat4 v,glm::mat4 p){
    // Deep charcoal floor — almost black, lets the seats and screen pop
    drawTexCube(sp,v,p, 0,-0.1f,0, 28,0.1f,30, {0.082f,0.071f,0.094f}, 0, 0);
}
void drawWalls(unsigned int V,unsigned int sp,glm::mat4 v,glm::mat4 p){
    // Midnight indigo-charcoal walls — sophisticated cinema darkness
    glm::vec3 wc{0.102f, 0.090f, 0.129f};
    int wallMode      = wallRawTex ? 1 : 0;
    unsigned int wTex = wallRawTex ? tex_carpet : 0;
    drawTexCube(sp,v,p,  0.f, 5.f,-15.f,   28,   10,  0.2f,  wc, wTex, wallMode);
    drawTexCube(sp,v,p, 14.f, 5.f,  0.f,  0.2f,  10,  30,    wc, wTex, wallMode);
    drawTexCube(sp,v,p,-14.f, 5.f,  2.5f, 0.2f,  10,  25.f,  wc, wTex, wallMode);
    drawTexCube(sp,v,p,-14.f, 5.f,-14.1f, 0.2f,  10,   2.0f, wc, wTex, wallMode);
    drawTexCube(sp,v,p,-14.f, 6.5f,-11.5f,0.2f,   7.f, 3.0f, wc, wTex, wallMode);
}
void drawCeiling(unsigned int V, unsigned int sp, glm::mat4 v, glm::mat4 p){
    const float ceilY    = 10.0f;
    const float roomW    = 28.0f;
    const float roomD    = 30.0f;
    const float panelSize = 1.8f;
    const float panelGap  = 0.06f;
    const float panelDepth = 0.10f;   // thicker so it's visible

    glm::vec3 panelColor = {0.035f, 0.032f, 0.040f};
    glm::vec3 panelEdge  = {0.120f, 0.110f, 0.130f};  // brighter edge

    int cols = (int)((roomW - panelGap) / (panelSize + panelGap));
    int rows = (int)((roomD - panelGap) / (panelSize + panelGap));

    for(int row = 0; row < rows; ++row){
        for(int col = 0; col < cols; ++col){
            float x = -roomW*0.5f + panelGap + col*(panelSize+panelGap) + panelSize*0.5f;
            float z = -roomD*0.5f + panelGap + row*(panelSize+panelGap) + panelSize*0.5f;

            // Use drawTexCube (flat cube) instead of squashed sphere
            drawTexCube(sp, v, p,
                x, ceilY, z,
                panelSize, panelDepth, panelSize,
                panelColor, tex_ceiling, 2);

            // Bright edge trim using thin cubes
            drawTexCube(sp, v, p,
                x, ceilY - panelDepth*0.5f, z,
                panelSize + 0.04f, 0.04f, panelSize + 0.04f,
                panelEdge, 0, 0);
        }
    }

    // Stars — increased size significantly
    const int numStars = 200;
    static float starPositions[200][3];
    static float starBrightness[200];
    static bool starsInitialized = false;

    if(!starsInitialized){
        for(int i = 0; i < numStars; ++i){
            starPositions[i][0] = ((float)rand()/RAND_MAX - 0.5f) * (roomW - 1.0f);
            starPositions[i][1] = ceilY - 0.05f;
            starPositions[i][2] = ((float)rand()/RAND_MAX - 0.5f) * (roomD - 1.0f);
            starBrightness[i]   = 0.5f + ((float)rand()/RAND_MAX) * 0.5f;
        }
        starsInitialized = true;
    }

    for(int i = 0; i < numStars; ++i){
        float pulse = 0.85f + 0.15f * sinf((float)glfwGetTime() * 2.0f + i * 0.5f);
        float brightness = starBrightness[i] * pulse;
        glm::vec3 glowColor = {brightness, brightness * 0.96f, brightness};

        // Much larger — 0.08 minimum so they're actually visible
        float sz = 0.06f + 0.06f * brightness;
        drawSphereScaled(sp, v, p,
            starPositions[i][0], starPositions[i][1], starPositions[i][2],
            sz, sz, sz, glowColor);
    }
}
void drawScreen(unsigned int V,unsigned int sp,glm::mat4 v,glm::mat4 p){
    // ─── Cinematic Screen Frame ───────────────────────────────────────────
    // Screen dimensions: ultra-wide cinematic aspect ratio (2.35:1)
    // Positioned at center of front wall, slightly elevated
    
    float screenCenterX = 0.0f;
    float screenCenterY = 5.8f;           // Slightly above stage level
    float screenCenterZ = -14.8f;
    
    // Screen surface dimensions
    float screenWidth = 19.2f;            // Reduced width (24 × 0.8)
    float screenHeight = 5.625f;          // Increased height (4.5 × 1.25)
    float screenDepth = 0.08f;            // Thin surface
    
    // Screen border/frame dimensions
    float frameThickness = 0.25f;         // Thick dark frame
    float frameDepth = 0.15f;             // Frame protrudes slightly
    
    // Frame color: dark charcoal black for cinema aesthetics
    glm::vec3 frameColor = {0.05f, 0.04f, 0.04f};
    
    // Screen surface color: off-white/pale gray (realistic theater screen)
    glm::vec3 screenColor = {0.92f, 0.91f, 0.88f};
    
    // ─── Draw outer frame border (dark surround) ──────────────────────────
    // Top frame
    drawCube(V,sp,v,p, screenCenterX, screenCenterY + screenHeight/2.0f + frameThickness/2.0f, screenCenterZ,
             screenWidth + 2.0f*frameThickness, frameThickness, frameDepth, frameColor);
    
    // Bottom frame
    drawCube(V,sp,v,p, screenCenterX, screenCenterY - screenHeight/2.0f - frameThickness/2.0f, screenCenterZ,
             screenWidth + 2.0f*frameThickness, frameThickness, frameDepth, frameColor);
    
    // Left frame
    drawCube(V,sp,v,p, screenCenterX - screenWidth/2.0f - frameThickness/2.0f, screenCenterY, screenCenterZ,
             frameThickness, screenHeight + 2.0f*frameThickness, frameDepth, frameColor);
    
    // Right frame
    drawCube(V,sp,v,p, screenCenterX + screenWidth/2.0f + frameThickness/2.0f, screenCenterY, screenCenterZ,
             frameThickness, screenHeight + 2.0f*frameThickness, frameDepth, frameColor);
    
    // ─── Draw screen surface with texture ──────────────────────────────────
    int screenMode = screenRawTex ? 1 : 0;
    drawTexCube(sp,v,p, screenCenterX, screenCenterY, screenCenterZ,
                screenWidth, screenHeight, screenDepth, screenColor, tex_screen, screenMode);
    
    // ─── Draw side support structures (optional cinema authenticity) ───────
    // Left support column
    drawCube(V,sp,v,p, -screenWidth/2.0f - 1.5f, screenCenterY - 1.0f, screenCenterZ - 0.5f,
             0.4f, screenHeight + 3.0f, 0.3f, frameColor);
    
    // Right support column
    drawCube(V,sp,v,p, screenWidth/2.0f + 1.5f, screenCenterY - 1.0f, screenCenterZ - 0.5f,
             0.4f, screenHeight + 3.0f, 0.3f, frameColor);
}

void drawSolarSystem(unsigned int sp,glm::mat4 v,glm::mat4 p){
    if(!solarAnimPaused) solarTime += deltaTime;
    
    float screenCX = 5.0f;
    float screenCY = 7.0f;
    float screenCZ = 20.00f;
    float screenW = 10.0f;
    float screenH = 5.0f;
    
    glm::mat4 screenM = glm::translate(glm::mat4(1), {screenCX, screenCY, screenCZ});
    glm::mat4 screenView = v * screenM;
    glm::mat4 screenProj = p;
    
    glm::vec3 sunColor = {1.0f, 0.9f, 0.2f};
    float sunSize = 0.35f;
    drawSphereScaled(sp, screenView, screenProj, 0, 0, 0, sunSize, sunSize, sunSize, sunColor);
    
    for(int i = 0; i < 5; ++i){
        float orbitAngle = solarTime * planets[i].orbitSpeed;
        float px = planets[i].orbitRadius * cosf(orbitAngle);
        float pz = planets[i].orbitRadius * sinf(orbitAngle);
        
        drawSphereScaled(sp, screenView, screenProj, px, 0, pz,
            planets[i].size, planets[i].size, planets[i].size,
            planets[i].color);
        
        float rotAngle = solarTime * planets[i].rotSpeed;
    }
}

void drawOrbitRing(unsigned int sp, glm::mat4 v, glm::mat4 p, float cx, float cy, float cz, float radius, float tilt = 0.0f){
    const int segments = 64;
    glm::vec3 ringColor = {0.6f, 0.6f, 0.65f};
    
    for(int i = 0; i < segments; ++i){
        float a0 = (float)i / segments * 2.0f * 3.14159265f;
        float a1 = (float)(i + 1) / segments * 2.0f * 3.14159265f;
        
        float x0 = cosf(a0) * radius;
        float z0 = sinf(a0) * radius;
        float x1 = cosf(a1) * radius;
        float z1 = sinf(a1) * radius;
        
        float tiltRad = glm::radians(tilt);
        float yTilt0 = z0 * sinf(tiltRad);
        float zTilt0 = z0 * cosf(tiltRad);
        float yTilt1 = z1 * sinf(tiltRad);
        float zTilt1 = z1 * cosf(tiltRad);
        
        glm::mat4 model = glm::translate(glm::mat4(1.f), {cx + x0, cy + yTilt0, cz + zTilt0});
        model = glm::rotate(model, glm::radians(90.0f), {1.0f, 0.0f, 0.0f});
        model = glm::scale(model, {0.012f, radius * 0.02f, 0.012f});
        
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"), 1,GL_FALSE,glm::value_ptr(model));
        glUniformMatrix4fv(glGetUniformLocation(sp,"view"), 1,GL_FALSE,glm::value_ptr(v));
        glUniformMatrix4fv(glGetUniformLocation(sp,"projection"), 1,GL_FALSE,glm::value_ptr(p));
        glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(ringColor));
        glUniform1i(glGetUniformLocation(sp,"useTexture"),0);
        
        glBindVertexArray(sphereVAO);
        glDrawElements(GL_TRIANGLES,(int)sphereIndices.size(),GL_UNSIGNED_INT,0);
        
        model = glm::translate(glm::mat4(1.f), {cx + x1, cy + yTilt1, cz + zTilt1});
        model = glm::rotate(model, glm::radians(90.0f), {1.0f, 0.0f, 0.0f});
        model = glm::scale(model, {0.012f, radius * 0.02f, 0.012f});
        
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"), 1,GL_FALSE,glm::value_ptr(model));
        
        glBindVertexArray(sphereVAO);
        glDrawElements(GL_TRIANGLES,(int)sphereIndices.size(),GL_UNSIGNED_INT,0);
    }
}

void drawSaturnRing(unsigned int sp, glm::mat4 v, glm::mat4 p, float cx, float cy, float cz, float planetSize, float tiltAngle){
    float innerRadius = planetSize * 1.4f;
    float outerRadius = planetSize * 2.4f;
    
    glm::vec3 ringColor = {0.75f, 0.72f, 0.68f};
    glm::vec3 ringEdge = {0.55f, 0.53f, 0.50f};
    
    const int rings = 8;
    for(int r = 0; r < rings; ++r){
        float r0 = innerRadius + (outerRadius - innerRadius) * (float)r / rings;
        float r1 = innerRadius + (outerRadius - innerRadius) * (float)(r + 1) / rings;
        
        float shade = 0.7f + 0.3f * (float)r / rings;
        glm::vec3 bandColor = ringColor * shade;
        
        drawSphereScaled(sp, v, p, cx, cy, cz, r1, 0.015f, r1 - r0 + 0.01f, bandColor);
    }
}

void drawSolarSystemWrapper(unsigned int V, unsigned int sp, glm::mat4 v, glm::mat4 p){
    if(!solarAnimPaused) solarTime += deltaTime * 0.5f;
    
    // Normalize time for slowest planet (Saturn, orbitSpeed=0.25) to complete full circle (0 to 2*PI)
    // Requires normalizedTime to reach 8*PI so that 8*PI * 0.25 = 2*PI
    float normalizedTime = fmodf(solarTime, 8.0f * 3.14159265f);
    
    float screenCX = 0.0f;
    float screenCY = 5.5f;
    float screenCZ = -8.0f;
    
    // Scale factor to ensure full solar system is visible on screen
    float scale = 1.0f;  // Adjust if needed (reduce to make it fit better on screen)
    
    glm::vec3 sunColor = {1.0f, 0.95f, 0.3f};
    float sunSize = 0.45f * scale;
    drawSphereScaled(sp, v, p, screenCX, screenCY, screenCZ, sunSize, sunSize, sunSize, sunColor, tex_sun, 2);
    
    for(int i = 0; i < 8; ++i){
        drawOrbitRing(sp, v, p, screenCX, screenCY, screenCZ, planets[i].orbitRadius * scale, 2.0f);
    }
    
    for(int i = 0; i < 8; ++i){
        float orbitAngle = normalizedTime * planets[i].orbitSpeed;
        float orbitR = planets[i].orbitRadius * scale;
        float px = screenCX + orbitR * cosf(orbitAngle);
        float pz = screenCZ + orbitR * sinf(orbitAngle);
        
        if(planets[i].hasRing){
            drawSaturnRing(sp, v, p, px, screenCY, pz, planets[i].size * 1.2f * scale, 25.0f);
        }
        
        drawSphereScaled(sp, v, p, px, screenCY, pz,
            planets[i].size * 1.2f * scale, planets[i].size * 1.2f * scale, planets[i].size * 1.2f * scale,
            planets[i].color, planets[i].texture, 2);
    }
}

// ═════════════════════════════════════════════════════════════════════════════
//  CINEMA SOFA — Luxury burgundy velvet recliner seats
// ═════════════════════════════════════════════════════════════════════════════

// ─── Material palette: deep burgundy velvet cinema seat ───────────────────────
static const glm::vec3 SEAT_RED    {0.486f, 0.106f, 0.184f};  // crimson velvet — main body
static const glm::vec3 SEAT_RED_LT {0.627f, 0.133f, 0.251f};  // warm highlight — seam edge
static const glm::vec3 SEAT_RED_DK {0.290f, 0.055f, 0.102f};  // shadow crease
static const glm::vec3 ARM_DARK    {0.110f, 0.098f, 0.090f};  // onyx armrest body
static const glm::vec3 ARM_CAP     {0.180f, 0.153f, 0.125f};  // warm charcoal cap
static const glm::vec3 PLAT_COL    {0.075f, 0.063f, 0.055f};  // near-black platform
static const glm::vec3 WALL_PANEL  {0.114f, 0.094f, 0.082f};  // back-wall panel strip
static const glm::vec3 LEG_COL     {0.125f, 0.110f, 0.098f};  // dark steel legs
static const glm::vec3 SEAM_COL    {0.353f, 0.063f, 0.118f};  // stitching seam

void drawCinemaSeat(unsigned int V, unsigned int sp,
                    glm::mat4 view, glm::mat4 proj,
                    float cx, float baseY, float cz)
{
    const float SW  = 0.82f;
    const float SD  = 0.46f;
    const float SBH = 0.22f;
    const float CUH = 0.15f;
    const float BRH = 0.58f;
    const float BRD = 0.12f;
    const float ARM_W = 0.09f;
    const float ARM_H = 0.38f;
    const float ARM_D = 0.44f;

    // 1. Seat base
    drawTexCube(sp, view, proj,
        cx, baseY + SBH, cz,
        SW * 2.f, SBH * 2.f, SD * 2.f,
        LEG_COL, 0, 0);

    // 2. Seat cushion
    drawTexCube(sp, view, proj,
        cx, baseY + SBH * 2.f + CUH, cz,
        SW * 1.90f, CUH * 2.f, SD * 1.85f,
        SEAT_RED, 0, 0);

    drawTexCube(sp, view, proj,
        cx, baseY + SBH * 2.f + CUH * 1.92f, cz + SD * 0.55f,
        SW * 1.50f, CUH * 0.22f, SD * 0.55f,
        SEAT_RED_LT, 0, 0);

    drawTexCube(sp, view, proj,
        cx, baseY + SBH * 2.f + CUH, cz,
        0.025f, CUH * 2.1f, SD * 1.85f,
        SEAM_COL, 0, 0);

    for (int i = -2; i <= 2; ++i) {
        float ox = i * (SW * 0.42f);
        drawSphereScaled(sp, view, proj,
            cx + ox, baseY + SBH * 2.f + CUH * 1.70f, cz + SD * 1.82f,
            SW * 0.28f, CUH * 0.42f, CUH * 0.42f,
            SEAT_RED_LT, 0, 0);
    }

    // 3. Backrest
    const float backY  = baseY + SBH * 2.f + CUH * 2.f + BRH;
    const float backZ  = cz - SD * 0.82f;
    const float TILT   = glm::radians(3.f);

    drawTexCube(sp, view, proj,
        cx, backY, backZ,
        SW * 1.85f, BRH * 2.f, BRD * 2.f,
        SEAT_RED, 0, 0,
        TILT, {1.f, 0.f, 0.f});

    drawTexCube(sp, view, proj,
        cx, backY + BRH * 0.10f, backZ + BRD * 0.85f,
        SW * 1.10f, BRH * 1.65f, BRD * 0.35f,
        SEAT_RED_LT, 0, 0,
        TILT, {1.f, 0.f, 0.f});

    for (int side : {-1, 1}) {
        drawTexCube(sp, view, proj,
            cx + side * SW * 0.62f, backY + BRH * 0.05f, backZ + BRD * 0.82f,
            0.03f, BRH * 1.60f, BRD * 0.30f,
            SEAT_RED_DK, 0, 0,
            TILT, {1.f, 0.f, 0.f});
    }

    // 3a. Backrest top cap
    const float capY = backY + BRH + 0.10f;
    const float capZ = backZ - BRD * sinf(TILT) * 2.f;
    for (int i = -3; i <= 3; ++i) {
        float ox = i * (SW * 0.28f);
        float oy = (i == 0) ? 0.06f : (abs(i) == 1 ? 0.04f : 0.0f);
        drawSphereScaled(sp, view, proj,
            cx + ox, capY + oy, capZ,
            SW * 0.30f, 0.14f, BRD * 1.10f,
            SEAT_RED, 0, 0);
    }
    drawTexCube(sp, view, proj,
        cx, capY + 0.09f, capZ,
        SW * 1.50f, 0.06f, BRD * 0.70f,
        SEAT_RED_LT, 0, 0);

    // 4. Left armrest
    {
        float ax = cx - SW - ARM_W;
        float ay = baseY + SBH * 2.f + ARM_H;
        drawTexCube(sp, view, proj,
            ax, ay, cz,
            ARM_W * 2.f, ARM_H * 2.f, ARM_D * 2.f,
            ARM_DARK, 0, 0);
        drawTexCube(sp, view, proj,
            ax, ay + ARM_H + 0.06f, cz,
            ARM_W * 2.4f, 0.06f, ARM_D * 2.2f,
            ARM_CAP, 0, 0);
        drawSphereScaled(sp, view, proj,
            ax, ay + ARM_H + 0.09f, cz,
            ARM_W * 2.2f, 0.09f, ARM_D * 1.9f,
            ARM_CAP, 0, 0);
        drawSphereScaled(sp, view, proj,
            ax, ay + ARM_H + 0.10f, cz + ARM_D * 0.35f,
            ARM_W * 0.55f, 0.04f, ARM_W * 0.55f,
            ARM_DARK, 0, 0);
    }

    // 5. Right armrest
    {
        float ax = cx + SW + ARM_W;
        float ay = baseY + SBH * 2.f + ARM_H;
        drawTexCube(sp, view, proj,
            ax, ay, cz,
            ARM_W * 2.f, ARM_H * 2.f, ARM_D * 2.f,
            ARM_DARK, 0, 0);
        drawTexCube(sp, view, proj,
            ax, ay + ARM_H + 0.06f, cz,
            ARM_W * 2.4f, 0.06f, ARM_D * 2.2f,
            ARM_CAP, 0, 0);
        drawSphereScaled(sp, view, proj,
            ax, ay + ARM_H + 0.09f, cz,
            ARM_W * 2.2f, 0.09f, ARM_D * 1.9f,
            ARM_CAP, 0, 0);
        drawSphereScaled(sp, view, proj,
            ax, ay + ARM_H + 0.10f, cz + ARM_D * 0.35f,
            ARM_W * 0.55f, 0.04f, ARM_W * 0.55f,
            ARM_DARK, 0, 0);
    }

    // 6. Four legs
    for (int side : {-1, 1}) {
        drawCylinderUpright(sp, view, proj,
            cx + side * SW * 0.72f, baseY + 0.08f, cz + SD * 0.72f,
            0.10f, 0.16f, LEG_COL, 0, 0);
        drawCylinderUpright(sp, view, proj,
            cx + side * SW * 0.72f, baseY + 0.08f, cz - SD * 0.72f,
            0.10f, 0.16f, LEG_COL, 0, 0);
    }

    // 7. Seat divider seam
    drawTexCube(sp, view, proj,
        cx, baseY + SBH * 2.f + CUH * 2.f + 0.02f, backZ + BRD * 1.05f,
        SW * 1.82f, 0.025f, 0.025f,
        SEAT_RED_DK, 0, 0);
}

void drawCinemaSeatRow(unsigned int V, unsigned int sp,
                       glm::mat4 view, glm::mat4 proj,
                       float rowCX, float baseY, float rowZ, int n)
{
    const float SPACING  = 2.05f;
    const float PLAT_H   = 0.06f;
    const float SEAT_HW  = 0.82f;
    const float ARM_W    = 0.09f;

    float rowHalfW = (n - 1) * SPACING * 0.5f + SEAT_HW + ARM_W + 0.08f;

    drawTexCube(sp, view, proj,
        rowCX, baseY + PLAT_H, rowZ,
        rowHalfW * 2.f, PLAT_H * 2.f, 1.10f,
        PLAT_COL, tex_wood, 2);

    float startX = rowCX - (n - 1) * SPACING * 0.5f;
    for (int i = 0; i < n; ++i) {
        float cx = startX + i * SPACING;
        drawCinemaSeat(V, sp, view, proj, cx, baseY + PLAT_H * 2.f, rowZ);
    }
}

void drawVIPSofa(unsigned int V, unsigned int sp,
                 glm::mat4 v, glm::mat4 p,
                 float x, float y, float z, float w)
{
    drawCinemaSeat(V, sp, v, p, x, y, z);
}

void drawVIPSofaRow(unsigned int V, unsigned int sp,
                    glm::mat4 v, glm::mat4 p,
                    float z, int n)
{
    drawCinemaSeatRow(V, sp, v, p, 0.f, 0.f, z, n);
}
void drawVIPRows(unsigned int V,unsigned int sp,glm::mat4 v,glm::mat4 p){
    glm::mat4 sofaRotation = glm::rotate(glm::mat4(1.0f), glm::radians(180.f), glm::vec3(0.f, 1.f, 0.f));
    glm::mat4 vRotated = v * sofaRotation;
    drawVIPSofaRow(V,sp,vRotated,p,-2.f,5);
    drawVIPSofaRow(V,sp,vRotated,p,-0.5f,6);
    drawVIPSofaRow(V,sp,vRotated,p, 1.5f,7);
}
void drawSeat(unsigned int V,unsigned int sp,glm::mat4 v,glm::mat4 p,float x,float y,float z){
    // Standard seats: deep navy-blue upholstery
    drawTexCube(sp,v,p, x,y+0.3f,z, 0.5f,0.15f,0.5f, {0.094f,0.102f,0.302f}, tex_ceiling, 2);
    drawTexCube(sp,v,p, x,y+0.65f,z+0.2f, 0.5f,0.6f,0.1f, {0.094f,0.102f,0.302f}, tex_ceiling, 2);
    // Armrests: warm dark walnut
    drawCube(V,sp,v,p, x-0.3f,y+0.4f,z, 0.08f,0.25f,0.4f, {0.322f,0.220f,0.118f});
    drawCube(V,sp,v,p, x+0.3f,y+0.4f,z, 0.08f,0.25f,0.4f, {0.322f,0.220f,0.118f});
}
void drawSeatRowWithGap(unsigned int V,unsigned int sp,glm::mat4 v,glm::mat4 p,
                        float z,float ry,int n){
    float sp2=1.1f,gs=-sp2*0.5f,ge=sp2*0.5f;
    for(int i=0;i<n;i++) drawSeat(V,sp,v,p,gs-(i+1)*sp2,ry,z);
    for(int i=0;i<n;i++) drawSeat(V,sp,v,p,ge+(i+1)*sp2,ry,z);
}
void drawStaircase(unsigned int V,unsigned int sp,glm::mat4 v,glm::mat4 p,float z,int idx){
    float sh=0.15f*(idx+1), py=sh*0.5f;
    // Stair treads: warm mid-grey stone
    drawTexCube(sp,v,p, 0,py,z, 20,sh,1, {0.306f,0.282f,0.259f}, 0, 0);
    // Handrail: brushed steel
    glm::vec3 bc{0.459f,0.451f,0.443f};
    drawCube(V,sp,v,p, 0,py+sh*0.5f,z-0.5f, 20,0.12f,0.12f, bc);
    drawCube(V,sp,v,p, 0,py+sh*0.5f,z+0.5f, 20,0.12f,0.12f, bc);
    drawCube(V,sp,v,p, -10,py+sh*0.5f,z, 0.12f,0.12f,1, bc);
    drawCube(V,sp,v,p,  10,py+sh*0.5f,z, 0.12f,0.12f,1, bc);
}
void drawAllStaircases(unsigned int V,unsigned int sp,glm::mat4 v,glm::mat4 p){
    for(int i=0;i<12;i++){
        float z=5.f+i*1.2f;
        drawStaircase(V,sp,v,p,z,i);
        drawSeatRowWithGap(V,sp,v,p,z,0.15f*(i+1)+0.3f,5);
    }
}
void drawRow12RestrictionCones(unsigned int VAO,unsigned int sp,
                               glm::mat4 view,glm::mat4 proj){
    const float rowZ=5.f+11*1.2f, rowTopY=0.15f*12, coneZ=rowZ+0.6f;
    float leftX[] ={-9.f,-7.5f,-6.f,-4.5f,-3.f,-1.5f};
    float rightX[]={ 1.5f, 3.f, 4.5f, 6.f, 7.5f, 9.f};
    for(float cx:leftX)  drawTrafficCone(VAO,sp,view,proj,cx,coneZ,rowTopY);
    for(float cx:rightX) drawTrafficCone(VAO,sp,view,proj,cx,coneZ,rowTopY);
}
void drawWallLights(unsigned int V,unsigned int sp,glm::mat4 v,glm::mat4 p){
    // Warm amber sconce lights
    glm::vec3 lc{0.831f, 0.663f, 0.416f};
    for(int i=0;i<5;i++){
        float z=-5.f+i*3.f;
        drawCube(V,sp,v,p,-13.8f,3.f+i*0.5f,z,0.2f,0.4f,0.3f,lc);
        drawCube(V,sp,v,p, 13.8f,3.f+i*0.5f,z,0.2f,0.4f,0.3f,lc);
    }
}
void drawSpotlight(unsigned int V, unsigned int sp, glm::mat4 v, glm::mat4 p){
    glm::vec3 mountPos = {-13.9f, 7.5f, -10.0f};
    glm::vec3 lampDir = {1.0f, -0.3f, 0.0f};
    glm::vec3 lampDirNorm = glm::normalize(lampDir);
    
    glm::vec3 bodyColor = {0.08f, 0.07f, 0.07f};
    glm::vec3 rimColor = {0.15f, 0.14f, 0.13f};
    glm::vec3 emissiveColor = {1.0f, 0.95f, 0.85f};
    glm::vec3 glowColor = {1.0f, 0.98f, 0.90f};
    
    drawCylinderUpright(sp, v, p, mountPos.x, mountPos.y, mountPos.z, 0.35f, 0.08f, bodyColor, 0, 0);
    
    float lampLen = 0.5f;
    glm::vec3 lampCenter = mountPos + lampDirNorm * (lampLen * 0.5f + 0.04f);
    drawCylinderUpright(sp, v, p, lampCenter.x, lampCenter.y, lampCenter.z, 0.22f, lampLen, bodyColor, 0, 0);
    
    glm::vec3 rimCenter = lampCenter + lampDirNorm * (lampLen * 0.5f);
    drawSphereScaled(sp, v, p, rimCenter.x, rimCenter.y, rimCenter.z, 0.24f, 0.15f, 0.24f, rimColor);
    
    glm::vec3 emissiveCenter = lampCenter + lampDirNorm * (lampLen * 0.5f + 0.02f);
    drawSphereScaled(sp, v, p, emissiveCenter.x, emissiveCenter.y, emissiveCenter.z, 0.18f, 0.12f, 0.18f, emissiveColor);
    
    drawSphereScaled(sp, v, p, emissiveCenter.x - lampDirNorm.x * 0.02f, 
                               emissiveCenter.y - lampDirNorm.y * 0.02f,
                               emissiveCenter.z - lampDirNorm.z * 0.02f,
                   0.22f, 0.14f, 0.22f, glowColor);
}

// Draw a semi-transparent cone to visualize the light beam
void drawBeamCone(unsigned int sp, glm::mat4 view, glm::mat4 proj,
                  glm::vec3 tip, glm::vec3 dir, float length, float baseRadius,
                  glm::vec3 color, float alpha) {
    // Enable blending for transparency
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    
    glm::vec3 center = tip + dir * (length * 0.5f);
    glm::mat4 model = glm::translate(glm::mat4(1.f), center);
    
    // Rotate cone to align with direction
    glm::vec3 up(0.f, 1.f, 0.f);
    glm::vec3 axis = glm::cross(up, dir);
    float angle = acosf(glm::dot(up, dir));
    if (angle > 0.001f)
        model = glm::rotate(model, angle, axis);
    
    // Scale: radius at base, height = length
    model = glm::scale(model, glm::vec3(baseRadius, length, baseRadius));
    
    glUniformMatrix4fv(glGetUniformLocation(sp, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sp, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sp, "projection"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniform4f(glGetUniformLocation(sp, "objectColor"), color.x, color.y, color.z, alpha);
    glUniform1i(glGetUniformLocation(sp, "useTexture"), 0);
    
    // Use cone VAO (coneVAO)
    glBindVertexArray(coneVAO);
    glDrawElements(GL_TRIANGLES, (int)coneIndices.size(), GL_UNSIGNED_INT, 0);
    
    glDisable(GL_BLEND);
}

void drawModernSpotlight(unsigned int V, unsigned int sp, glm::mat4 v, glm::mat4 p) {
    // Ceiling mount position, centered above the audience aimed at the screen
    glm::vec3 wallPos = {0.0f, 9.6f, 0.0f};
    
    // Lamp orientation: toward screen (-Z) and angled downward
    glm::vec3 lampDir = glm::normalize(glm::vec3(0.0f, -0.35f, -1.0f));
    
    // Material colors
    glm::vec3 darkMetal  = {0.08f, 0.07f, 0.07f};   // matte charcoal body
    glm::vec3 rimMetal   = {0.15f, 0.14f, 0.13f};   // slightly lighter rim
    glm::vec3 emissive   = {1.00f, 0.95f, 0.85f};   // warm white glow
    glm::vec3 glowColor  = {1.00f, 0.98f, 0.92f};   // soft outer glow
    
    // 1. Wall base – circular flattened cylinder
    drawCylinderUpright(sp, v, p, wallPos.x, wallPos.y, wallPos.z,
                        0.32f, 0.08f, darkMetal, 0, 0);
    
    // 2. Short cylindrical arm (extends outward)
    float armLength = 0.38f;
    glm::vec3 armCenter = wallPos + lampDir * (armLength * 0.5f);
    drawCylinderUpright(sp, v, p, armCenter.x, armCenter.y, armCenter.z,
                        0.18f, armLength, darkMetal, 0, 0);
    
    // 3. Lamp head cylinder (angled)
    float headLength = 0.32f;
    float headRadius = 0.14f;
    glm::vec3 headBase = wallPos + lampDir * armLength;
    glm::vec3 headCenter = headBase + lampDir * (headLength * 0.5f);
    
    // Draw head cylinder
    drawCylinderUpright(sp, v, p, headCenter.x, headCenter.y, headCenter.z,
                        headRadius * 2.0f, headLength, darkMetal, 0, 0);
    
    // 4. Inner rim at the front of the head (slightly brighter)
    glm::vec3 rimCenter = headBase + lampDir * headLength;
    drawSphereScaled(sp, v, p, rimCenter.x, rimCenter.y, rimCenter.z,
                     headRadius * 1.8f, 0.06f, headRadius * 1.8f, rimMetal);
    
    // 5. Emissive front face (bright light source)
    glm::vec3 emissiveCenter = rimCenter + lampDir * 0.02f;
    drawSphereScaled(sp, v, p, emissiveCenter.x, emissiveCenter.y, emissiveCenter.z,
                     headRadius * 1.4f, 0.07f, headRadius * 1.4f, emissive);
    
    // 6. Soft glow sphere (semi-transparent)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    drawSphereScaled(sp, v, p, emissiveCenter.x, emissiveCenter.y, emissiveCenter.z,
                     headRadius * 1.7f, headRadius * 0.9f, headRadius * 1.7f,
                     glm::vec4(glowColor, 0.4f));
    glDisable(GL_BLEND);
    
    // 7. Optional: semi-transparent beam cone (visual only)
    //    Uncomment if you want to see the light beam
    /*
    float beamLength = 3.5f;
    float beamBaseRad = 0.8f;
    glm::vec3 beamTip = rimCenter + lampDir * 0.05f; // start just outside the lens
    drawBeamCone(sp, v, p, beamTip, lampDir, beamLength, beamBaseRad,
                 glm::vec3(1.0f, 0.95f, 0.70f), 0.15f);
    */
}

glm::vec3 getSpotlightPos(){
    return glm::vec3{0.0f, 9.6f, 0.0f};
}
glm::vec3 getSpotlightDir(){
    glm::vec3 d = {0.0f, -0.35f, -1.0f};
    return glm::normalize(d);
}
float getSpotlightCutoff(){
    return cos(glm::radians(15.0f));
}

void drawLeftWallDoor(unsigned int V,unsigned int sp,glm::mat4 v,glm::mat4 p){
    // Door frame: dark walnut; door leaf: deeper walnut; glass: silver-blue
    glm::vec3 frameCol{0.322f,0.212f,0.141f};
    glm::vec3 doorCol {0.200f,0.141f,0.078f};
    glm::vec3 glassCol{0.545f,0.741f,0.878f};
    glm::vec3 brassCol{0.788f,0.659f,0.298f};
    drawTexCube(sp,v,p,-14.f, 3.13f,-11.5f, 0.14f,0.26f,3.2f,  frameCol, tex_wood, 3);
    drawTexCube(sp,v,p,-14.f, 1.5f, -9.86f, 0.14f,3.0f,0.26f,  frameCol, tex_wood, 3);
    drawTexCube(sp,v,p,-14.f, 1.5f,-13.14f, 0.14f,3.0f,0.26f,  frameCol, tex_wood, 3);
    drawTexCube(sp,v,p,-14.f, 0.75f,-11.5f, 0.11f,1.5f,2.80f,  doorCol,  tex_wood, 2);
    drawCube(V,sp,v,p,-13.94f,2.3f,-11.5f, 0.07f,1.2f,2.40f,  glassCol);
    drawCube(V,sp,v,p,-13.92f,1.5f,-10.4f, 0.04f,0.08f,0.28f, brassCol);
}
void drawRoomDoorFrame(unsigned int V,unsigned int sp,glm::mat4 v,glm::mat4 p){
    glm::vec3 fc{0.322f,0.212f,0.141f};
    drawTexCube(sp,v,p,-14.f,5.13f,-11.5f, 0.18f,0.26f,3.4f,  fc, tex_wood, 3);
    drawTexCube(sp,v,p,-14.f,2.5f, -9.76f, 0.18f,5.0f,0.26f,  fc, tex_wood, 3);
    drawTexCube(sp,v,p,-14.f,2.5f,-13.24f, 0.18f,5.0f,0.26f,  fc, tex_wood, 3);
}

// ═════════════════════════════════════════════════════════════════════════════
//  LARGE POPCORN STALL
// ═════════════════════════════════════════════════════════════════════════════
static const float ST_X_MIN=-44.f, ST_X_MAX=-14.f;
static const float ST_Z_MIN=-20.f, ST_Z_MAX= 10.f;
static const float ST_CX=-29.f, ST_CZ=-5.f, ST_H=10.f;

// ─────────────────────────────────────────────────────────────────────────────
//  WASHROOM CONNECTING DOOR
// ─────────────────────────────────────────────────────────────────────────────
void drawWashroomConnectingDoor(unsigned int V, unsigned int sp,
                                glm::mat4 view, glm::mat4 proj)
{
    const glm::vec3 frameCol {0.322f, 0.212f, 0.141f};  // dark walnut frame
    const glm::vec3 doorCol  {0.200f, 0.141f, 0.078f};  // deeper walnut leaf
    const glm::vec3 glassCol {0.545f, 0.741f, 0.878f};  // silver-blue glass
    const glm::vec3 handleCol{0.788f, 0.659f, 0.298f};  // aged brass
    const glm::vec3 signCol  {0.949f, 0.929f, 0.886f};  // warm cream panel
    const glm::vec3 signTxt  {0.200f, 0.451f, 0.698f};  // slate-blue text

    const float doorW   = WDOOR_HI - WDOOR_LO;
    const float doorMid = (WDOOR_LO + WDOOR_HI) * 0.5f;
    const float wallT   = 0.22f;

    // 1. Door frame
    drawTexCube(sp,view,proj,
                doorMid, WDOOR_H + 0.14f, WDOOR_Z,
                doorW + 0.40f, 0.28f, wallT + 0.04f,
                frameCol, tex_wood, 3);
    drawTexCube(sp,view,proj,
                WDOOR_LO - 0.14f, WDOOR_H * 0.5f, WDOOR_Z,
                0.28f, WDOOR_H, wallT + 0.04f,
                frameCol, tex_wood, 3);
    drawTexCube(sp,view,proj,
                WDOOR_HI + 0.14f, WDOOR_H * 0.5f, WDOOR_Z,
                0.28f, WDOOR_H, wallT + 0.04f,
                frameCol, tex_wood, 3);

    // 2. Door leaf (hinged at WDOOR_LO)
    {
        const float leafW = doorW - 0.06f;
        const float leafH = WDOOR_H - 0.04f;
        const float leafT = 0.12f;

        glm::mat4 m = glm::mat4(1.f);
        m = glm::translate(m, {WDOOR_LO, leafH * 0.5f, WDOOR_Z});
        m = glm::rotate(m, glm::radians(wdoorAngle), {0.f, 1.f, 0.f});
        m = glm::translate(m, {leafW * 0.5f, 0.f, 0.f});
        m = glm::scale(m, {leafW, leafH, leafT});

        glUniformMatrix4fv(glGetUniformLocation(sp,"model"),     1,GL_FALSE,glm::value_ptr(m));
        glUniformMatrix4fv(glGetUniformLocation(sp,"view"),      1,GL_FALSE,glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(sp,"projection"),1,GL_FALSE,glm::value_ptr(proj));
        glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(doorCol));
        bindTex(sp, tex_wood, 2);
        glBindVertexArray(texCubeVAO);
        glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);

        // Glass window
        glm::mat4 mg = glm::mat4(1.f);
        mg = glm::translate(mg, {WDOOR_LO, WDOOR_H * 0.68f, WDOOR_Z});
        mg = glm::rotate(mg, glm::radians(wdoorAngle), {0.f, 1.f, 0.f});
        mg = glm::translate(mg, {leafW * 0.5f, 0.f, 0.f});
        mg = glm::scale(mg, {leafW * 0.58f, WDOOR_H * 0.38f, leafT * 0.5f});
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"),     1,GL_FALSE,glm::value_ptr(mg));
        glUniformMatrix4fv(glGetUniformLocation(sp,"view"),      1,GL_FALSE,glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(sp,"projection"),1,GL_FALSE,glm::value_ptr(proj));
        glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(glassCol));
        glUniform1i(glGetUniformLocation(sp,"useTexture"),0);
        glBindVertexArray(texCubeVAO);
        glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);

        // Handle
        glm::mat4 mh = glm::mat4(1.f);
        mh = glm::translate(mh, {WDOOR_LO, WDOOR_H * 0.40f, WDOOR_Z});
        mh = glm::rotate(mh, glm::radians(wdoorAngle), {0.f, 1.f, 0.f});
        mh = glm::translate(mh, {leafW - 0.30f, 0.f, -leafT * 0.7f});
        mh = glm::scale(mh, {0.06f, 0.30f, 0.06f});
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"),     1,GL_FALSE,glm::value_ptr(mh));
        glUniformMatrix4fv(glGetUniformLocation(sp,"view"),      1,GL_FALSE,glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(sp,"projection"),1,GL_FALSE,glm::value_ptr(proj));
        glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(handleCol));
        glUniform1i(glGetUniformLocation(sp,"useTexture"),0);
        glBindVertexArray(texCubeVAO);
        glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
    }

    // 3. "WASHROOM" sign above frame
    // Dark panel background
    drawCube(V,sp,view,proj,
             doorMid, WDOOR_H + 0.58f, WDOOR_Z - 0.02f,
             doorW * 0.85f, 0.38f, 0.10f, {0.067f,0.082f,0.106f});
    // Status strip: green = open, amber = closed
    glm::vec3 signStrip = wdoorOpen
        ? glm::vec3{0.220f, 0.698f, 0.388f}   // emerald green = open
        : glm::vec3{0.788f, 0.659f, 0.298f};   // aged brass = closed
    drawCube(V,sp,view,proj,
             doorMid, WDOOR_H + 0.58f, WDOOR_Z - 0.03f,
             doorW * 0.70f, 0.20f, 0.06f, signStrip);
    for(float dx : {-doorW*0.30f, doorW*0.30f})
        drawCube(V,sp,view,proj,
                 doorMid+dx, WDOOR_H+0.58f, WDOOR_Z-0.035f,
                 0.12f,0.12f,0.05f, signStrip);

    // 4. Hinge pins
    for(float hy : {0.30f, WDOOR_H - 0.30f}){
        glm::mat4 mpin = glm::translate(glm::mat4(1.f),{WDOOR_LO - 0.05f, hy, WDOOR_Z});
        mpin = glm::scale(mpin,{0.10f,0.22f,0.10f});
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"),     1,GL_FALSE,glm::value_ptr(mpin));
        glUniformMatrix4fv(glGetUniformLocation(sp,"view"),      1,GL_FALSE,glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(sp,"projection"),1,GL_FALSE,glm::value_ptr(proj));
        glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(handleCol));
        glUniform1i(glGetUniformLocation(sp,"useTexture"),0);
        glBindVertexArray(texCubeVAO);
        glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
    }
}

void drawStallShell(unsigned int V, unsigned int sp, glm::mat4 v, glm::mat4 p) {
    // Elegant, texture‑free interior palette
    glm::vec3 wallCol   {0.965f, 0.945f, 0.915f};  // warm pearl / cream
    glm::vec3 floorCol  {0.745f, 0.714f, 0.604f};  // sandstone (textured)
    glm::vec3 ceilCol   {0.95f, 0.95f, 0.95f};     // light white ceiling

    // Left wall – no texture, mode 0
    drawTexCube(sp, v, p,
        ST_X_MIN, ST_H * 0.5f, ST_CZ,
        0.22f, ST_H, ST_Z_MAX - ST_Z_MIN,
        wallCol, 0, 0);

    // Back wall with door opening – no texture
    {
        const float wallZ = ST_Z_MIN;
        const float wallH = ST_H;
        const float wallT = 0.22f;

        float segAW = WDOOR_LO - ST_X_MIN;
        drawTexCube(sp, v, p,
            ST_X_MIN + segAW * 0.5f, wallH * 0.5f, wallZ,
            segAW, wallH, wallT, wallCol, 0, 0);

        float segBW = ST_X_MAX - WDOOR_HI;
        drawTexCube(sp, v, p,
            WDOOR_HI + segBW * 0.5f, wallH * 0.5f, wallZ,
            segBW, wallH, wallT, wallCol, 0, 0);

        float aboveDoorH = wallH - WDOOR_H;
        float doorW      = WDOOR_HI - WDOOR_LO;
        drawTexCube(sp, v, p,
            (WDOOR_LO + WDOOR_HI) * 0.5f,
            WDOOR_H + aboveDoorH * 0.5f, wallZ,
            doorW, aboveDoorH, wallT, wallCol, 0, 0);
    }

    // Front wall with main entrance – no texture
    float doorLo = -28.f, doorHi = -21.f, doorH = 7.0f;
    float seg1W = doorLo - ST_X_MIN;
    drawTexCube(sp, v, p,
        ST_X_MIN + seg1W * 0.5f, ST_H * 0.5f, ST_Z_MAX,
        seg1W, ST_H, 0.22f, wallCol, 0, 0);

    float seg2W = ST_X_MAX - doorHi;
    drawTexCube(sp, v, p,
        doorHi + seg2W * 0.5f, ST_H * 0.5f, ST_Z_MAX,
        seg2W, ST_H, 0.22f, wallCol, 0, 0);

    float aboveH = ST_H - doorH;
    drawTexCube(sp, v, p,
        (doorLo + doorHi) * 0.5f, doorH + aboveH * 0.5f, ST_Z_MAX,
        doorHi - doorLo, aboveH, 0.22f, wallCol, 0, 0);

    // Floor – detailed tile texture
    drawTexCube(sp, v, p,
        ST_CX, -0.04f, ST_CZ,
        ST_X_MAX - ST_X_MIN, 0.08f, ST_Z_MAX - ST_Z_MIN,
        {0.85f, 0.83f, 0.81f}, 0, 0);
    
    // Floor grid lines (grout) for visual definition
    // Horizontal lines (Z direction)
    for(float zline = ST_Z_MIN + 1.5f; zline < ST_Z_MAX; zline += 1.5f) {
        drawTexCube(sp, v, p,
            ST_CX, 0.0f, zline,
            ST_X_MAX - ST_X_MIN, 0.01f, 0.04f,
            {0.55f, 0.53f, 0.50f}, 0, 0);
    }
    // Vertical lines (X direction)
    for(float xline = ST_X_MIN + 2.0f; xline < ST_X_MAX; xline += 2.0f) {
        drawTexCube(sp, v, p,
            xline, 0.0f, ST_CZ,
            0.04f, 0.01f, ST_Z_MAX - ST_Z_MIN,
            {0.55f, 0.53f, 0.50f}, 0, 0);
    }
    
    // Floor accent strips for enhanced visual hierarchy
    float accentPos[] = {ST_Z_MIN + 2.5f, ST_CZ, ST_Z_MAX - 2.5f};
    for(int i = 0; i < 3; i++) {
        drawTexCube(sp, v, p,
            ST_CX, 0.01f, accentPos[i],
            ST_X_MAX - ST_X_MIN, 0.02f, 0.25f,
            {0.42f, 0.51f, 0.63f}, 0, 0);
    }
    
    // Corner accent tiles
    const float cornerOffset = 1.5f;
    glm::vec3 cornerColor = {0.95f, 0.88f, 0.68f};
    drawTexCube(sp, v, p,
        ST_X_MIN + cornerOffset, 0.01f, ST_Z_MIN + cornerOffset,
        1.2f, 0.02f, 1.2f, cornerColor, 0, 0);
    drawTexCube(sp, v, p,
        ST_X_MAX - cornerOffset, 0.01f, ST_Z_MIN + cornerOffset,
        1.2f, 0.02f, 1.2f, cornerColor, 0, 0);
    drawTexCube(sp, v, p,
        ST_X_MIN + cornerOffset, 0.01f, ST_Z_MAX - cornerOffset,
        1.2f, 0.02f, 1.2f, cornerColor, 0, 0);
    drawTexCube(sp, v, p,
        ST_X_MAX - cornerOffset, 0.01f, ST_Z_MAX - cornerOffset,
        1.2f, 0.02f, 1.2f, cornerColor, 0, 0);

    // Ceiling – elegant tile texture with subtle color
    drawTexCube(sp, v, p,
        ST_CX, ST_H + 0.04f, ST_CZ,
        ST_X_MAX - ST_X_MIN, 0.08f, ST_Z_MAX - ST_Z_MIN,
        {0.92f, 0.91f, 0.88f}, 0, 0);
}

void drawStallFrontDoor(unsigned int V,unsigned int sp,glm::mat4 v,glm::mat4 p){
    glm::vec3 frameCol{0.322f,0.212f,0.141f};  // dark walnut frame
    glm::vec3 doorCol {0.239f,0.169f,0.094f};  // deeper walnut door
    glm::vec3 glassCol{0.545f,0.741f,0.878f};  // silver-blue glass
    glm::vec3 brassCol{0.788f,0.659f,0.298f};  // aged brass hardware
    float doorLo=-28.f, doorHi=-21.f, doorMid=(doorLo+doorHi)*0.5f;
    float doorH=7.0f, leafW=3.3f, leafH=doorH, leafT=0.12f;
    drawTexCube(sp,v,p, doorMid, doorH+0.13f, ST_Z_MAX,
                doorHi-doorLo+0.4f, 0.26f, 0.26f, frameCol, tex_wood, 3);
    drawTexCube(sp,v,p, doorLo-0.13f, doorH*0.5f, ST_Z_MAX,
                0.26f, doorH, 0.26f, frameCol, tex_wood, 3);
    drawTexCube(sp,v,p, doorHi+0.13f, doorH*0.5f, ST_Z_MAX,
                0.26f, doorH, 0.26f, frameCol, tex_wood, 3);
    auto drawLeaf=[&](float hinge,float rotY){
        glm::mat4 model=glm::translate(glm::mat4(1.f),{hinge,leafH*0.5f,ST_Z_MAX});
        model=myRotate(model,glm::radians(rotY),{0,1,0});
        model=glm::scale(model,{leafT,leafH,leafW});
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"),     1,GL_FALSE,glm::value_ptr(model));
        glUniformMatrix4fv(glGetUniformLocation(sp,"view"),      1,GL_FALSE,glm::value_ptr(v));
        glUniformMatrix4fv(glGetUniformLocation(sp,"projection"),1,GL_FALSE,glm::value_ptr(p));
        glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(doorCol));
        bindTex(sp,tex_wood,2);
        glBindVertexArray(texCubeVAO); glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
        glm::mat4 gm=glm::translate(glm::mat4(1.f),{hinge,leafH*0.6f,ST_Z_MAX+leafW*0.4f});
        gm=myRotate(gm,glm::radians(rotY),{0,1,0});
        gm=glm::scale(gm,{leafT*0.5f,leafH*0.55f,leafW*0.7f});
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"),1,GL_FALSE,glm::value_ptr(gm));
        glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(glassCol));
        glUniform1i(glGetUniformLocation(sp,"useTexture"),0);
        glBindVertexArray(texCubeVAO); glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
    };
    drawLeaf(doorLo,-90.f); drawLeaf(doorHi,90.f);
    drawCube(V,sp,v,p, doorLo-leafW*0.3f, leafH*0.42f, ST_Z_MAX+0.18f, 0.04f,0.10f,0.30f, brassCol);
    drawCube(V,sp,v,p, doorHi+leafW*0.3f, leafH*0.42f, ST_Z_MAX+0.18f, 0.04f,0.10f,0.30f, brassCol);
    // Arch trim: warm antique gold
    glm::vec3 archCol{0.537f,0.400f,0.184f};
    drawTexCube(sp,v,p, doorMid,    doorH+0.52f, ST_Z_MAX+0.02f, 2.5f,0.6f,0.30f,  archCol, tex_wood, 2);
    drawTexCube(sp,v,p, doorLo+0.8f,doorH+0.30f, ST_Z_MAX+0.02f, 1.5f,0.35f,0.28f, archCol, tex_wood, 2);
    drawTexCube(sp,v,p, doorHi-0.8f,doorH+0.30f, ST_Z_MAX+0.02f, 1.5f,0.35f,0.28f, archCol, tex_wood, 2);
}

void drawStallServiceZone(unsigned int V,unsigned int sp,glm::mat4 v,glm::mat4 p){
    // ── Refined palette for service zone ─────────────────────────────────────
    glm::vec3 WHITE  {0.961f,0.949f,0.929f};  // warm ivory counter
    glm::vec3 WOOD   {0.322f,0.200f,0.078f};  // dark walnut shelving
    glm::vec3 MENU_DK{0.082f,0.067f,0.059f};  // near-black menu board
    glm::vec3 MENU_CRM{0.878f,0.847f,0.788f}; // aged cream text area
    glm::vec3 STEEL  {0.514f,0.514f,0.522f};  // brushed steel
    glm::vec3 GLASS_C{0.647f,0.820f,0.843f};  // cool glass display
    glm::vec3 CAN_RED{0.678f,0.086f,0.110f};  // deep red can
    glm::vec3 CAN_BLU{0.118f,0.294f,0.678f};  // deep blue can
    glm::vec3 CANOPY {0.918f,0.910f,0.894f};  // soft white canopy
    glm::vec3 TILE   {0.714f,0.702f,0.678f};  // warm stone tile
    const float BX=-43.5f, Z0=-18.0f, Z1=8.0f, ZC=(Z0+Z1)*0.5f, ZW=Z1-Z0;
    // drawTexCube(sp,v,p, BX+1.55f, 9.30f, ZC, 3.30f,0.28f,ZW+1.0f, CANOPY, tex_ceiling, 2);
    // drawTexCube(sp,v,p, BX+3.22f, 8.52f, ZC, 0.22f,1.56f,ZW+1.0f, CANOPY, tex_ceiling, 2);
    // drawTexCube(sp,v,p, BX+1.55f, 8.52f, Z0-0.48f, 3.30f,1.56f,0.22f, CANOPY, tex_ceiling, 2);
    // drawTexCube(sp,v,p, BX+1.55f, 8.52f, Z1+0.48f, 3.30f,1.56f,0.22f, CANOPY, tex_ceiling, 2);
    // Canopy light strip: warm amber-white
    drawCube(V,sp,v,p, BX+3.12f, 7.74f, ZC, 0.05f,0.09f,ZW+0.7f, {0.996f,0.957f,0.800f});
    float mbZ[3]={Z0+4.0f, ZC, Z1-4.0f};
    for(int i=0;i<3;i++){
        drawCube(V,sp,v,p, BX+0.11f, 4.65f, mbZ[i], 0.10f,6.00f,7.00f, MENU_DK);
        drawCube(V,sp,v,p, BX+0.17f, 4.35f, mbZ[i], 0.05f,5.20f,6.30f, MENU_CRM);
        // Header accent bars: burgundy / ocean blue / forest green
        glm::vec3 hdr=(i==0)?glm::vec3{0.486f,0.106f,0.098f}
                            :(i==1)?glm::vec3{0.141f,0.310f,0.600f}
                                   :glm::vec3{0.180f,0.443f,0.157f};
        drawCube(V,sp,v,p, BX+0.14f, 7.55f, mbZ[i], 0.07f,0.48f,6.60f, hdr);
    }
    drawTexCube(sp,v,p, BX+1.15f, 0.66f, ZC, 1.95f,1.32f,ZW, WHITE, tex_wood, 2);
    drawTexCube(sp,v,p, BX+2.15f, 0.50f, ZC, 0.07f,1.00f,ZW-0.3f, WOOD, tex_wood, 2);
    drawTexCube(sp,v,p, BX+1.15f, 1.36f, ZC, 2.12f,0.14f,ZW+0.3f, WHITE, tex_wood, 2);
    drawCube(V,sp,v,p, BX+2.12f, 0.06f, ZC, 0.05f,0.12f,ZW-0.2f, STEEL);
    const float AX0=BX+1.15f, AX1=-30.5f, AXC=(AX0+AX1)*0.5f, AXW=AX1-AX0;
    // Large wooden counter in front of washroom door - REMOVED
    // drawTexCube(sp,v,p, AXC, 0.66f, Z0-0.15f, AXW,1.32f,1.95f, WHITE, tex_wood, 2);
    // drawTexCube(sp,v,p, AXC, 0.50f, Z0-1.10f, AXW-0.2f,1.00f,0.07f, WOOD, tex_wood, 2);
    // drawTexCube(sp,v,p, AXC, 1.36f, Z0-0.15f, AXW+0.2f,0.14f,2.12f, WHITE, tex_wood, 2);
    // drawCube(V,sp,v,p, AXC, 0.06f, Z0-1.08f, AXW-0.1f,0.12f,0.05f, STEEL);
    // drawTexCube(sp,v,p, AX0-0.06f, 0.66f, Z0-0.15f, 0.18f,1.32f,2.12f, WHITE, tex_wood, 2);
    const float GZ0=Z0+0.6f, GZ1=Z1-0.6f, GZC=(GZ0+GZ1)*0.5f, GZW=GZ1-GZ0;
    const float GX=BX+1.10f, GXW=1.85f, GBY=1.50f, GHT=1.05f;
    
    // ✅ REPLACED: Old boxy rectangular display case with cylindrical design
    // Cylindrical glass display case (smooth, professional appearance)
    float displayCylR = GXW * 0.5f;
    drawCylinderUpright(sp, v, p, 
        GX + GXW * 0.5f, GBY + GHT * 0.5f, GZC,
        displayCylR, GHT,
        GLASS_C, 0, 0);
    
    // Steel base ring
    drawCylinderUpright(sp, v, p,
        GX + GXW * 0.5f, GBY - 0.06f, GZC,
        displayCylR + 0.08f, 0.10f,
        STEEL, 0, 0);
    
    // Steel top ring
    drawCylinderUpright(sp, v, p,
        GX + GXW * 0.5f, GBY + GHT + 0.06f, GZC,
        displayCylR + 0.08f, 0.10f,
        STEEL, 0, 0);
    
    // Interior shelf (optional - for visual interest)
    drawCylinderUpright(sp, v, p,
        GX + GXW * 0.5f, GBY + GHT * 0.5f, GZC,
        displayCylR - 0.12f, 0.04f,
        {0.867f, 0.878f, 0.878f}, 0, 0);
    
    // Display case products: removed to eliminate unwanted squares
    // glm::vec3 prodC[4]={{0.780f,0.647f,0.212f},{0.678f,0.298f,0.125f},{0.212f,0.545f,0.322f},{0.651f,0.235f,0.212f}};
    // for(int pd=0;pd<9;pd++){
    //     float pz=GZ0+0.5f+pd*(GZW-1.0f)/8.f, shv=(pd%2==0)?0.0f:0.36f;
    //     drawCube(V,sp,v,p, GX+GXW*0.55f, GBY+0.20f+shv, pz, 0.26f,0.26f,0.30f, prodC[pd%4]);
    // }
    
    const float CNZC=Z1-2.6f, CNX=BX+2.25f, CNY0=1.52f;
    for(int row=0;row<3;row++)
        for(int col=0;col<5;col++){
            float cz=CNZC-1.1f+col*0.54f, cy=CNY0+row*0.30f;
            drawCylinderUpright(sp,v,p, CNX, cy+0.13f, cz, 0.24f,0.26f, (row%2==0)?CAN_RED:CAN_BLU);
        }
    drawCube(V,sp,v,p, BX+2.34f, 1.54f, CNZC, 0.05f,0.18f,2.90f, {0.949f,0.918f,0.839f});
    drawCube(V,sp,v,p, BX+2.22f, 0.90f, Z0+3.2f, 0.07f,0.52f,2.20f, WHITE);
    drawCube(V,sp,v,p, BX+2.26f, 1.06f, Z0+3.2f, 0.04f,0.10f,1.90f, {0.149f,0.529f,0.647f});
    drawCube(V,sp,v,p, BX+2.26f, 0.84f, Z0+3.2f, 0.04f,0.18f,1.60f, {0.082f,0.082f,0.098f});
    // Pendant lights: brushed steel with warm globe
    for(int i=0;i<5;i++){
        float pz=Z0+1.8f+i*(ZW-3.6f)/4.f, px=BX+1.85f;
        drawCube(V,sp,v,p, px, 8.52f, pz, 0.05f,1.56f,0.05f, STEEL);
        drawCube(V,sp,v,p, px, 6.98f, pz, 0.68f,0.07f,0.68f, STEEL);
        drawCube(V,sp,v,p, px, 6.72f, pz, 0.58f,0.38f,0.58f, STEEL);
        drawCube(V,sp,v,p, px, 6.53f, pz, 0.36f,0.14f,0.36f, STEEL);
        // Globe: warm incandescent white
        drawSphereScaled(sp,v,p, px, 6.72f, pz, 0.18f,0.18f,0.18f, {0.996f,0.957f,0.839f});
    }
    float posZ=Z1-1.3f;
    // POS terminal: dark charcoal
    drawCube(V,sp,v,p, BX+1.58f, 1.50f, posZ, 0.55f,0.10f,0.44f, {0.110f,0.110f,0.122f});
    {
        glm::mat4 sm=glm::translate(glm::mat4(1.f),{BX+1.50f,1.80f,posZ});
        sm=myRotate(sm,glm::radians(-22.f),{0.f,0.f,1.f});
        sm=glm::scale(sm,{0.06f,0.54f,0.40f});
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"),     1,GL_FALSE,glm::value_ptr(sm));
        glUniformMatrix4fv(glGetUniformLocation(sp,"view"),      1,GL_FALSE,glm::value_ptr(v));
        glUniformMatrix4fv(glGetUniformLocation(sp,"projection"),1,GL_FALSE,glm::value_ptr(p));
        // POS screen: ocean blue
        glUniform3f(glGetUniformLocation(sp,"objectColor"),0.180f,0.451f,0.718f);
        glUniform1i(glGetUniformLocation(sp,"useTexture"),0);
        glBindVertexArray(texCubeVAO); glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
    }
    drawTexCube(sp,v,p, BX+3.6f, 0.005f, ZC, 2.90f,0.02f,ZW+1.0f, TILE, tex_carpet, 2);
    // drawCeilingLEDLight(sp,v,p, BX+1.5f, 9.82f, ZC-5.5f, 2.6f);
    // drawCeilingLEDLight(sp,v,p, BX+1.5f, 9.82f, ZC+4.5f, 2.6f);
}

// ═════════════════════════════════════════════════════════════════════════════
//  Helper: draw a cylinder aligned to an arbitrary direction
//  Uses the existing cylinder VAO (cylVAO2) – cylinder of height 1, radius 0.5
// ═════════════════════════════════════════════════════════════════════════════
void drawCylinderAligned(unsigned int sp, glm::mat4 view, glm::mat4 proj,
                         glm::vec3 center, glm::vec3 dir, float length, float radius,
                         glm::vec3 color)
{
    dir = glm::normalize(dir);
    glm::vec3 up(0.f, 1.f, 0.f);
    glm::vec3 axis = glm::cross(up, dir);
    float angle = acosf(glm::dot(up, dir));
    
    glm::mat4 model = glm::translate(glm::mat4(1.f), center);
    if (angle > 0.001f)
        model = glm::rotate(model, angle, axis);
    model = glm::scale(model, glm::vec3(radius, length, radius));
    
    glUniformMatrix4fv(glGetUniformLocation(sp, "model"),      1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sp, "view"),       1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sp, "projection"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniform3fv(glGetUniformLocation(sp, "objectColor"), 1, glm::value_ptr(color));
    glUniform1i(glGetUniformLocation(sp, "useTexture"), 0);
    glBindVertexArray(cylVAO2);
    glDrawArrays(GL_TRIANGLES, 0, cylCount2);
}

// ═════════════════════════════════════════════════════════════════════════════
//  Elegant Fractal Plant – smooth branches, delicate leaf clusters, blossoms
// ═════════════════════════════════════════════════════════════════════════════
// ═════════════════════════════════════════════════════════════════════════════
//  FRACTAL TREE  –  matching friend's style (bark trunk + cone leaf tufts)
//  Adapted to use your existing draw helpers
// ═════════════════════════════════════════════════════════════════════════════

static void drawFractalBranch(unsigned int sp, glm::mat4 view, glm::mat4 proj,
                              glm::mat4 transform,
                              float length, float radius,
                              int depth, int maxDepth)
{
    // ── Bark color (brown, like your friend's code) ─────────────────────────
    const glm::vec3 BARK(0.36f, 0.22f, 0.10f);

    // ── Draw branch cylinder ────────────────────────────────────────────────
    // transform's origin = base of this branch segment.
    // Cylinder is drawn upright along Y, centered at (0, length*0.5, 0) in local space.
    // We extract the world-space center and direction from the transform matrix.
    glm::vec3 base  = glm::vec3(transform[3]);                         // origin of transform
    glm::vec3 up    = glm::normalize(glm::vec3(transform[1]));         // local Y axis = grow direction
    glm::vec3 mid   = base + up * (length * 0.5f);
    glm::vec3 tip   = base + up * length;

    drawCylinderAligned(sp, view, proj, mid, up, length, radius, BARK);

    // ── Leaf tuft at terminal twigs ─────────────────────────────────────────
    if (depth == 0)
    {
        const glm::vec3 LEAF(0.18f, 0.55f, 0.15f);

        // Main cone tuft — wider/taller than the branch radius
        float coneH = radius * 9.0f;
        float coneR = radius * 5.0f;

        // drawCylinderAligned works for cones too if we use the cone VAO;
        // but since we have drawSphereScaled available we use layered spheres
        // to mimic a cone silhouette (matches your scene style better):
        for (int layer = 0; layer < 4; ++layer) {
            float t      = (float)layer / 3.0f;
            float layerY = tip.y + coneH * t;
            float layerR = coneR * (1.0f - t * 0.85f);
            drawSphereScaled(sp, view, proj,
                tip.x, layerY, tip.z,
                layerR, layerR * 0.55f, layerR,
                LEAF, 0, 0);
        }
        return;
    }

    // ── Recurse: three child branches like your friend's code ───────────────
    float childLen    = length * 0.68f;
    float childRadius = radius * 0.62f;
    int   childDepth  = depth - 1;

    struct BranchDef { float rotY; float tiltX; };
    BranchDef branches[] = {
        { -40.f,  28.f },   // left fork
        {  40.f,  28.f },   // right fork
        {   0.f,  14.f },   // centre (slight forward lean)
    };

    // Move to the tip of the current branch segment
    glm::mat4 tipTransform = glm::translate(transform, glm::vec3(0.f, length, 0.f));

    for (auto& b : branches) {
        glm::mat4 t = glm::rotate(tipTransform,
            glm::radians(b.rotY), glm::vec3(0.f, 1.f, 0.f));
        t = glm::rotate(t,
            glm::radians(b.tiltX), glm::vec3(1.f, 0.f, 0.f));

        drawFractalBranch(sp, view, proj, t, childLen, childRadius,
                          childDepth, maxDepth);
    }
}

// ── Public entry: grows one tree from world position ───────────────────────
static void drawFractalPlant(unsigned int sp, glm::mat4 view, glm::mat4 proj,
                             float vaseTopX, float vaseTopY, float vaseTopZ)
{
    // Start transform: identity at the base position, growing straight up
    glm::mat4 base = glm::translate(glm::mat4(1.f),
                                    glm::vec3(vaseTopX, vaseTopY, vaseTopZ));

    // Trunk: length 1.4, base radius 0.07, 5 levels deep (like friend's depth 6 scaled down)
    drawFractalBranch(sp, view, proj, base,
                      1.4f,   // trunk length  — sized for your scene
                      0.07f,  // base radius
                      5,      // recursion depth
                      5);
}

void drawStallDiningZone(unsigned int V,unsigned int sp,glm::mat4 v,glm::mat4 p){
    auto makeTable=[&](float tx, float tz){
        glm::vec3 topCol{0.898f,0.871f,0.820f};
        glm::vec3 legCol{0.239f,0.157f,0.078f};
        glm::vec3 edgeCol{0.780f,0.740f,0.680f};
        glm::vec3 candleCol{0.95f,0.93f,0.88f};
        glm::vec3 holderCol{0.70f,0.65f,0.55f};
        
        float tableH = 0.88f;
        
        // Tabletop
        drawTexCube(sp, v, p, tx, tableH + 0.025f, tz, 1.5f, 0.05f, 1.3f, topCol, tex_wood, 2);
        // Edge trim
        drawTexCube(sp, v, p, tx, tableH + 0.055f, tz, 1.54f, 0.018f, 1.34f, edgeCol, 0, 0);
        
        // Apron (under-table frame)
        drawTexCube(sp, v, p, tx, tableH + 0.04f, tz + 0.58f, 1.3f, 0.08f, 0.08f, legCol, 0, 0);
        drawTexCube(sp, v, p, tx, tableH + 0.04f, tz - 0.58f, 1.3f, 0.08f, 0.08f, legCol, 0, 0);
        drawTexCube(sp, v, p, tx + 0.65f, tableH + 0.04f, tz, 0.08f, 0.08f, 1.12f, legCol, 0, 0);
        drawTexCube(sp, v, p, tx - 0.65f, tableH + 0.04f, tz, 0.08f, 0.08f, 1.12f, legCol, 0, 0);
        
        // Four legs
        float legLX = 0.62f, legLZ = 0.54f;
        drawCylinderUpright(sp, v, p, tx + legLX, tableH * 0.5f, tz + legLZ, 0.10f, tableH, legCol, tex_wood, 1);
        drawCylinderUpright(sp, v, p, tx - legLX, tableH * 0.5f, tz + legLZ, 0.10f, tableH, legCol, tex_wood, 1);
        drawCylinderUpright(sp, v, p, tx + legLX, tableH * 0.5f, tz - legLZ, 0.10f, tableH, legCol, tex_wood, 1);
        drawCylinderUpright(sp, v, p, tx - legLX, tableH * 0.5f, tz - legLZ, 0.10f, tableH, legCol, tex_wood, 1);
        
        // Candle holder
        drawCylinderUpright(sp, v, p, tx, tableH + 0.06f, tz, 0.14f, 0.06f, holderCol, 0, 0);
        // Candle
        drawCylinderUpright(sp, v, p, tx, tableH + 0.14f, tz, 0.06f, 0.10f, candleCol, 0, 0);
        // Candle flame glow
        drawSphereScaled(sp, v, p, tx, tableH + 0.22f, tz, 0.025f, 0.025f, 0.025f, glm::vec3(1.0f, 0.8f, 0.3f));
    };
    
    auto makeChair=[&](float cx, float cz, float rotY, float tx, float tz){
        glm::vec3 seatCol{0.522f,0.314f,0.133f};
        glm::vec3 legCol{0.294f,0.180f,0.082f};
        glm::vec3 backLT{0.600f,0.380f,0.160f};
        
        float awayX = 0.0f, awayZ = 1.0f;
        float dxRaw = cx - tx, dzRaw = cz - tz;
        float dLen = sqrtf(dxRaw * dxRaw + dzRaw * dzRaw);
        if(dLen > 0.001f){
            awayX = dxRaw / dLen;
            awayZ = dzRaw / dLen;
        }
        
        float seatH = 0.50f;
        
        // Seat cushion
        glm::mat4 seatM = glm::translate(glm::mat4(1.f), {cx, seatH, cz});
        seatM = glm::rotate(seatM, glm::radians(rotY), {0, 1, 0});
        seatM = glm::scale(seatM, {0.60f, 0.10f, 0.55f});
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"), 1,GL_FALSE,glm::value_ptr(seatM));
        glUniformMatrix4fv(glGetUniformLocation(sp,"view"), 1,GL_FALSE,glm::value_ptr(v));
        glUniformMatrix4fv(glGetUniformLocation(sp,"projection"), 1,GL_FALSE,glm::value_ptr(p));
        glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(seatCol));
        bindTex(sp, tex_wood, 2);
        glBindVertexArray(texCubeVAO); glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
        
        // Cushion front lip highlight
        glm::mat4 lipM = glm::translate(glm::mat4(1.f), {cx + awayX * 0.0f, seatH + 0.045f, cz + awayZ * 0.0f});
        lipM = glm::rotate(lipM, glm::radians(rotY), {0, 1, 0});
        lipM = glm::translate(lipM, {0, 0, 0.235f});
        lipM = glm::scale(lipM, {0.48f, 0.03f, 0.08f});
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"), 1,GL_FALSE,glm::value_ptr(lipM));
        glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(backLT));
        glBindVertexArray(texCubeVAO); glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
        
        // Backrest
        float backX = cx + awayX * 0.26f;
        float backZ = cz + awayZ * 0.26f;
        glm::mat4 backM = glm::translate(glm::mat4(1.f), {backX, seatH + 0.38f, backZ});
        backM = glm::rotate(backM, glm::radians(rotY), {0, 1, 0});
        backM = glm::scale(backM, {0.58f, 0.72f, 0.09f});
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"), 1,GL_FALSE,glm::value_ptr(backM));
        glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(seatCol));
        glBindVertexArray(texCubeVAO); glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
        
        // Backrest highlight strip
        glm::mat4 hlM = glm::translate(glm::mat4(1.f), {backX, seatH + 0.40f, backZ - 0.045f});
        hlM = glm::rotate(hlM, glm::radians(rotY), {0, 1, 0});
        hlM = glm::translate(hlM, {0, 0, 0.0f});
        hlM = glm::scale(hlM, {0.44f, 0.60f, 0.036f});
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"), 1,GL_FALSE,glm::value_ptr(hlM));
        glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(backLT));
        glBindVertexArray(texCubeVAO); glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
        
        // Backrest top cap
        glm::mat4 capM = glm::translate(glm::mat4(1.f), {backX, seatH + 0.74f, backZ});
        capM = glm::rotate(capM, glm::radians(rotY), {0, 1, 0});
        capM = glm::scale(capM, {0.52f, 0.08f, 0.11f});
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"), 1,GL_FALSE,glm::value_ptr(capM));
        glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(backLT));
        glBindVertexArray(texCubeVAO); glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
        
        // Four legs
        float legOffsets[4][2] = {{-0.22f, -0.20f}, {0.22f, -0.20f}, {-0.22f, 0.20f}, {0.22f, 0.20f}};
        for(auto& off : legOffsets){
            float cosR = cosf(glm::radians(rotY));
            float sinR = sinf(glm::radians(rotY));
            float lx = cx + off[0] * cosR - off[1] * sinR;
            float lz = cz + off[0] * sinR + off[1] * cosR;
            drawCylinderUpright(sp, v, p, lx, 0.25f, lz, 0.07f, 0.50f, legCol, tex_wood, 1);
        }
        
        // Leg stretcher (cross-brace)
        float stretchX = cx;
        float stretchZ = cz;
        glm::mat4 stretchM1 = glm::translate(glm::mat4(1.f), {stretchX, 0.18f, stretchZ});
        stretchM1 = glm::rotate(stretchM1, glm::radians(rotY), {0, 1, 0});
        stretchM1 = glm::scale(stretchM1, {0.40f, 0.036f, 0.036f});
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"), 1,GL_FALSE,glm::value_ptr(stretchM1));
        glUniform3fv(glGetUniformLocation(sp,"objectColor"),1,glm::value_ptr(legCol));
        glBindVertexArray(texCubeVAO); glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
        
        glm::mat4 stretchM2 = glm::translate(glm::mat4(1.f), {stretchX, 0.18f, stretchZ});
        stretchM2 = glm::rotate(stretchM2, glm::radians(rotY), {0, 1, 0});
        stretchM2 = glm::scale(stretchM2, {0.036f, 0.036f, 0.40f});
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"), 1,GL_FALSE,glm::value_ptr(stretchM2));
        glBindVertexArray(texCubeVAO); glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
    };
    
    struct TablePos{float x,z;};
    TablePos tables[8]={
        {-25.f,-16.f},{-20.f,-16.f},{-25.f,-9.f},{-20.f,-9.f},
        {-25.f, -2.f},{-20.f, -2.f},{-25.f, 5.f},{-20.f, 5.f}
    };
    for(auto& t:tables){
        makeTable(t.x,t.z);
        float dirs[4]={0.f,90.f,180.f,270.f}, cr=1.65f;
        for(int di=0;di<4;di++){
            float rad=glm::radians(dirs[di]);
            makeChair(t.x+cr*sinf(rad), t.z+cr*cosf(rad), dirs[di]+180.f, t.x, t.z);
        }
    }
}

void drawStallCeilingLights(unsigned int sp,glm::mat4 v,glm::mat4 p){
    // Ceiling lights removed to eliminate unwanted objects
    // drawCeilingLEDLight(sp,v,p,-36.f,9.82f,-5.f,2.6f);
}

// ═════════════════════════════════════════════════════════════════════════════
//  Hall ↔ Stall Swing Gate
// ═════════════════════════════════════════════════════════════════════════════
void drawHallStallGate(unsigned int V, unsigned int sp,
                        glm::mat4 view, glm::mat4 proj)
{
    // ── Palette ────────────────────────────────────────────────────────────
    const glm::vec3 frameCol  {0.20f, 0.14f, 0.08f};  // dark walnut frame
    const glm::vec3 leafCol   {0.28f, 0.19f, 0.09f};  // lighter walnut leaf
    const glm::vec3 glassCol  {0.54f, 0.74f, 0.88f};  // silver-blue glass
    const glm::vec3 brassCol  {0.79f, 0.66f, 0.30f};  // aged brass hardware
    const glm::vec3 signOpen  {0.22f, 0.70f, 0.39f};  // emerald – open
    const glm::vec3 signClosed{0.79f, 0.66f, 0.30f};  // brass – closed

    // ── Gate geometry constants ─────────────────────────────────────────────
    // Hinge pivot: left cinema wall (replaces old door)
    const float HINGE_X = -14.0f;      // left cinema wall X
    const float HINGE_Z = -9.5f;      // left cinema wall Z (replaces door position)
    const float HINGE_Y =  0.0f;       // ground

    const float GATE_W   =  3.12f;     // leaf width  (swings along Z axis) - increased 1/5th
    const float GATE_H   =  2.917f;    // leaf height - reduced 1/6th
    const float GATE_T   =  0.10f;     // leaf thickness
    const float FRAME_T  =  0.18f;     // frame bar thickness

    // ── 1. Static frame posts ────────────────────────────────────────────────
    // Left post (at the hinge side, on the boundary wall)
    drawTexCube(sp, view, proj,
        HINGE_X - FRAME_T * 0.5f,
        GATE_H * 0.5f,
        HINGE_Z - FRAME_T * 0.5f,
        FRAME_T, GATE_H + 0.20f, FRAME_T,
        frameCol, tex_wood, 3);

    // Right post (far end, into the stall — fixed reference)
    drawTexCube(sp, view, proj,
        HINGE_X - FRAME_T * 0.5f,
        GATE_H * 0.5f,
        HINGE_Z - GATE_W - FRAME_T,
        FRAME_T, GATE_H + 0.20f, FRAME_T,
        frameCol, tex_wood, 3);

    // Top crossbar
    drawTexCube(sp, view, proj,
        HINGE_X - FRAME_T * 0.5f,
        GATE_H + FRAME_T * 0.5f,
        HINGE_Z - GATE_W * 0.5f - FRAME_T * 0.5f,
        FRAME_T, FRAME_T, GATE_W + FRAME_T * 2.0f,
        frameCol, tex_wood, 3);

    // ── 2. Animated leaf ─────────────────────────────────────────────────────
    // Pivot is at (HINGE_X, *, HINGE_Z).
    // Closed: leaf stretches from HINGE_Z toward HINGE_Z - GATE_W (into stall).
    // Open:   leaf rotates ~90° around Y, blocking neither doorway.
    {
        glm::mat4 m = glm::mat4(1.f);

        // Step A: move to hinge pivot in world space
        m = glm::translate(m, {HINGE_X, GATE_H * 0.5f, HINGE_Z});

        // Step B: rotate around Y at the hinge (positive angle opens toward +X)
        m = glm::rotate(m, glm::radians(gateAngle), {0.f, 1.f, 0.f});

        // Step C: position leaf so center is at origin (for proper scaling)
        m = glm::translate(m, {0.f, 0.f, -GATE_W * 0.5f});

        // Step D: scale to leaf dimensions
        m = glm::scale(m, {GATE_T, GATE_H, GATE_W});

        glUniformMatrix4fv(glGetUniformLocation(sp, "model"),      1, GL_FALSE, glm::value_ptr(m));
        glUniformMatrix4fv(glGetUniformLocation(sp, "view"),       1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(sp, "projection"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniform3fv(glGetUniformLocation(sp, "objectColor"), 1, glm::value_ptr(leafCol));
        bindTex(sp, tex_wood, 2);
        glBindVertexArray(texCubeVAO);
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

        // ── 2b. Brass handle ────────────────────────────────────────────────
        glm::mat4 mh = glm::mat4(1.f);
        mh = glm::translate(mh, {HINGE_X, GATE_H * 0.42f, HINGE_Z});
        mh = glm::rotate(mh, glm::radians(gateAngle), {0.f, 1.f, 0.f});
        // Place handle near the free edge of the leaf
        mh = glm::translate(mh, {GATE_T * 0.8f, 0.f, -(GATE_W - 0.35f)});
        mh = glm::scale(mh, {0.07f, 0.32f, 0.07f});

        glUniformMatrix4fv(glGetUniformLocation(sp, "model"),      1, GL_FALSE, glm::value_ptr(mh));
        glUniformMatrix4fv(glGetUniformLocation(sp, "view"),       1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(sp, "projection"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniform3fv(glGetUniformLocation(sp, "objectColor"), 1, glm::value_ptr(brassCol));
        glUniform1i(glGetUniformLocation(sp, "useTexture"), 0);
        glBindVertexArray(texCubeVAO);
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
    }

    // ── 3. Hinge pins (static, on the frame post) ───────────────────────────
    for (float hy : {0.35f, GATE_H - 0.35f}) {
        glm::mat4 mp = glm::translate(glm::mat4(1.f),
            {HINGE_X - FRAME_T * 0.5f, hy, HINGE_Z});
        mp = glm::scale(mp, {0.12f, 0.20f, 0.12f});

        glUniformMatrix4fv(glGetUniformLocation(sp, "model"),      1, GL_FALSE, glm::value_ptr(mp));
        glUniformMatrix4fv(glGetUniformLocation(sp, "view"),       1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(sp, "projection"), 1, GL_FALSE, glm::value_ptr(proj));
        glUniform3fv(glGetUniformLocation(sp, "objectColor"), 1, glm::value_ptr(brassCol));
        glUniform1i(glGetUniformLocation(sp, "useTexture"), 0);
        glBindVertexArray(texCubeVAO);
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
    }

    // ── 4. Open/closed status strip above the frame ──────────────────────────
    const glm::vec3& stripCol = gateOpen ? signOpen : signClosed;
    drawCube(V, sp, view, proj,
        HINGE_X - FRAME_T * 0.5f,
        GATE_H + 0.58f,
        HINGE_Z - GATE_W * 0.5f,
        FRAME_T + 0.04f, 0.22f, GATE_W * 0.80f,
        {0.06f, 0.08f, 0.11f});          // dark panel background
    drawCube(V, sp, view, proj,
        HINGE_X - FRAME_T * 0.5f,
        GATE_H + 0.58f,
        HINGE_Z - GATE_W * 0.5f,
        FRAME_T + 0.02f, 0.13f, GATE_W * 0.60f,
        stripCol);
}

// ═════════════════════════════════════════════════════════════════════════════
//  RENDER SCENE
// ═════════════════════════════════════════════════════════════════════════════
#include "corridor.h"

void renderScene(unsigned int VAO,unsigned int sofaVAO,unsigned int sp,
                  glm::mat4 view,glm::mat4 proj){
    drawFloor(VAO,sp,view,proj);
    drawWalls(VAO,sp,view,proj);
    drawCeiling(VAO,sp,view,proj);
    drawScreen(VAO,sp,view,proj);
    drawSolarSystemWrapper(VAO,sp,view,proj);
    drawVIPRows(sofaVAO,sp,view,proj);
    drawAllStaircases(VAO,sp,view,proj);
    drawRow12RestrictionCones(VAO,sp,view,proj);
    drawWallLights(VAO,sp,view,proj);
    drawModernSpotlight(VAO,sp,view,proj);
    // drawLeftWallDoor(VAO,sp,view,proj);  // REPLACED BY ANIMATED HALL GATE
    drawRoomDoorFrame(VAO,sp,view,proj);
    drawCorridor(VAO, sp, view, proj);
    drawStallShell(VAO,sp,view,proj);
    drawStallFrontDoor(VAO,sp,view,proj);
    drawStallServiceZone(VAO,sp,view,proj);
    drawStallDiningZone(VAO,sp,view,proj);
    
    // Floor planters
    glm::vec3 POT_DARK {0.118f, 0.102f, 0.082f};
    glm::vec3 POT_BAND {0.788f, 0.682f, 0.220f};
    float plantCorners[4][2] = {
        {-27.f,-19.f},{-15.f,-19.f},{-27.f,8.0f},{-17.0f,8.0f}
    };
    for(int i = 0; i < 4; ++i){
        float px = plantCorners[i][0], pz = plantCorners[i][1];
        drawCylinderUpright(sp, view, proj, px, 0.50f, pz, 0.65f, 1.00f, POT_DARK, tex_brick, 3);
        drawCylinderUpright(sp, view, proj, px, 0.98f, pz, 0.68f, 0.06f, POT_BAND, 0, 0);
        drawCylinderUpright(sp, view, proj, px, 1.02f, pz, 0.60f, 0.04f, glm::vec3{0.094f, 0.075f, 0.059f}, 0, 0);
        drawFractalPlant(sp, view, proj, px, 1.02f, pz);
    }
    
    // drawStallCeilingLights(sp,view,proj);
    drawWashroomConnectingDoor(VAO,sp,view,proj);
    drawHallStallGate(VAO, sp, view, proj);
    drawWashroom(sp);
}

// ═════════════════════════════════════════════════════════════════════════════
//  INPUT
// ═════════════════════════════════════════════════════════════════════════════
void processInput(GLFWwindow* window){
    if(glfwGetKey(window,GLFW_KEY_ESCAPE)==GLFW_PRESS) glfwSetWindowShouldClose(window,true);
    
    // ── Camera Mode: Orbit (O) ────────────────────────────────────────────────
    {
        static bool kOrbit = false;
        if(glfwGetKey(window,GLFW_KEY_O)==GLFW_PRESS && !kOrbit){
            if(cameraMode == CameraMode::ORBIT) {
                cameraMode = CameraMode::FREE;
                std::cout<<"[Camera Mode] FREE\n";
            } else {
                cameraMode = CameraMode::ORBIT;
                std::cout<<"[Camera Mode] ORBIT - Auto-rotating around cinema\n";
            }
            kOrbit = true;
        }
        if(glfwGetKey(window,GLFW_KEY_O)==GLFW_RELEASE) kOrbit = false;
    }
    
    // ── Camera Mode: Top View (I) ─────────────────────────────────────────────
    {
        static bool kTopView = false;
        if(glfwGetKey(window,GLFW_KEY_I)==GLFW_PRESS && !kTopView){
            if(cameraMode == CameraMode::TOP_VIEW) {
                cameraMode = CameraMode::FREE;
                std::cout<<"[Camera Mode] FREE\n";
            } else {
                cameraMode = CameraMode::TOP_VIEW;
                cameraPos = glm::vec3(0.0f, 20.0f, 0.0f);
                pitch = -90.0f;
                yaw = -90.0f;
                roll = 0.0f;
                std::cout<<"[Camera Mode] TOP_VIEW - Bird's-eye view\n";
            }
            kTopView = true;
        }
        if(glfwGetKey(window,GLFW_KEY_I)==GLFW_RELEASE) kTopView = false;
    }
    
    // ── Camera Reset (P) ──────────────────────────────────────────────────────
    {
        static bool kReset = false;
        if(glfwGetKey(window,GLFW_KEY_P)==GLFW_PRESS && !kReset){
            cameraMode = CameraMode::FREE;
            cameraPos   = DEFAULT_CAMERA_POS;
            cameraFront = DEFAULT_CAMERA_FRONT;
            pitch = DEFAULT_PITCH;
            yaw = DEFAULT_YAW;
            roll = DEFAULT_ROLL;
            std::cout<<"[Camera] RESET to default position\n";
            kReset = true;
        }
        if(glfwGetKey(window,GLFW_KEY_P)==GLFW_RELEASE) kReset = false;
    }
    
    // ── Scene Navigation: Corridor (R) ────────────────────────────────────────
    {
        static bool kCorridor = false;
        if(glfwGetKey(window,GLFW_KEY_R)==GLFW_PRESS && !kCorridor){
            cameraMode = CameraMode::FREE;
            cameraPos = glm::vec3(-29.0f, 3.0f, 15.0f);
            pitch = -10.0f;
            yaw = -90.0f;
            roll = 0.0f;
            std::cout<<"[Navigation] Entering CORRIDOR\n";
            kCorridor = true;
        }
        if(glfwGetKey(window,GLFW_KEY_R)==GLFW_RELEASE) kCorridor = false;
    }
    
    // ── Scene Navigation: Interior Washroom (J) ───────────────────────────────
    {
        static bool kWashroom = false;
        if(glfwGetKey(window,GLFW_KEY_J)==GLFW_PRESS && !kWashroom){
            cameraMode = CameraMode::FREE;
            cameraPos = glm::vec3(-32.0f, 4.0f, -25.0f);
            pitch = -15.0f;
            yaw = 0.0f;
            roll = 0.0f;
            std::cout<<"[Navigation] Entering WASHROOM\n";
            kWashroom = true;
        }
        if(glfwGetKey(window,GLFW_KEY_J)==GLFW_RELEASE) kWashroom = false;
    }
    
    // ── Scene Navigation: Return to Main Hall (B) ─────────────────────────────
    {
        static bool kMainHall = false;
        if(glfwGetKey(window,GLFW_KEY_B)==GLFW_PRESS && !kMainHall){
            cameraMode = CameraMode::FREE;
            cameraPos = DEFAULT_CAMERA_POS;
            pitch = DEFAULT_PITCH;
            yaw = DEFAULT_YAW;
            roll = DEFAULT_ROLL;
            std::cout<<"[Navigation] Returning to MAIN HALL\n";
            kMainHall = true;
        }
        if(glfwGetKey(window,GLFW_KEY_B)==GLFW_RELEASE) kMainHall = false;
    }
    
    // ── Free camera movement (only in FREE mode) ──────────────────────────────
    if(cameraMode == CameraMode::FREE){
        glm::vec3 front;
        front.x=cos(glm::radians(yaw))*cos(glm::radians(pitch));
        front.y=sin(glm::radians(pitch));
        front.z=sin(glm::radians(yaw))*cos(glm::radians(pitch));
        cameraFront=glm::normalize(front);
        glm::vec3 right=glm::normalize(glm::cross(cameraFront,cameraUp));
        float cs=5.f*deltaTime;
        if(glfwGetKey(window,GLFW_KEY_W)==GLFW_PRESS) cameraPos+=cs*cameraFront;
        if(glfwGetKey(window,GLFW_KEY_S)==GLFW_PRESS) cameraPos-=cs*cameraFront;
        if(glfwGetKey(window,GLFW_KEY_A)==GLFW_PRESS) cameraPos-=right*cs;
        if(glfwGetKey(window,GLFW_KEY_D)==GLFW_PRESS) cameraPos+=right*cs;
        if(glfwGetKey(window,GLFW_KEY_E)==GLFW_PRESS) cameraPos+=cs*cameraUp;
        if(glfwGetKey(window,GLFW_KEY_Q)==GLFW_PRESS) cameraPos-=cs*cameraUp;
        float rs=45.f*deltaTime;
        if(glfwGetKey(window,GLFW_KEY_X)==GLFW_PRESS) pitch+=rs;
        if(glfwGetKey(window,GLFW_KEY_C)==GLFW_PRESS) pitch-=rs;
        if(glfwGetKey(window,GLFW_KEY_Y)==GLFW_PRESS) yaw+=rs;
        if(glfwGetKey(window,GLFW_KEY_H)==GLFW_PRESS) yaw-=rs;
        if(glfwGetKey(window,GLFW_KEY_Z)==GLFW_PRESS) roll+=rs;
        if(glfwGetKey(window,GLFW_KEY_V)==GLFW_PRESS) roll-=rs;
    }
    else if(cameraMode == CameraMode::ORBIT){
        // Auto-rotate around cinema center
        orbitAngle += 15.0f * deltaTime;  // 15 degrees per second
        cameraPos = glm::vec3(
            cos(glm::radians(orbitAngle)) * orbitRadius,
            orbitHeight,
            sin(glm::radians(orbitAngle)) * orbitRadius
        );
        glm::vec3 front;
        front.x=cos(glm::radians(yaw))*cos(glm::radians(pitch));
        front.y=sin(glm::radians(pitch));
        front.z=sin(glm::radians(yaw))*cos(glm::radians(pitch));
        cameraFront=glm::normalize(front);
    }
    else if(cameraMode == CameraMode::TOP_VIEW){
        // Top view looking straight down - no rotation
        cameraFront = glm::vec3(0.0f, -1.0f, 0.0f);
    }

    #define LTOGGLE(key,var,flagname) \
      {static bool flagname=false; \
       if(glfwGetKey(window,key)==GLFW_PRESS&&!flagname){ \
           var=!var; flagname=true; \
           std::cout<<"["#var"] = "<<(var?"ON":"OFF")<<"\n"; \
       } \
       if(glfwGetKey(window,key)==GLFW_RELEASE) flagname=false;}

    LTOGGLE(GLFW_KEY_1, directionalLightOn, _k1)
    LTOGGLE(GLFW_KEY_2, pointLightsOn,      _k2)
    LTOGGLE(GLFW_KEY_3, spotLightOn,        _k3)
    LTOGGLE(GLFW_KEY_5, ambientOn,          _k5)
    LTOGGLE(GLFW_KEY_6, diffuseOn,          _k6)
    LTOGGLE(GLFW_KEY_7, specularOn,         _k7)
    LTOGGLE(GLFW_KEY_8, emissiveOn,         _k8)
    LTOGGLE(GLFW_KEY_T, screenRawTex,       _kT)
    LTOGGLE(GLFW_KEY_F, floorRawTex,        _kF)
    LTOGGLE(GLFW_KEY_N, coneRawTex,         _kN)
    LTOGGLE(GLFW_KEY_U, wallRawTex,         _kU)

    #undef LTOGGLE

    {
        static bool k4=false;
        if(glfwGetKey(window,GLFW_KEY_4)==GLFW_PRESS && !k4){
            toggleWashroomLight();
            std::cout<<"[washroomLight] toggled\n";
            k4=true;
        }
        if(glfwGetKey(window,GLFW_KEY_4)==GLFW_RELEASE) k4=false;
    }

    // Hall ↔ Stall swing gate  →  key G (changed from O to avoid conflict)
    {
        static bool kG = false;
        if (glfwGetKey(window, GLFW_KEY_G) == GLFW_PRESS && !kG) {
            gateOpen      = !gateOpen;
            gateTarget    = gateOpen ? 90.0f : 0.0f;
            gateAnimating = true;
            std::cout << "[Hall Gate] " << (gateOpen ? "OPENING" : "CLOSING") << "\n";
            kG = true;
        }
        if (glfwGetKey(window, GLFW_KEY_G) == GLFW_RELEASE) kG = false;
    }

    // Washroom door (original P, but now conflicts with reset - changed to M)
    {
        static bool kM = false;
        if(glfwGetKey(window,GLFW_KEY_M)==GLFW_PRESS && !kM){
            wdoorOpen     = !wdoorOpen;
            wdoorAnimating = true;
            std::cout<<"[Washroom Door] " << (wdoorOpen ? "OPENING" : "CLOSING") << "\n";
            kM = true;
        }
        if(glfwGetKey(window,GLFW_KEY_M)==GLFW_RELEASE) kM = false;
    }

    {
        static bool k9=false;
        if(glfwGetKey(window,GLFW_KEY_9)==GLFW_PRESS&&!k9){
            activeViewport=(activeViewport+1)%5;
            const char* vn[]={"Full","Isometric","Top","Front","Inside"};
            std::cout<<"Viewport:"<<vn[activeViewport]<<"\n"; k9=true;
        }
        if(glfwGetKey(window,GLFW_KEY_9)==GLFW_RELEASE) k9=false;
    }

    {
        static bool kL = false;
        if(glfwGetKey(window,GLFW_KEY_L)==GLFW_PRESS && !kL){
            solarAnimPaused = !solarAnimPaused;
            std::cout<<"[Solar System] " << (solarAnimPaused ? "PAUSED" : "PLAYING") << "\n";
            kL = true;
        }
        if(glfwGetKey(window,GLFW_KEY_L)==GLFW_RELEASE) kL = false;
    }
}

void updateWashroomDoorAnim(){
    if(!wdoorAnimating) return;
    const float speed = 90.f / 0.55f;
    if(wdoorOpen){
        wdoorAngle += speed * deltaTime;
        if(wdoorAngle >= 90.f){ wdoorAngle = 90.f; wdoorAnimating = false; }
    } else {
        wdoorAngle -= speed * deltaTime;
        if(wdoorAngle <= 0.f){ wdoorAngle = 0.f; wdoorAnimating = false; }
    }
}

void updateGateAnim()
{
    if (!gateAnimating) return;
    const float smooth = 15.0f;         // higher = snappier (increased for visibility)
    gateAngle += (gateTarget - gateAngle) * smooth * deltaTime;
    if (std::abs(gateTarget - gateAngle) < 0.08f) {
        gateAngle     = gateTarget;
        gateAnimating = false;
    }
    // Debug: print gate angle changes
    static float lastPrintedAngle = -999.0f;
    if (std::abs(gateAngle - lastPrintedAngle) > 5.0f) {
        std::cout << "[Gate Angle] " << gateAngle << "°\n";
        lastPrintedAngle = gateAngle;
    }
}

void printControls(){
    std::cout<<"\n==============================================\n";
    std::cout<<"  3D CINEMA HALL  +  BIG POPCORN STALL\n";
    std::cout<<"==============================================\n";
    std::cout<<"CAMERA : W/S/A/D  E/Q up/dn  X/C pitch  Y/H yaw  Z/V roll\n";
    std::cout<<"LIGHTS : 1-Dir  2-Pt  3-Spot  5-Amb  6-Diff  7-Spec  8-Emissive\n";
    std::cout<<"GATES  : O  hall↔stall swing gate\n";
    std::cout<<"DOORS  : P  washroom door  |  4  washroom ceiling light\n";
    std::cout<<"VIEW   : 9 cycle (Full/Iso/Top/Front/Inside)   ESC quit\n";
    std::cout<<"SOLAR  : L pause/resume solar system animation\n";
    std::cout<<"\nRAW TEXTURE TOGGLES:\n";
    std::cout<<"  T  cinema SCREEN   F  cinema FLOOR   N  traffic CONE   U  cinema WALLS\n";
    std::cout<<"==============================================\n\n";
}

// ═════════════════════════════════════════════════════════════════════════════
//  MAIN
// ═════════════════════════════════════════════════════════════════════════════
int main(){
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR,3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR,3);
    glfwWindowHint(GLFW_OPENGL_PROFILE,GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window=glfwCreateWindow(SCR_WIDTH,SCR_HEIGHT,
        "3D Cinema Hall + Popcorn Stall + Washroom",NULL,NULL);
    if(!window){std::cout<<"GLFW failed\n"; glfwTerminate(); return -1;}
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window,framebuffer_size_callback);
    glfwGetFramebufferSize(window,&framebufferWidth,&framebufferHeight);
    if(!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)){
        std::cout<<"GLAD failed\n"; return -1;
    }
    glViewport(0,0,framebufferWidth,framebufferHeight);
    glEnable(GL_DEPTH_TEST);
    initCorridor();

    unsigned int shaderProgram=createShaderProgram("vertex_shader.glsl","fragment_shader.glsl");

    tex_brick   = loadTexture("photo/brick.jpg");
    tex_carpet  = loadTexture("photo/carpet.jpg");
    tex_ceiling = loadTexture("photo/ceiling.jpg");
    tex_screen  = loadTexture("photo/galaxy.jpg");
    tex_wood    = loadTexture("photo/wood.jpg");
    tex_green   = loadTexture("photo/green.jpg");
    tex_traffic = loadTexture("photo/traffic.png");
    tex_tile    = loadTexture("photo/tile.jpg");
    
    // Load planet textures
    tex_mercury = loadTexture("photo/mercury.jpg");
    tex_venus   = loadTexture("photo/venus.jpg");
    tex_earth   = loadTexture("photo/earth.jpg");
    tex_mars    = loadTexture("photo/mars.jpg");
    tex_jupiter = loadTexture("photo/jupiter.jpg");
    tex_saturn  = loadTexture("photo/saturn.jpg");
    tex_uranus  = loadTexture("photo/uranus.jpg");
    tex_neptune = loadTexture("photo/neptune.jpg");
    tex_sun     = loadTexture("photo/sun.jpg");
    
    // Set planet textures
    planets[0].texture = tex_mercury;
    planets[1].texture = tex_venus;
    planets[2].texture = tex_earth;
    planets[3].texture = tex_mars;
    planets[4].texture = tex_jupiter;
    planets[5].texture = tex_saturn;
    planets[6].texture = tex_uranus;
    planets[7].texture = tex_neptune;

    float cv[]={
        -0.5f,-0.5f,-0.5f, 0,0,-1,  0.5f,-0.5f,-0.5f, 0,0,-1,
         0.5f, 0.5f,-0.5f, 0,0,-1, -0.5f, 0.5f,-0.5f, 0,0,-1,
        -0.5f,-0.5f, 0.5f, 0,0,1,   0.5f,-0.5f, 0.5f, 0,0,1,
         0.5f, 0.5f, 0.5f, 0,0,1,  -0.5f, 0.5f, 0.5f, 0,0,1,
        -0.5f,-0.5f,-0.5f,-1,0,0,  -0.5f, 0.5f,-0.5f,-1,0,0,
        -0.5f, 0.5f, 0.5f,-1,0,0,  -0.5f,-0.5f, 0.5f,-1,0,0,
         0.5f,-0.5f,-0.5f, 1,0,0,   0.5f, 0.5f,-0.5f, 1,0,0,
         0.5f, 0.5f, 0.5f, 1,0,0,   0.5f,-0.5f, 0.5f, 1,0,0,
        -0.5f,-0.5f,-0.5f, 0,-1,0, -0.5f,-0.5f, 0.5f, 0,-1,0,
         0.5f,-0.5f, 0.5f, 0,-1,0,  0.5f,-0.5f,-0.5f, 0,-1,0,
        -0.5f, 0.5f,-0.5f, 0,1,0,  -0.5f, 0.5f, 0.5f, 0,1,0,
         0.5f, 0.5f, 0.5f, 0,1,0,   0.5f, 0.5f,-0.5f, 0,1,0
    };
    unsigned int ci[]={
        0,1,2,2,3,0,  4,5,6,6,7,4,
        8,9,10,10,11,8, 12,13,14,14,15,12,
        16,17,18,18,19,16, 20,21,22,22,23,20
    };
    unsigned int VBO,VAO,EBO;
    glGenVertexArrays(1,&VAO); glGenBuffers(1,&VBO); glGenBuffers(1,&EBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER,VBO);
    glBufferData(GL_ARRAY_BUFFER,sizeof(cv),cv,GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,sizeof(ci),ci,GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0);               glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);

    setupTexturedCube();
    generateSphere(1.f,36,18); setupSphereBuffers();
    generateCone(0.5f,1.5f,24); setupConeBuffers();
    generateCylinder(32);       setupCylinderBuffers();

    printControls();

    while(!glfwWindowShouldClose(window)){
        float cf=(float)glfwGetTime(); deltaTime=cf-lastFrame; lastFrame=cf;
        processInput(window);
        updateWashroomFan();
        updateWashroomDoorAnim();
        updateGateAnim();

        glm::vec3 front;
        front.x=cos(glm::radians(yaw))*cos(glm::radians(pitch));
        front.y=sin(glm::radians(pitch));
        front.z=sin(glm::radians(yaw))*cos(glm::radians(pitch));
        cameraFront=glm::normalize(front);

        glUseProgram(shaderProgram);
        glUniform1i(glGetUniformLocation(shaderProgram,"directionalOn"), directionalLightOn);
        glUniform1i(glGetUniformLocation(shaderProgram,"pointLightsOn"), pointLightsOn);
        glUniform1i(glGetUniformLocation(shaderProgram,"spotLightOn"),   spotLightOn);
        glUniform1i(glGetUniformLocation(shaderProgram,"ambientOn"),     ambientOn);
        glUniform1i(glGetUniformLocation(shaderProgram,"diffuseOn"),     diffuseOn);
        glUniform1i(glGetUniformLocation(shaderProgram,"specularOn"),    specularOn);
        glUniform1i(glGetUniformLocation(shaderProgram,"emissiveOn"),    emissiveOn);
        glUniform3f(glGetUniformLocation(shaderProgram,"emissiveColor"), 0.4f,0.6f,0.8f);

        // ── Directional: cool blue-white fill from above-front ────────────────
        glUniform3f(glGetUniformLocation(shaderProgram,"dirLightDir"),  -0.2f,-1.f,-0.3f);
        glUniform3f(glGetUniformLocation(shaderProgram,"dirLightColor"), 0.680f,0.651f,0.780f);

        // ── Point lights: warm golden-white (cinema ambience) ─────────────────
        glm::vec3 pp[4]={{-8.f,9.5f,-5.f},{8.f,9.5f,-5.f},{-8.f,9.5f,5.f},{8.f,9.5f,5.f}};
        glm::vec3 pc[4]={
            {0.980f,0.894f,0.702f},  // warm gold
            {0.980f,0.894f,0.702f},
            {0.910f,0.898f,0.820f},  // soft warm white
            {0.910f,0.898f,0.820f}
        };
        for(int i=0;i<4;i++){
            std::string n=std::to_string(i);
            glUniform3fv(glGetUniformLocation(shaderProgram,("pointLightPos["+n+"]").c_str()),  1,glm::value_ptr(pp[i]));
            glUniform3fv(glGetUniformLocation(shaderProgram,("pointLightColor["+n+"]").c_str()),1,glm::value_ptr(pc[i]));
        }

        // ── Spotlight: modern wall-mounted cylindrical spotlight ─────────────────
        glm::vec3 spotPos = getSpotlightPos();
        glm::vec3 spotDir = getSpotlightDir();
        glUniform3f(glGetUniformLocation(shaderProgram,"spotLightPos"),   spotPos.x, spotPos.y, spotPos.z);
        glUniform3f(glGetUniformLocation(shaderProgram,"spotLightDir"),   spotDir.x, spotDir.y, spotDir.z);
        glUniform3f(glGetUniformLocation(shaderProgram,"spotLightColor"), 1.0f, 0.94f, 0.80f);
        glUniform1f(glGetUniformLocation(shaderProgram,"spotCutOff"),     getSpotlightCutoff());
        // FIX 2: outer cone = 20°, giving a 5° soft penumbra ring
        glUniform1f(glGetUniformLocation(shaderProgram,"spotOuterCutOff"), cos(glm::radians(20.0f)));
        glUniform1f(glGetUniformLocation(shaderProgram,"spotConstant"),   1.0f);
        glUniform1f(glGetUniformLocation(shaderProgram,"spotLinear"),     0.09f);
        glUniform1f(glGetUniformLocation(shaderProgram,"spotQuadratic"),  0.032f);
        glUniform3fv(glGetUniformLocation(shaderProgram,"viewPos"),1,glm::value_ptr(cameraPos));

        // ── Clear to deep void (off-black with blue tint) ─────────────────────
        glm::mat4 view=glm::lookAt(cameraPos,cameraPos+cameraFront,cameraUp);
        view=glm::rotate(view,glm::radians(roll),glm::vec3(0,0,1));
        glm::mat4 projection=myProjection(glm::radians(60.f),
            (float)framebufferWidth/framebufferHeight,0.1f,120.f);

        glViewport(0,0,framebufferWidth,framebufferHeight);
        glClearColor(0.027f,0.024f,0.039f,1.f);  // deep midnight void
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);

        if(activeViewport==0){
            renderScene(VAO,VAO,shaderProgram,view,projection);
        } else {
            int hw=framebufferWidth/2, hh=framebufferHeight/2;
            glm::vec3 vpos[4]={{10,28,28},{-14,22,0},{0,18,0},{-14,4,10}};
            float vpitch[4]={-45.f,-70.f,-90.f,-8.f};
            float vyaw  [4]={-135.f,-180.f,-90.f,-180.f};
            for(int i=0;i<4;i++){
                int vx=(i%2)*hw, vy=(i/2==0)?hh:0;
                glViewport(vx,vy,hw,hh);
                glEnable(GL_SCISSOR_TEST); glScissor(vx,vy,hw,hh);
                glClearColor(i+1==activeViewport?0.047f:0.027f,
                             i+1==activeViewport?0.043f:0.024f,
                             i+1==activeViewport?0.071f:0.039f,1.f);
                glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
                glDisable(GL_SCISSOR_TEST);
                glm::vec3 vf;
                vf.x=cos(glm::radians(vyaw[i]))*cos(glm::radians(vpitch[i]));
                vf.y=sin(glm::radians(vpitch[i]));
                vf.z=sin(glm::radians(vyaw[i]))*cos(glm::radians(vpitch[i]));
                vf=glm::normalize(vf);
                glm::mat4 vpv=glm::lookAt(vpos[i],vpos[i]+vf,cameraUp);
                glm::mat4 vpp;
                if(i==0){ float o=22,a=(float)hw/hh; vpp=myOrthographic(-o*a,o*a,-o,o,0.1f,120.f); }
                else     { vpp=myProjection(glm::radians(75.f),(float)hw/hh,0.1f,120.f); }
                renderScene(VAO,VAO,shaderProgram,vpv,vpp);
            }
        }
        glfwSwapBuffers(window); glfwPollEvents();
    }

    glDeleteVertexArrays(1,&VAO);        glDeleteBuffers(1,&VBO);        glDeleteBuffers(1,&EBO);
    glDeleteVertexArrays(1,&texCubeVAO); glDeleteBuffers(1,&texCubeVBO); glDeleteBuffers(1,&texCubeEBO);
    glDeleteVertexArrays(1,&sphereVAO);  glDeleteBuffers(1,&sphereVBO);  glDeleteBuffers(1,&sphereEBO);
    glDeleteVertexArrays(1,&coneVAO);    glDeleteBuffers(1,&coneVBO);    glDeleteBuffers(1,&coneEBO);
    glDeleteVertexArrays(1,&cylVAO2);    glDeleteBuffers(1,&cylVBO2);
    glDeleteProgram(shaderProgram);
    glfwTerminate(); return 0;
}