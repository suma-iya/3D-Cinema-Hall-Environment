/*
 * washroom.cpp  –  Luxe Washroom
 *
 * Positioned directly behind the popcorn stall's back wall (ST_Z_MIN = -20).
 *   Centre : WASH_X = -29,  WASH_Z = -25
 *   Width  : 30  (−44 → −14, matching stall width)
 *   Depth  :  8  (−29 → −21, all behind the Z = −20 wall)
 *   Height :  4
 *
 * The existing washroom content is preserved; only the room-origin constants
 * are changed so everything lines up with the cinema coordinate system.
 *
 * drawCube() is provided by main.cpp via an extern forward-declaration.
 */

#include "washroom.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <vector>
#include <cmath>

// ─── Shader handle set by the public entry point ──────────────────────────────
static unsigned int wash_sh = 0;

// ─── Rotation / light state ───────────────────────────────────────────────────
static float washFanAngle = 0.0f;
static bool  washLightOn  = true;

// ─── Bezier surface VAOs ──────────────────────────────────────────────────────
static unsigned int toiletBowlVAO = 0; static int toiletBowlIdx = 0;
static unsigned int toiletTankVAO = 0; static int toiletTankIdx = 0;
static unsigned int sinkBasinVAO  = 0; static int sinkBasinIdx  = 0;
static unsigned int sinkPedVAO    = 0; static int sinkPedIdx    = 0;
static unsigned int bathtubVAO    = 0; static int bathtubIdx    = 0;
static unsigned int showerHdVAO   = 0; static int showerHdIdx   = 0;
static unsigned int faucetVAO     = 0; static int faucetIdx     = 0;
static bool washroomInitDone = false;

static std::vector<float>        bezVerts;
static std::vector<unsigned int> bezIdxs;

// ─── Room origin ──────────────────────────────────────────────────────────────
static const float WASH_X =  -29.0f;   // centre X  (−44 to −14)
static const float WASH_Z =  -25.0f;   // centre Z  (−29 to −21)
static const float WASH_W =   28.0f;   // total width
static const float WASH_D =    8.0f;   // total depth
static const float WASH_H =   10.0f;   // ceiling height (same as popcorn stall)

// ─── texCubeVAO forward-declaration (defined in main.cpp) ────────────────────
extern unsigned int texCubeVAO;

// ─── Low-level helpers ────────────────────────────────────────────────────────
static void setColor(glm::vec3 c){
    glUniform3fv(glGetUniformLocation(wash_sh,"objectColor"),1,glm::value_ptr(c));
}
static void setModel(glm::mat4 m){
    glUniformMatrix4fv(glGetUniformLocation(wash_sh,"model"),1,GL_FALSE,glm::value_ptr(m));
}
static void setEmissive(glm::vec3 e){
    // If your shader exposes an emissive uniform; silently skip if not.
    int loc = glGetUniformLocation(wash_sh,"emissiveColor");
    if(loc>=0) glUniform3fv(loc,1,glm::value_ptr(e));
}
static void noTexture(){
    glUniform1i(glGetUniformLocation(wash_sh,"useTexture"),0);
}
static void useTex(unsigned int tex, int mode){
    glUniform1i(glGetUniformLocation(wash_sh,"useTexture"),mode);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D,tex);
    glUniform1i(glGetUniformLocation(wash_sh,"texture1"),0);
}

static void washBox(float cx, float cy, float cz,
                    float sx, float sy, float sz,
                    glm::vec3 col,
                    unsigned int tex=0, float tile=1.f)
{
    glm::mat4 m = glm::translate(glm::mat4(1.f),{cx,cy,cz});
    m = glm::scale(m,{sx,sy,sz});
    setModel(m);
    setColor(col);
    if(tex){
        // Mode 2 (Phong+texture) with tiling passed via texture matrix uniform
        // (tile ignored here for simplicity – texture repeats via GL_REPEAT wrap)
        useTex(tex,2);
    } else {
        noTexture();
    }
    glBindVertexArray(texCubeVAO);
    glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
}

