/*
 * washroom_door.cpp
 *
 * Adds a code-locked door at the back wall of the popcorn stall (ST_Z_MIN = -20)
 * leading into the washroom.
 *
 * Layout:
 *   Door opening   : X = [-37, -33],  Z = -20,  height = 0..3.6
 *   Door hinge     : X = -37
 *   Keypad panel   : X = -32.5,  Y = 1.8,  Z = -19.7   (right side of frame)
 *   Washroom room  : X = [-44, -14],  Z = [-30, -20]    (behind back wall)
 *
 * Code entry:
 *   • Player walks near keypad (Z < -17, |X+35| < 4) → keypadActive = true
 *   • Number keys 0-9 type digits  |  Backspace deletes  |  Enter submits
 *   • Correct code "1947" → door swings open (90° over 1.2 s)
 *   • Wrong code → 1.5 s red flash on keypad, buffer cleared
 *
 * Rendering:
 *   drawWashroomDoor()  – call inside your scene render
 *   drawWashroomRoom()  – call after door (renders washroom geometry)
 *   drawKeypadOverlay() – call AFTER gluseProgram / before glfwSwapBuffers
 *                         (uses immediate-mode-style OpenGL quads via a
 *                          simple 2-D orthographic shader baked inline)
 */

#include "washroom_door.h"
#include "washroom.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <iostream>
#include <string>
#include <cstring>
#include <cmath>

// ─── Global state ─────────────────────────────────────────────────────────────
bool   g_washroomUnlocked  = false;
bool   g_washroomDoorOpen  = false;
float  g_doorSwingAngle    = 0.f;    // degrees, 0 = closed, 90 = open
std::string g_keypadInput  = "";
bool   g_keypadActive      = false;
bool   g_keypadWrong       = false;
float  g_wrongTimer        = 0.f;

// ─── Door geometry constants ───────────────────────────────────────────────────
static const float DOOR_X_LO  = -37.f;
static const float DOOR_X_HI  = -33.f;
static const float DOOR_Z     = -20.f;
static const float DOOR_H     = 3.60f;
static const float DOOR_THICK = 0.14f;

// ─── 2-D overlay shader (compiled once) ───────────────────────────────────────
static unsigned int s_overlayShader = 0;
static unsigned int s_overlayVAO    = 0;
static unsigned int s_overlayVBO    = 0;

static const char* OV_VERT = R"(
#version 330 core
layout(location=0) in vec2 pos;
uniform mat4 uOrtho;
uniform vec2 uOffset;
uniform vec2 uSize;
void main(){
    vec2 p = uOffset + pos * uSize;
    gl_Position = uOrtho * vec4(p, 0.0, 1.0);
}
)";

static const char* OV_FRAG = R"(
#version 330 core
out vec4 fragColor;
uniform vec4 uColor;
void main(){ fragColor = uColor; }
)";

static unsigned int compileOvShader(const char* src, GLenum type){
    unsigned int s = glCreateShader(type);
    glShaderSource(s, 1, &src, NULL);
    glCompileShader(s);
    int ok; glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
    if(!ok){ char log[512]; glGetShaderInfoLog(s,512,NULL,log); std::cout<<log<<"\n"; }
    return s;
}

