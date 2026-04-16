#pragma once
#include <glm/glm.hpp>
#include <string>

// ─── Code-lock state (shared between door geometry and keypad UI) ─────────────
extern bool   g_washroomUnlocked;   // true once correct code entered
extern bool   g_washroomDoorOpen;   // animates open when unlocked
extern float  g_doorSwingAngle;     // 0 = closed, 90 = fully open

// ─── Keypad input buffer (filled by GLFW char callback) ───────────────────────
extern std::string g_keypadInput;   // digits typed so far
extern bool        g_keypadActive;  // true when player is "at" the keypad
extern bool        g_keypadWrong;   // flash red on wrong code
extern float       g_wrongTimer;    // seconds remaining for red flash

// The correct door code
static const char* WASHROOM_CODE = "1947";

// ─── Functions ────────────────────────────────────────────────────────────────

// Call once per frame – animates door swing
void updateWashroomDoor(float deltaTime);

// Draw the door frame, door leaf (with swing), keypad panel
void drawWashroomDoor(unsigned int shaderProgram,
                      glm::mat4    view,
                      glm::mat4    projection);

// Draw the washroom itself (delegates to washroom.h's drawWashroom)
void drawWashroomRoom(unsigned int shaderProgram,
                      glm::mat4    view,
                      glm::mat4    projection);

// Call from GLFW key callback to feed digits / backspace / enter
void washroomKeypadInput(int key, int action);

// 2-D on-screen keypad overlay (call after scene render, before swap)
// Returns true if any UI was drawn (so caller can skip other HUD)
bool drawKeypadOverlay(int fbWidth, int fbHeight);