// ─── Bezier surface builder ────────────────────────────────────────────────────
static void buildBez(GLfloat* cp, int L, int nt, int ntheta,
                     unsigned int& outVAO, int& outIdxCount)
{
    const double pi = 3.14159265358979;
    bezVerts.clear(); bezIdxs.clear();

    int stride = ntheta+1;
    for(int i=0;i<=nt;++i){
        float t=(float)i/nt;
        double x=0,y=0;
        for(int k=0;k<=L;++k){
            long long ncr=1;
            for(int j=1;j<=k;++j) ncr=ncr*(L-k+j)/j;
            double b=pow(1.0-t,L-k)*pow(t,k)*ncr;
            x+=b*cp[k*3+0]; y+=b*cp[k*3+1];
        }
        float r=(float)x, yy=(float)y, li=(r>0.01f)?1.f/r:0.f;
        for(int j=0;j<=ntheta;++j){
            double theta=2.0*pi*j/ntheta;
            float xx=r*(float)cos(theta), zz=-r*(float)sin(theta);
            bezVerts.push_back(xx); bezVerts.push_back(yy); bezVerts.push_back(zz);
            bezVerts.push_back(xx*li); bezVerts.push_back(0.f); bezVerts.push_back(zz*li);
        }
    }
    for(int i=0;i<nt;++i)
        for(int j=0;j<ntheta;++j){
            int a=i*stride+j,b=a+1,c=a+stride,d=c+1;
            bezIdxs.push_back(a); bezIdxs.push_back(b); bezIdxs.push_back(c);
            bezIdxs.push_back(b); bezIdxs.push_back(d); bezIdxs.push_back(c);
        }
    unsigned int vbo,ebo;
    glGenVertexArrays(1,&outVAO); glGenBuffers(1,&vbo); glGenBuffers(1,&ebo);
    glBindVertexArray(outVAO);
    glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,bezVerts.size()*sizeof(float),bezVerts.data(),GL_STATIC_DRAW);
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)0); glEnableVertexAttribArray(0);
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,6*sizeof(float),(void*)(3*sizeof(float))); glEnableVertexAttribArray(1);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,bezIdxs.size()*sizeof(unsigned int),bezIdxs.data(),GL_STATIC_DRAW);
    outIdxCount=(int)bezIdxs.size();
    glBindVertexArray(0);
}