static void initOverlayShader(){
    if(s_overlayShader) return;
    unsigned int v = compileOvShader(OV_VERT, GL_VERTEX_SHADER);
    unsigned int f = compileOvShader(OV_FRAG, GL_FRAGMENT_SHADER);
    s_overlayShader = glCreateProgram();
    glAttachShader(s_overlayShader, v);
    glAttachShader(s_overlayShader, f);
    glLinkProgram(s_overlayShader);
    glDeleteShader(v); glDeleteShader(f);

    // Unit quad
    float quad[] = { 0,0, 1,0, 1,1,  0,0, 1,1, 0,1 };
    glGenVertexArrays(1, &s_overlayVAO);
    glGenBuffers(1, &s_overlayVBO);
    glBindVertexArray(s_overlayVAO);
    glBindBuffer(GL_ARRAY_BUFFER, s_overlayVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glBindVertexArray(0);
}

// Draw a filled rectangle in screen pixels using the overlay shader
// (ortho already set)
static void ovRect(float x, float y, float w, float h, float r, float g, float b, float a){
    glUniform2f(glGetUniformLocation(s_overlayShader,"uOffset"), x, y);
    glUniform2f(glGetUniformLocation(s_overlayShader,"uSize"),   w, h);
    glUniform4f(glGetUniformLocation(s_overlayShader,"uColor"),  r, g, b, a);
    glBindVertexArray(s_overlayVAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

// ─── Scene draw helpers (reuse the same pattern as main.cpp) ──────────────────
// We keep a local pointer to the active shader program set by drawWashroomDoor.
static unsigned int s_sh = 0;

static void setModel3(glm::mat4 m){
    glUniformMatrix4fv(glGetUniformLocation(s_sh,"model"),1,GL_FALSE,glm::value_ptr(m));
}
static void setColor3(glm::vec3 c){
    glUniform3fv(glGetUniformLocation(s_sh,"objectColor"),1,glm::value_ptr(c));
}
static void noTex3(){
    glUniform1i(glGetUniformLocation(s_sh,"useTexture"),0);
}

// texCubeVAO is declared in main.cpp – forward-declare it here
extern unsigned int texCubeVAO;

static void box3(glm::mat4 view, glm::mat4 proj,
                 float cx,float cy,float cz,
                 float sx,float sy,float sz,
                 glm::vec3 col,
                 float rotY=0.f, glm::vec3 pivot={0,0,0})
{
    glm::mat4 m(1.f);
    // Pivot-based rotation for the door leaf
    if(rotY != 0.f){
        m = glm::translate(m, pivot);
        m = glm::rotate(m, glm::radians(rotY), {0,1,0});
        m = glm::translate(m, -pivot);
    }
    m = glm::translate(m, {cx,cy,cz});
    m = glm::scale(m, {sx,sy,sz});
    setModel3(m);
    glUniformMatrix4fv(glGetUniformLocation(s_sh,"view"),      1,GL_FALSE,glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(s_sh,"projection"),1,GL_FALSE,glm::value_ptr(proj));
    setColor3(col);
    noTex3();
    glBindVertexArray(texCubeVAO);
    glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
}

// ─── Update ───────────────────────────────────────────────────────────────────
void updateWashroomDoor(float dt){
    if(g_keypadWrong){
        g_wrongTimer -= dt;
        if(g_wrongTimer <= 0.f){ g_keypadWrong = false; g_wrongTimer = 0.f; }
    }
    if(g_washroomUnlocked && g_doorSwingAngle < 90.f){
        g_doorSwingAngle += 75.f * dt;   // 1.2 s to open
        if(g_doorSwingAngle > 90.f) g_doorSwingAngle = 90.f;
        if(g_doorSwingAngle >= 90.f) g_washroomDoorOpen = true;
    }
}

// ─── Keypad input ─────────────────────────────────────────────────────────────
void washroomKeypadInput(int key, int action){
    if(!g_keypadActive || action != GLFW_PRESS) return;

    if(key == GLFW_KEY_BACKSPACE){
        if(!g_keypadInput.empty()) g_keypadInput.pop_back();
        return;
    }
    if(key == GLFW_KEY_ENTER || key == GLFW_KEY_KP_ENTER){
        if(g_keypadInput == WASHROOM_CODE){
            std::cout << "[WASHROOM] Code correct — door unlocking!\n";
            g_washroomUnlocked = true;
            g_keypadActive     = false;
        } else {
            std::cout << "[WASHROOM] Wrong code. Try again.\n";
            g_keypadWrong  = true;
            g_wrongTimer   = 1.5f;
            g_keypadInput  = "";
        }
        return;
    }
    // Digit keys (0-9 on main row and numpad)
    int digit = -1;
    if(key >= GLFW_KEY_0 && key <= GLFW_KEY_9)    digit = key - GLFW_KEY_0;
    if(key >= GLFW_KEY_KP_0 && key <= GLFW_KEY_KP_9) digit = key - GLFW_KEY_KP_0;
    if(digit >= 0 && (int)g_keypadInput.size() < 6){
        g_keypadInput += (char)('0' + digit);
    }
}

// ─── Proximity check (call from processInput in main.cpp) ─────────────────────
// Pass cameraPos each frame; sets g_keypadActive automatically.
void checkKeypadProximity(glm::vec3 camPos){
    if(g_washroomUnlocked) return;   // already open, no need
    float dx = camPos.x - (-35.f);
    float dz = camPos.z - DOOR_Z;
    bool near = (fabsf(dx) < 5.f && dz > -5.f && dz < 2.f);
    if(near && !g_keypadActive){
        g_keypadActive = true;
        std::cout << "[WASHROOM] Keypad active — enter code (number keys + Enter). Code hint: 4 digits.\n";
    } else if(!near){
        g_keypadActive = false;
    }
}

// ─── Draw door in 3-D scene ────────────────────────────────────────────────────
void drawWashroomDoor(unsigned int sp, glm::mat4 view, glm::mat4 proj){
    s_sh = sp;

    const glm::vec3 frameCol  {0.28f, 0.20f, 0.10f};
    const glm::vec3 doorCol   {0.18f, 0.13f, 0.07f};
    const glm::vec3 glassCol  {0.55f, 0.72f, 0.82f};
    const glm::vec3 metalCol  {0.60f, 0.60f, 0.62f};
    const glm::vec3 keypadBody{0.12f, 0.14f, 0.16f};   // dark anthracite
    const glm::vec3 keypadScr {0.10f, 0.58f, 0.80f};   // blue LED display
    const glm::vec3 keypadBtn {0.22f, 0.22f, 0.24f};   // button faces
    const glm::vec3 keypadRed {0.85f, 0.10f, 0.10f};
    const glm::vec3 keypadGrn {0.12f, 0.80f, 0.22f};

    float doorMidX = (DOOR_X_LO + DOOR_X_HI) * 0.5f;
    float doorW    = DOOR_X_HI - DOOR_X_LO;   // 4.0

    // ── Door frame ─────────────────────────────────────────────────────────────
    // Top rail
    box3(view,proj, doorMidX, DOOR_H + 0.13f, DOOR_Z,
         doorW + 0.4f, 0.26f, 0.26f, frameCol);
    // Left post
    box3(view,proj, DOOR_X_LO - 0.13f, DOOR_H * 0.5f, DOOR_Z,
         0.26f, DOOR_H, 0.26f, frameCol);
    // Right post
    box3(view,proj, DOOR_X_HI + 0.13f, DOOR_H * 0.5f, DOOR_Z,
         0.26f, DOOR_H, 0.26f, frameCol);

    // ── Wall fill above door to ceiling (ST_H = 10) ───────────────────────────
    float aboveH = 10.f - (DOOR_H + 0.26f);
    box3(view,proj, doorMidX, DOOR_H + 0.26f + aboveH*0.5f, DOOR_Z,
         doorW + 0.5f, aboveH, 0.22f, {0.92f, 0.90f, 0.86f});

    // ── Wooden Door Leaf (FULL SOLID WOOD) ────────────────────────────────────
    {
        float sw   = g_doorSwingAngle;   // 0..90
        float halfW = doorW * 0.5f;
        glm::vec3 pivot = {DOOR_X_LO, 0, DOOR_Z};

        // ── Main wooden slab ───────────────────────────────────────────────────
        glm::mat4 m(1.f);
        m = glm::translate(m, pivot);
        m = glm::rotate(m, glm::radians(-sw), {0,1,0});
        m = glm::translate(m, -pivot);
        m = glm::translate(m, {DOOR_X_LO + halfW, DOOR_H * 0.5f, DOOR_Z});
        m = glm::scale(m, {doorW - 0.05f, DOOR_H, DOOR_THICK});
        setModel3(m);
        glUniformMatrix4fv(glGetUniformLocation(s_sh,"view"),1,GL_FALSE,glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(s_sh,"projection"),1,GL_FALSE,glm::value_ptr(proj));

        // Rich dark wood color (cinema style)
        setColor3({0.25f, 0.14f, 0.06f});
        noTex3();

        glBindVertexArray(texCubeVAO);
        glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);

        // ── Decorative horizontal planks (wood grain detail) ────────────────────
        for(int i=0;i<4;i++){
            float y = (i+1) * (DOOR_H / 5.0f);

            glm::mat4 p(1.f);
            p = glm::translate(p, pivot);
            p = glm::rotate(p, glm::radians(-sw), {0,1,0});
            p = glm::translate(p, -pivot);
            p = glm::translate(p, {DOOR_X_LO + halfW, y, DOOR_Z + 0.01f});
            p = glm::scale(p, {doorW*0.85f, 0.05f, DOOR_THICK*0.3f});

            setModel3(p);
            setColor3({0.18f, 0.10f, 0.04f});
            glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
        }

        // ── Push plate (cinema style stainless steel) ──────────────────────────
        glm::mat4 plate(1.f);
        plate = glm::translate(plate, pivot);
        plate = glm::rotate(plate, glm::radians(-sw), {0,1,0});
        plate = glm::translate(plate, -pivot);
        plate = glm::translate(plate, {DOOR_X_HI - 0.4f, DOOR_H*0.5f, DOOR_Z - DOOR_THICK*0.6f});
        plate = glm::scale(plate, {0.25f, 0.4f, 0.02f});

        setModel3(plate);
        setColor3({0.65f, 0.65f, 0.68f});
        glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);

        // ── Handle (simple bar) ────────────────────────────────────────────────
        glm::mat4 h(1.f);
        h = glm::translate(h, pivot);
        h = glm::rotate(h, glm::radians(-sw), {0,1,0});
        h = glm::translate(h, -pivot);
        h = glm::translate(h, {DOOR_X_HI - 0.35f, DOOR_H*0.45f, DOOR_Z - DOOR_THICK});
        h = glm::scale(h, {0.08f, 0.35f, 0.08f});

        setModel3(h);
        setColor3({0.75f, 0.75f, 0.78f});
        glDrawElements(GL_TRIANGLES,36,GL_UNSIGNED_INT,0);
    }

    // ── Keypad panel (right of door, on the stall-side wall face) ─────────────
    // Only draw keypad when door is closed / partially open
    if(!g_washroomDoorOpen){
        float kx = DOOR_X_HI + 0.50f;   // just right of right post
        float ky = 1.80f;
        float kz = DOOR_Z + 0.08f;      // slightly in front of wall

        // Body
        box3(view,proj, kx, ky, kz, 0.40f, 0.65f, 0.08f, keypadBody);

        // ── Screen (top strip) ─────────────────────────────────────────────────
        glm::vec3 scrCol = g_keypadWrong  ? keypadRed
                         : g_washroomUnlocked ? keypadGrn
                         : keypadScr;
        box3(view,proj, kx, ky + 0.22f, kz + 0.005f, 0.32f, 0.14f, 0.04f, scrCol);

        // ── Status indicator dot ───────────────────────────────────────────────
        glm::vec3 dotCol = g_washroomUnlocked ? keypadGrn
                         : g_keypadWrong      ? keypadRed
                         : g_keypadActive     ? glm::vec3{0.90f, 0.80f, 0.10f}
                         :                      glm::vec3{0.25f, 0.25f, 0.25f};
        box3(view,proj, kx + 0.14f, ky + 0.26f, kz + 0.006f, 0.05f, 0.05f, 0.04f, dotCol);

        // ── 12 buttons (3 columns × 4 rows): 1-9, *, 0, # ────────────────────
        float btnW = 0.09f, btnH = 0.07f, gapX = 0.12f, gapY = 0.10f;
        float bx0 = kx - gapX, by0 = ky + 0.08f;
        for(int row=0;row<4;row++){
            for(int col=0;col<3;col++){
                float bxi = bx0 + col*gapX;
                float byi = by0 - row*gapY;
                box3(view,proj, bxi, byi, kz+0.005f, btnW, btnH, 0.04f, keypadBtn);
            }
        }

        // ── Brand badge ───────────────────────────────────────────────────────
        box3(view,proj, kx, ky - 0.28f, kz+0.005f, 0.28f, 0.04f, 0.04f, metalCol);

        // ── Proximity hint sign above keypad ──────────────────────────────────
        if(!g_keypadActive && !g_washroomUnlocked){
            // Small "ENTER CODE" plaque
            box3(view,proj, kx, ky + 0.48f, kz, 0.52f, 0.12f, 0.06f,
                 {0.85f, 0.82f, 0.75f});
        }
    }

    // ── Glowing "WASHROOM" sign above frame ────────────────────────────────────
    glm::vec3 signBg   = {0.08f, 0.10f, 0.14f};
    glm::vec3 signText = g_washroomUnlocked ? glm::vec3{0.30f,0.90f,0.45f}
                                            : glm::vec3{0.85f,0.85f,0.30f};
    box3(view,proj, doorMidX, DOOR_H + 0.55f, DOOR_Z + 0.02f,
         doorW * 0.90f, 0.34f, 0.10f, signBg);
    // Text strip inside sign (simulated with coloured bar)
    box3(view,proj, doorMidX, DOOR_H + 0.55f, DOOR_Z + 0.03f,
         doorW * 0.78f, 0.18f, 0.06f, signText);
    // Small symbol dots (W·C)
    for(float dx : {-0.55f, 0.55f})
        box3(view,proj, doorMidX+dx, DOOR_H+0.55f, DOOR_Z+0.035f,
             0.10f,0.10f,0.04f, signText);
}

// ─── Draw washroom room ────────────────────────────────────────────────────────
void drawWashroomRoom(unsigned int sp, glm::mat4 view, glm::mat4 proj){
    // Washroom only fully revealed once door is open (or partially open)
    // so we always draw it; the back wall hides it from the stall side.
    drawWashroom(sp);   // washroom.cpp entry point
}

// ─── 2-D Keypad overlay ────────────────────────────────────────────────────────
bool drawKeypadOverlay(int fbW, int fbH){
    if(!g_keypadActive && !g_keypadWrong) return false;

    initOverlayShader();

    // Save state
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glUseProgram(s_overlayShader);
    glm::mat4 ortho = glm::ortho(0.f,(float)fbW,(float)fbH,0.f,-1.f,1.f);
    glUniformMatrix4fv(glGetUniformLocation(s_overlayShader,"uOrtho"),
                       1, GL_FALSE, glm::value_ptr(ortho));

    // ── Panel background ───────────────────────────────────────────────────────
    float pw = 300.f, ph = 380.f;
    float px = fbW * 0.5f - pw * 0.5f;
    float py = fbH * 0.5f - ph * 0.5f;

    // Drop shadow
    ovRect(px+6, py+6, pw, ph, 0.f,0.f,0.f,0.45f);
    // Main panel
    ovRect(px, py, pw, ph, 0.10f,0.12f,0.16f, 0.96f);
    // Top accent bar
    ovRect(px, py, pw, 6.f, 0.30f,0.70f,0.90f, 1.f);
    // Border
    ovRect(px,   py,   pw,   2.f,  0.30f,0.70f,0.90f,1.f);
    ovRect(px,   py+ph-2, pw,   2.f,  0.30f,0.70f,0.90f,1.f);
    ovRect(px,   py,   2.f,  ph,   0.30f,0.70f,0.90f,1.f);
    ovRect(px+pw-2, py,   2.f, ph,   0.30f,0.70f,0.90f,1.f);

    // ── Title ─────────────────────────────────────────────────────────────────
    // (Rendered as a coloured bar — text rendering needs a font library;
    //  we approximate with colour blocks, or you can integrate ImGui/FreeType)
    ovRect(px+20, py+20, pw-40, 28.f, 0.20f,0.22f,0.28f,1.f);  // title bg
    ovRect(px+24, py+24, pw-48, 20.f, 0.30f,0.70f,0.90f,1.f);  // "KEYPAD" bar

    // ── Display / input field ─────────────────────────────────────────────────
    float dispY = py + 64.f;
    bool  wrong = g_keypadWrong;
    float dr = wrong ? 0.60f : 0.08f;
    float dg = wrong ? 0.05f : 0.14f;
    float db = wrong ? 0.05f : 0.20f;
    ovRect(px+20, dispY, pw-40, 48.f, dr,dg,db, 1.f);

    // Show digits as filled squares (•)
    int len = (int)g_keypadInput.size();
    float dotR = 9.f, spacing = 22.f;
    float dotStartX = px + pw*0.5f - (len-1)*spacing*0.5f;
    for(int i=0;i<len;i++){
        float dx = dotStartX + i*spacing - dotR;
        float dy = dispY + 48.f*0.5f - dotR;
        // digit square
        ovRect(dx, dy, dotR*2, dotR*2, 0.90f,0.90f,0.95f,1.f);
    }
    // Blinking cursor if active
    if(g_keypadActive && !wrong && len < 6){
        float cx2 = (len>0) ? dotStartX + len*spacing - dotR : px+pw*0.5f - dotR;
        float cy2 = dispY + 48.f*0.5f - dotR;
        float t = (float)glfwGetTime();
        float alpha = (sinf(t * 3.14159f * 2.f) > 0.f) ? 0.7f : 0.f;
        ovRect(cx2, cy2, dotR*2, dotR*2, 0.30f,0.70f,0.90f, alpha);
    }

    // ── Status message bar ────────────────────────────────────────────────────
    float msgY = py + 120.f;
    if(wrong){
        ovRect(px+20, msgY, pw-40, 22.f, 0.70f,0.10f,0.10f,1.f);
        // "INCORRECT" represented as red bar with inner text-width strip
        ovRect(px+40, msgY+4, pw-80, 14.f, 0.90f,0.30f,0.30f,0.6f);
    } else {
        ovRect(px+20, msgY, pw-40, 22.f, 0.08f,0.18f,0.25f,1.f);
        // "ENTER CODE" neutral hint
        ovRect(px+60, msgY+6, pw-120, 10.f, 0.20f,0.50f,0.70f,0.5f);
    }

    // ── 12 buttons (3×4 grid) ─────────────────────────────────────────────────
    const char* labels[12] = {"1","2","3","4","5","6","7","8","9","*","0","#"};
    float btnSz = 56.f, gap = 12.f;
    float gridW = 3*btnSz + 2*gap;
    float gridX = px + pw*0.5f - gridW*0.5f;
    float gridY = py + 155.f;
    for(int r=0;r<4;r++){
        for(int c=0;c<3;c++){
            float bx2 = gridX + c*(btnSz+gap);
            float by2 = gridY + r*(btnSz+gap);
            // Button shadow
            ovRect(bx2+3,by2+3,btnSz,btnSz, 0.f,0.f,0.f,0.30f);
            // Button body
            ovRect(bx2,by2,btnSz,btnSz, 0.18f,0.20f,0.26f,1.f);
            // Button highlight top edge
            ovRect(bx2,by2,btnSz,3.f, 0.35f,0.38f,0.45f,1.f);
            // Digit indicator (small bright square in centre)
            float ds = 10.f;
            ovRect(bx2+btnSz*0.5f-ds*0.5f, by2+btnSz*0.5f-ds*0.5f,
                   ds, ds, 0.60f,0.70f,0.85f,1.f);
        }
    }

    // ── Help text area ────────────────────────────────────────────────────────
    float helpY = py + ph - 46.f;
    ovRect(px+20, helpY, pw-40, 30.f, 0.06f,0.08f,0.12f,1.f);
    // "BACKSPACE | ENTER" hinted as two coloured strips
    ovRect(px+24, helpY+4, (pw-48)*0.45f, 22.f, 0.25f,0.25f,0.32f,1.f);
    ovRect(px+24+(pw-48)*0.55f, helpY+4, (pw-48)*0.45f, 22.f, 0.20f,0.45f,0.22f,1.f);

    glDisable(GL_BLEND);
    glEnable(GL_DEPTH_TEST);
    glBindVertexArray(0);
    glUseProgram(0);
    return true;
}