static void initBezier(){
    if(washroomInitDone) return;
    washroomInitDone=true;

    GLfloat toiletBowlCP[]={
        0.28f,0.00f,0.f, 0.30f,0.06f,0.f, 0.32f,0.18f,0.f,
        0.30f,0.32f,0.f, 0.24f,0.46f,0.f, 0.22f,0.60f,0.f,
        0.26f,0.74f,0.f, 0.30f,0.86f,0.f, 0.34f,0.95f,0.f, 0.36f,1.00f,0.f
    };
    buildBez(toiletBowlCP,9,32,32,toiletBowlVAO,toiletBowlIdx);

    GLfloat toiletTankCP[]={
        0.00f,0.00f,0.f, 0.28f,0.02f,0.f, 0.30f,0.12f,0.f,
        0.30f,0.50f,0.f, 0.30f,0.88f,0.f, 0.28f,0.98f,0.f, 0.00f,1.00f,0.f
    };
    buildBez(toiletTankCP,6,20,32,toiletTankVAO,toiletTankIdx);

    GLfloat sinkBasinCP[]={
        0.00f,0.00f,0.f, 0.14f,0.02f,0.f, 0.30f,0.08f,0.f, 0.42f,0.18f,0.f,
        0.48f,0.30f,0.f, 0.50f,0.42f,0.f, 0.52f,0.52f,0.f, 0.54f,0.58f,0.f, 0.55f,0.62f,0.f
    };
    buildBez(sinkBasinCP,8,28,40,sinkBasinVAO,sinkBasinIdx);

    GLfloat sinkPedCP[]={
        0.22f,0.00f,0.f, 0.22f,0.05f,0.f, 0.20f,0.12f,0.f, 0.18f,0.30f,0.f,
        0.16f,0.60f,0.f, 0.14f,0.80f,0.f, 0.15f,0.92f,0.f, 0.16f,1.00f,0.f
    };
    buildBez(sinkPedCP,7,20,32,sinkPedVAO,sinkPedIdx);

    GLfloat bathtubCP[]={
        0.00f,0.00f,0.f, 0.30f,0.02f,0.f, 0.55f,0.06f,0.f, 0.70f,0.14f,0.f,
        0.78f,0.26f,0.f, 0.80f,0.40f,0.f, 0.82f,0.56f,0.f, 0.80f,0.68f,0.f,
        0.78f,0.78f,0.f, 0.75f,0.84f,0.f, 0.72f,0.90f,0.f, 0.70f,0.94f,0.f, 0.68f,1.00f,0.f
    };
    buildBez(bathtubCP,12,36,48,bathtubVAO,bathtubIdx);

    GLfloat showerCP[]={
        0.00f,0.00f,0.f, 0.08f,0.01f,0.f, 0.16f,0.02f,0.f,
        0.22f,0.01f,0.f, 0.26f,-0.01f,0.f, 0.28f,-0.03f,0.f, 0.28f,-0.07f,0.f
    };
    buildBez(showerCP,6,14,36,showerHdVAO,showerHdIdx);

    GLfloat faucetCP[]={
        0.035f,0.00f,0.f, 0.036f,0.08f,0.f, 0.035f,0.22f,0.f,
        0.030f,0.40f,0.f, 0.025f,0.55f,0.f, 0.022f,0.65f,0.f
    };
    buildBez(faucetCP,5,12,16,faucetVAO,faucetIdx);
}

static void drawBez(unsigned int vao,int idxCount,glm::mat4 m,glm::vec3 col){
    if(!vao) return;
    glBindVertexArray(vao);
    setModel(m);
    setColor(col);
    noTexture();
    glDrawElements(GL_TRIANGLES,idxCount,GL_UNSIGNED_INT,0);
}

// ─── Lighting ──────────────────────────────────────────────────────────────────
static void washLighting(){
    // We push two point-light uniforms that override the main scene's once
    // the camera is inside the washroom.  If your shader only has a single
    // pointLight array, map to indices 2 and 3 so they don't clash with the
    // cinema hall's four ceiling spots (indices 0-1 used there).
    // Adjust uniform names to match your actual fragment shader.
    glm::vec3 amb = washLightOn
        ? glm::vec3(0.30f,0.29f,0.27f)
        : glm::vec3(0.04f,0.04f,0.05f);
    int ambLoc = glGetUniformLocation(wash_sh,"ambientStrength");
    if(ambLoc>=0) glUniform3fv(ambLoc,1,glm::value_ptr(amb));

    // Main ceiling panel
    {
        std::string pn = "pointLightPos[2]",   cn = "pointLightColor[2]";
        glm::vec3 lp(WASH_X, WASH_H-0.15f, WASH_Z);
        glm::vec3 lc = washLightOn ? glm::vec3(1.00f,0.96f,0.90f) : glm::vec3(0.f);
        int lpl=glGetUniformLocation(wash_sh,pn.c_str());
        int lcl=glGetUniformLocation(wash_sh,cn.c_str());
        if(lpl>=0) glUniform3fv(lpl,1,glm::value_ptr(lp));
        if(lcl>=0) glUniform3fv(lcl,1,glm::value_ptr(lc));
    }
    // Vanity strip above mirror
    {
        std::string pn = "pointLightPos[3]",   cn = "pointLightColor[3]";
        glm::vec3 lp(WASH_X+6.f, 3.5f, WASH_Z-3.85f);
        glm::vec3 lc = washLightOn ? glm::vec3(0.95f,0.97f,1.00f) : glm::vec3(0.f);
        int lpl=glGetUniformLocation(wash_sh,pn.c_str());
        int lcl=glGetUniformLocation(wash_sh,cn.c_str());
        if(lpl>=0) glUniform3fv(lpl,1,glm::value_ptr(lp));
        if(lcl>=0) glUniform3fv(lcl,1,glm::value_ptr(lc));
    }
}

// ═════════════════════════════════════════════════════════════════════════════
//  ROOM SHELL
// ═════════════════════════════════════════════════════════════════════════════
static void drawShell(){
    const float wx=WASH_X, wz=WASH_Z;
    const float hw=WASH_W*0.5f, hd=WASH_D*0.5f;

    const glm::vec3 floorCol(0.82f,0.80f,0.78f);
    const glm::vec3 wallCol (0.93f,0.92f,0.90f);
    const glm::vec3 ceilCol (0.96f,0.96f,0.95f);
    const glm::vec3 groutCol(0.55f,0.54f,0.52f);
    const glm::vec3 wainCol (0.88f,0.87f,0.85f);
    const glm::vec3 accentCol(0.40f,0.62f,0.72f);

    // Floor
    washBox(wx,0.f,wz, WASH_W,0.10f,WASH_D, floorCol, 0);
    // Ceiling
    washBox(wx,WASH_H,wz, WASH_W,0.10f,WASH_D, ceilCol, 0);

    // Walls (−X, +X, −Z, +Z)
    // Back wall (Z = WASH_Z - hd = −29) stays solid; front wall is the stall back
    // wall at Z = −20 (= WASH_Z + hd) but we don't redraw it to avoid z-fighting.
    // Left and right side walls removed to open up the space
    // washBox(wx-hw, 2.f, wz, 0.12f,WASH_H,WASH_D, wallCol, texConcrete);
    // washBox(wx+hw, 2.f, wz, 0.12f,WASH_H,WASH_D, wallCol, texConcrete);
    washBox(wx, 2.f, wz-hd, WASH_W,WASH_H,0.12f, wallCol, 0);  // no texture
    // Front wall (Z = −20) omitted — door opening is there.
    // We add partial walls on each side of the door opening:
    // Door opening: X ∈ [−31.5, −28.5] (3 units wide).  Left fill: X ∈ [−44, −31.5]. Right fill: X ∈ [−28.5, −14].
    float lFillW = (-31.5f) - (-44.f);           // 12.5
    float rFillW = (-14.f) - (-28.5f);           // 14.5
    washBox(-44.f + lFillW*0.5f, 2.f, WASH_Z+hd, lFillW,WASH_H,0.12f, wallCol, 0);  // no texture
    washBox(-28.5f + rFillW*0.5f, 2.f, WASH_Z+hd, rFillW,WASH_H,0.12f, wallCol, 0);  // no texture
    // Fill above door opening (door height = 4.67, total height = WASH_H)
    float doorH = 4.67f;
    float aboveH = WASH_H - doorH;
    washBox(-30.f, doorH + aboveH*0.5f, WASH_Z+hd, 3.0f,aboveH,0.12f, wallCol, 0);  // no texture

    // Wainscoting
    const float wainH=1.10f;
    washBox(wx-hw+0.06f,wainH*0.5f,wz, 0.06f,wainH,WASH_D-0.02f, wainCol, 0);
    washBox(wx+hw-0.06f,wainH*0.5f,wz, 0.06f,wainH,WASH_D-0.02f, wainCol, 0);
    washBox(wx,wainH*0.5f,wz-hd+0.06f, WASH_W,wainH,0.06f, wainCol, 0);

    // Dado cap rail
    washBox(wx-hw+0.06f,wainH,wz, 0.04f,0.06f,WASH_D, accentCol);
    washBox(wx+hw-0.06f,wainH,wz, 0.04f,0.06f,WASH_D, accentCol);
    washBox(wx,wainH,wz-hd+0.06f, WASH_W,0.06f,0.04f, accentCol);

    // Floor grout grid
    const float ts=0.60f, gth=0.012f, gr=0.006f;
    for(float z=wz-hd+ts; z<wz+hd; z+=ts)
        washBox(wx,gr,z, WASH_W-0.02f,gth*0.8f,gth, groutCol);
    for(float x=wx-hw+ts; x<wx+hw; x+=ts)
        washBox(x,gr,wz, gth,gth*0.8f,WASH_D-0.02f, groutCol);

    // Skirting
    const glm::vec3 sk(0.75f,0.74f,0.72f);
    washBox(wx-hw+0.06f,0.075f,wz, 0.04f,0.15f,WASH_D, sk);
    washBox(wx+hw-0.06f,0.075f,wz, 0.04f,0.15f,WASH_D, sk);
    washBox(wx,0.075f,wz-hd+0.06f, WASH_W,0.15f,0.04f, sk);
}

// ═════════════════════════════════════════════════════════════════════════════
//  TOILET  (far-left corner)
// ═════════════════════════════════════════════════════════════════════════════
static void drawToilet(){
    initBezier();
    const float tx = WASH_X - 10.f;
    const float tz = WASH_Z - 2.8f;
    const glm::vec3 porc(0.96f,0.95f,0.93f);

    { glm::mat4 m=glm::translate(glm::mat4(1.f),{tx,0.36f,tz});
      m=glm::scale(m,{0.72f,0.60f,0.72f});
      drawBez(toiletBowlVAO,toiletBowlIdx,m,porc); }
    washBox(tx,0.74f,tz, 0.76f,0.04f,0.82f, {0.88f,0.87f,0.84f});
    washBox(tx,0.80f,tz, 0.74f,0.03f,0.78f, {0.95f,0.94f,0.92f});
    { glm::mat4 m=glm::translate(glm::mat4(1.f),{tx,0.80f,tz-0.42f});
      m=glm::scale(m,{0.72f,0.58f,0.36f});
      drawBez(toiletTankVAO,toiletTankIdx,m,porc); }
    washBox(tx,1.20f,tz-0.42f, 0.72f,0.035f,0.38f, {0.94f,0.94f,0.92f});
    washBox(tx,1.24f,tz-0.42f, 0.12f,0.025f,0.12f, {0.80f,0.80f,0.80f});
    washBox(tx,0.18f,tz, 0.55f,0.36f,0.55f, porc);
    washBox(tx,0.95f,tz-0.28f, 0.04f,0.18f,0.04f, {0.78f,0.78f,0.76f});
}

// ═════════════════════════════════════════════════════════════════════════════
//  SINK
// ═════════════════════════════════════════════════════════════════════════════
static void drawSink(){
    initBezier();
    const float sx = WASH_X + 6.f;
    const float sz = WASH_Z - 2.8f;
    const glm::vec3 porc(0.96f,0.95f,0.93f);
    const glm::vec3 chrome(0.82f,0.82f,0.80f);

    { glm::mat4 m=glm::translate(glm::mat4(1.f),{sx,0.f,sz});
      m=glm::scale(m,{0.80f,0.84f,0.80f});
      drawBez(sinkPedVAO,sinkPedIdx,m,porc); }
    { glm::mat4 m=glm::translate(glm::mat4(1.f),{sx,0.84f,sz});
      m=glm::scale(m,{1.10f,0.38f,1.10f});
      drawBez(sinkBasinVAO,sinkBasinIdx,m,porc); }
    washBox(sx,1.24f,sz, 1.25f,0.04f,1.25f, {0.92f,0.91f,0.89f});
    washBox(sx,1.22f,sz, 1.80f,0.06f,1.80f, {0.90f,0.88f,0.86f}, texTile);
    { glm::mat4 m=glm::translate(glm::mat4(1.f),{sx,1.28f,sz-0.36f});
      drawBez(faucetVAO,faucetIdx,m,chrome); }
    washBox(sx,1.55f,sz-0.20f, 0.06f,0.06f,0.36f, chrome);
    washBox(sx,1.44f,sz+0.02f, 0.06f,0.22f,0.06f, chrome);
    washBox(sx-0.28f,1.32f,sz-0.38f, 0.16f,0.06f,0.06f, chrome);
    washBox(sx+0.28f,1.32f,sz-0.38f, 0.16f,0.06f,0.06f, chrome);
    washBox(sx,0.86f,sz, 0.06f,0.03f,0.06f, {0.50f,0.50f,0.48f});
}

// ═════════════════════════════════════════════════════════════════════════════
//  BATHTUB
// ═════════════════════════════════════════════════════════════════════════════
static void drawBathtub(){
    initBezier();
    const float bx = WASH_X - 3.f;
    const float bz = WASH_Z + 1.5f;
    const glm::vec3 tub(0.95f,0.94f,0.92f);
    const glm::vec3 water(0.62f,0.78f,0.88f);
    const glm::vec3 chrome(0.80f,0.80f,0.78f);

    { glm::mat4 m=glm::translate(glm::mat4(1.f),{bx,0.f,bz});
      m=glm::scale(m,{2.40f,0.70f,1.20f});
      drawBez(bathtubVAO,bathtubIdx,m,tub); }
    washBox(bx,0.65f,bz, 3.20f,0.03f,1.80f, water);
    for(float fx:{bx-1.6f,bx+1.6f})
        for(float fz:{bz-0.85f,bz+0.85f}){
            washBox(fx,0.f,fz, 0.16f,0.10f,0.16f, chrome);
            washBox(fx,0.1f,fz, 0.12f,0.08f,0.12f, {0.60f,0.58f,0.55f});
        }
    washBox(bx+1.55f,0.48f,bz, 0.04f,0.20f,0.20f, tub);
    washBox(bx+1.55f,0.52f,bz, 0.06f,0.04f,0.06f, chrome);
    washBox(bx+1.20f,0.74f,bz-0.10f, 0.06f,0.30f,0.06f, chrome);
    washBox(bx+1.20f,1.00f,bz-0.10f, 0.06f,0.06f,0.40f, chrome);
    washBox(bx+1.20f,0.85f,bz+0.28f, 0.06f,0.28f,0.06f, chrome);
    washBox(bx+1.20f,0.82f,bz-0.20f, 0.20f,0.05f,0.05f, chrome);
    washBox(bx+1.20f,0.82f,bz+0.00f, 0.20f,0.05f,0.05f, chrome);
}

// ═════════════════════════════════════════════════════════════════════════════
//  SHOWER CUBICLE
// ═════════════════════════════════════════════════════════════════════════════
static void drawShower(){
    initBezier();
    const float shx = WASH_X + 10.f;
    const float shz = WASH_Z + 1.5f;
    const glm::vec3 glass(0.80f,0.88f,0.92f);
    const glm::vec3 chrome(0.78f,0.78f,0.76f);
    const glm::vec3 tile(0.86f,0.85f,0.82f);

    washBox(shx,0.07f,shz, 2.40f,0.14f,2.40f, {0.82f,0.80f,0.78f}, texTile);
    washBox(shx,0.15f,shz, 0.18f,0.03f,0.18f, {0.45f,0.45f,0.43f});
    for(float d=-0.06f;d<=0.07f;d+=0.04f)
        washBox(shx+d,0.17f,shz, 0.02f,0.015f,0.16f, {0.35f,0.35f,0.33f});
    washBox(shx-1.2f,1.2f,shz, 0.04f,2.4f,2.40f, glass);
    washBox(shx-1.2f,1.2f,shz, 0.06f,2.4f,0.04f, chrome);
    washBox(shx,1.2f,shz-1.2f, 2.40f,2.4f,0.04f, glass);
    washBox(shx-1.2f,2.4f,shz-1.2f, 2.40f,0.06f,2.40f, chrome);
    washBox(shx-1.2f,1.2f,shz-1.2f, 0.06f,2.4f,0.06f, chrome);
    washBox(shx-0.8f,1.4f,shz-1.22f, 0.06f,0.8f,0.06f, chrome);
    { glm::mat4 m=glm::translate(glm::mat4(1.f),{shx-0.8f,2.50f,shz});
      m=glm::rotate(m,glm::radians(90.f),{1.f,0.f,0.f});
      drawBez(showerHdVAO,showerHdIdx,m,chrome); }
    washBox(shx-0.8f,2.62f,shz-0.55f, 0.06f,0.06f,1.00f, chrome);
    washBox(shx-0.8f,2.62f,shz-1.0f, 0.10f,0.16f,0.10f, chrome);
    washBox(shx-1.18f,1.5f,shz, 0.03f,3.0f,2.38f, tile, texTile);
    washBox(shx,1.5f,shz+1.18f, 2.38f,3.0f,0.03f, tile, texTile);
}

// ═════════════════════════════════════════════════════════════════════════════
//  MIRROR
// ═════════════════════════════════════════════════════════════════════════════
static void drawMirror(){
    const float mx = WASH_X + 6.f;
    const float mz = WASH_Z - 3.84f;
    const glm::vec3 frame(0.72f,0.70f,0.68f);
    const glm::vec3 glass(0.78f,0.84f,0.88f);
    const glm::vec3 led  (1.00f,0.99f,0.95f);

    washBox(mx,2.80f,mz+0.05f, 2.20f,1.90f,0.04f, glass);
    washBox(mx,2.80f,mz, 2.40f,2.10f,0.08f, frame);
    washBox(mx,3.86f,mz+0.04f, 2.40f,0.12f,0.12f, frame);
    washBox(mx,1.74f,mz+0.04f, 2.40f,0.12f,0.12f, frame);
    washBox(mx-1.2f,2.80f,mz+0.04f, 0.12f,2.10f,0.12f, frame);
    washBox(mx+1.2f,2.80f,mz+0.04f, 0.12f,2.10f,0.12f, frame);
    if(washLightOn) setEmissive(led);
    washBox(mx,3.95f,mz+0.04f, 2.00f,0.08f,0.06f, led);
    setEmissive({0,0,0});
    washBox(mx,1.68f,mz+0.10f, 2.30f,0.06f,0.18f, frame);
    washBox(mx-0.6f,1.76f,mz+0.10f, 0.12f,0.22f,0.12f, {0.85f,0.90f,0.85f});
    washBox(mx+0.1f,1.76f,mz+0.10f, 0.09f,0.18f,0.09f, {0.90f,0.85f,0.82f});
    washBox(mx+0.6f,1.76f,mz+0.10f, 0.14f,0.14f,0.14f, {0.82f,0.86f,0.90f});
}

// ═════════════════════════════════════════════════════════════════════════════
//  TOWEL RACK
// ═════════════════════════════════════════════════════════════════════════════
static void drawTowelRack(){
    const float rx = WASH_X - 12.f;
    const float rz = WASH_Z + 0.5f;
    const glm::vec3 metal(0.72f,0.72f,0.70f);
    const glm::vec3 t1(0.94f,0.88f,0.80f), t2(0.75f,0.82f,0.88f);

    float rails[]={1.30f,1.60f,1.90f,2.20f,2.50f};
    for(float rh:rails) washBox(rx+0.04f,rh,rz, 0.04f,0.04f,1.20f, metal);
    washBox(rx+0.04f,1.90f,rz-0.55f, 0.04f,1.24f,0.04f, metal);
    washBox(rx+0.04f,1.90f,rz+0.55f, 0.04f,1.24f,0.04f, metal);
    washBox(rx+0.02f,1.28f,rz-0.55f, 0.06f,0.08f,0.14f, metal);
    washBox(rx+0.02f,1.28f,rz+0.55f, 0.06f,0.08f,0.14f, metal);
    washBox(rx+0.02f,2.52f,rz-0.55f, 0.06f,0.08f,0.14f, metal);
    washBox(rx+0.02f,2.52f,rz+0.55f, 0.06f,0.08f,0.14f, metal);
    washBox(rx+0.05f,1.95f,rz-0.10f, 0.06f,0.55f,0.90f, t1);
    washBox(rx+0.05f,1.70f,rz+0.20f, 0.06f,0.45f,0.70f, t2);
}

// ═════════════════════════════════════════════════════════════════════════════
//  CEILING LIGHT
// ═════════════════════════════════════════════════════════════════════════════
static void drawLightFixture(){
    const glm::vec3 ledW(0.95f,0.96f,0.98f);
    const glm::vec3 frame(0.70f,0.70f,0.68f);
    washBox(WASH_X,WASH_H-0.02f,WASH_Z, 1.80f,0.04f,1.80f, frame);
    if(washLightOn) setEmissive(ledW);
    washBox(WASH_X,WASH_H-0.05f,WASH_Z, 1.70f,0.03f,1.70f, ledW);
    setEmissive({0,0,0});
}

// ═════════════════════════════════════════════════════════════════════════════
//  ACCESSORIES
// ═════════════════════════════════════════════════════════════════════════════
static void drawAccessories(){
    const glm::vec3 chrom(0.76f,0.76f,0.74f);
    const glm::vec3 plas (0.86f,0.86f,0.84f);
    const glm::vec3 soap (0.90f,0.94f,0.90f);
    const float ax=WASH_X, az=WASH_Z;

    // Toilet roll
    washBox(ax-12.f,1.10f,az-2.4f, 0.04f,0.04f,0.40f, chrom);
    washBox(ax-12.f,1.10f,az-2.3f, 0.14f,0.22f,0.24f, {0.95f,0.94f,0.92f});
    // Soap dispenser
    washBox(ax+4.5f,1.34f,az-2.8f, 0.16f,0.30f,0.16f, soap);
    washBox(ax+4.5f,1.50f,az-2.8f, 0.06f,0.14f,0.06f, chrom);
    // Toothbrush holder
    washBox(ax+8.f,1.34f,az-2.5f, 0.22f,0.28f,0.22f, plas);
    washBox(ax+7.94f,1.56f,az-2.5f, 0.04f,0.36f,0.04f, {0.85f,0.42f,0.42f});
    washBox(ax+8.06f,1.56f,az-2.5f, 0.04f,0.36f,0.04f, {0.42f,0.55f,0.85f});
    // Bath mat
    washBox(ax+6.f,0.06f,az-1.8f, 1.20f,0.04f,0.60f, {0.40f,0.55f,0.52f});
    // Waste bin
    washBox(ax+9.f,0.28f,az-1.8f, 0.34f,0.56f,0.34f, plas);
    washBox(ax+9.f,0.56f,az-1.8f, 0.32f,0.04f,0.32f, chrom);
    // Corner plant
    washBox(ax-11.f,0.30f,az+3.4f, 0.36f,0.60f,0.36f, {0.55f,0.42f,0.32f});
    washBox(ax-11.f,0.80f,az+3.4f, 0.14f,0.04f,0.14f, {0.35f,0.28f,0.20f});
    washBox(ax-11.f,0.90f,az+3.4f, 0.40f,0.30f,0.40f, {0.30f,0.55f,0.30f});
    washBox(ax-11.f,1.06f,az+3.3f, 0.28f,0.28f,0.28f, {0.28f,0.58f,0.28f});
}

// ═════════════════════════════════════════════════════════════════════════════
//  PUBLIC API
// ═════════════════════════════════════════════════════════════════════════════
void drawWashroom(unsigned int sh){
    wash_sh = sh;
    washLighting();
    drawShell();
    drawToilet();
    drawSink();
    // Bathtub and shower removed per request
    // drawBathtub();
    // drawShower();
    drawMirror();
    drawTowelRack();
    drawLightFixture();
    drawAccessories();
}

void updateWashroomFan(){
    washFanAngle += 1.5f;
    if(washFanAngle >= 360.f) washFanAngle -= 360.f;
}

void toggleWashroomLight(){
    washLightOn = !washLightOn;
}