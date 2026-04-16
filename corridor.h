// ═════════════════════════════════════════════════════════════════════════════
//  corridor.h  –  Cinema Lobby Corridor
//
//  Corridor occupies:
//    X : -44  to  -14    (popcorn stall region)
//    Z :  10  to   26    (forward of the cinema front wall)
//
//  HOW TO USE
//  ----------
//  1. #include "corridor.h"  in your main .cpp (after all your other includes)
//  2. Call  initCorridor()   once, after OpenGL is initialised.
//  3. Call  drawCorridor(VAO, sp, view, proj)  inside renderScene().
//
//  All draw helpers (drawTexCube, drawCube, drawSphereScaled,
//  drawCylinderUpright, bindTex, …) are assumed to be defined in
//  the main translation unit exactly as in the provided source.
//
//  FIXES IN THIS VERSION
//  ---------------------
//  • All prop positions are computed from Corr:: constants (CX, CZ, X_LO,
//    X_HI, Z_LO, Z_HI, CEIL_Y, FLOOR_Y) so they move with the corridor.
//  • Ticket counter TC_X / TC_Z are defined relative to corridor centre.
//  • Pillar pair, carpet, rope barrier, signs and path markers all use
//    corridor-relative offsets instead of old world-space literals.
// ═════════════════════════════════════════════════════════════════════════════

#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>

// ─── forward-declarations of helpers that live in main.cpp ───────────────────
void drawTexCube(unsigned int sp, glm::mat4 view, glm::mat4 proj,
                 float x, float y, float z,
                 float sx, float sy, float sz,
                 glm::vec3 color, unsigned int tex, int mode,
                 float angle, glm::vec3 axis);

void drawCube(unsigned int VAO, unsigned int sp, glm::mat4 view, glm::mat4 proj,
              float x, float y, float z,
              float sx, float sy, float sz,
              glm::vec3 color, float angle, glm::vec3 axis);

void drawSphereScaled(unsigned int sp, glm::mat4 view, glm::mat4 proj,
                      float x, float y, float z,
                      float sx, float sy, float sz,
                      glm::vec3 color, unsigned int tex, int mode);

void drawCylinderUpright(unsigned int sp, glm::mat4 view, glm::mat4 proj,
                         float cx, float cy, float cz,
                         float diameter, float height, glm::vec3 color,
                         unsigned int tex, int mode);

void bindTex(unsigned int sp, unsigned int tex, int mode);

// ─── texture handles already loaded by main.cpp ──────────────────────────────
extern unsigned int tex_brick, tex_carpet, tex_ceiling,
                    tex_screen, tex_wood, tex_tile;

// ─── geometry VAO/EBO already set up by main.cpp ─────────────────────────────
extern unsigned int texCubeVAO;

// ═════════════════════════════════════════════════════════════════════════════
//  CORRIDOR GEOMETRY CONSTANTS
// ═════════════════════════════════════════════════════════════════════════════
namespace Corr {

// Corridor bounds (world-space)
constexpr float X_LO  = -44.0f;   // left  – popcorn stall left wall
constexpr float X_HI  = -14.0f;   // right – popcorn stall right wall
constexpr float Z_LO  =  10.0f;   // back  – cinema hall front wall
constexpr float Z_HI  =  26.0f;   // front – street side

constexpr float FLOOR_Y  =  0.0f;
constexpr float CEIL_Y   = 10.0f;
constexpr float WIDTH     = X_HI - X_LO;          // 30
constexpr float DEPTH     = Z_HI - Z_LO;          // 16
constexpr float CX        = (X_LO + X_HI) * 0.5f; // -29
constexpr float CZ        = (Z_LO + Z_HI) * 0.5f; // 18

// Ticket counter – expressed as offsets from corridor centre
// so they automatically follow any future repositioning of X_LO/X_HI/Z_LO/Z_HI.
constexpr float TC_OFFSET_X = 12.0f;   // how far right of CX the counter sits
constexpr float TC_OFFSET_Z =  2.0f;   // how far forward of CZ
constexpr float TC_X        = CX + TC_OFFSET_X;   // -17  (near right wall)
constexpr float TC_Z        = CZ + TC_OFFSET_Z;   // 20
constexpr float TC_LEN      =  8.0f;   // counter length along Z
constexpr float TC_H        =  1.10f;  // counter top height

// Palette
const glm::vec3 FLOOR_COL   {0.910f, 0.882f, 0.820f};   // warm polished beige
const glm::vec3 FLOOR_STRIP {0.788f, 0.659f, 0.298f};   // gold accent strip
const glm::vec3 WALL_COL    {0.580f, 0.098f, 0.102f};   // deep cinema red
const glm::vec3 WALL_LT     {0.718f, 0.133f, 0.141f};   // lighter red highlight
const glm::vec3 CEIL_COL    {0.082f, 0.071f, 0.094f};   // dark ceiling
const glm::vec3 COUNTER_TOP {0.929f, 0.918f, 0.890f};   // glossy cream
const glm::vec3 COUNTER_BOD {0.180f, 0.141f, 0.094f};   // dark walnut body
const glm::vec3 GLASS_COL   {0.545f, 0.741f, 0.878f};   // silver-blue glass
const glm::vec3 STEEL_COL   {0.514f, 0.514f, 0.522f};   // brushed steel
const glm::vec3 SCREEN_COL  {0.125f, 0.220f, 0.400f};   // digital blue display
const glm::vec3 SCREEN_GLO  {0.200f, 0.700f, 1.000f};   // glow tint
const glm::vec3 GOLD        {0.788f, 0.659f, 0.298f};   // aged brass/gold
const glm::vec3 LAMP_BODY   {0.110f, 0.102f, 0.094f};   // dark lamp housing
const glm::vec3 LAMP_GLO    {0.996f, 0.941f, 0.780f};   // warm incandescent
const glm::vec3 FILM_DK     {0.059f, 0.047f, 0.039f};   // film-strip dark
const glm::vec3 FILM_LT     {0.910f, 0.882f, 0.820f};   // film-strip perforation
const glm::vec3 POSTER_BG   {0.078f, 0.059f, 0.051f};   // poster board dark
const glm::vec3 POSTER_ACC  {0.867f, 0.200f, 0.118f};   // poster accent red
const glm::vec3 PILLAR_COL  {0.200f, 0.157f, 0.102f};   // dark walnut pillar
const glm::vec3 PILLAR_CAP  {0.788f, 0.659f, 0.298f};   // gold cap
const glm::vec3 ROPE_COL    {0.729f, 0.580f, 0.251f};   // golden velvet rope
const glm::vec3 SIGN_COL    {0.047f, 0.078f, 0.141f};   // digital sign housing dark
const glm::vec3 SIGN_TXT    {0.180f, 0.620f, 1.000f};   // bright blue text glow
const glm::vec3 EMERG_COL   {0.780f, 0.098f, 0.082f};   // emergency exit red
const glm::vec3 GROUT_COL   {0.471f, 0.447f, 0.412f};   // floor grout

// ── Derived layout helpers (computed once, reused everywhere) ─────────────
// Carpet strip centre X — one-third from left wall inward
constexpr float CARPET_CX   = X_LO + WIDTH * 0.333f;  // ~-34
// Pillar inset from left/right walls
constexpr float PILLAR_INSET = 4.5f;
constexpr float PILLAR_LX    = X_LO + PILLAR_INSET;   // left pillar X
constexpr float PILLAR_RX    = X_HI - PILLAR_INSET;   // right pillar X
constexpr float PILLAR_Z     = Z_LO + 2.0f;           // both pillars same Z
// Light row X positions (symmetric around CX)
constexpr float LIGHT_ROW_L  = CX - WIDTH * 0.183f;   // ~-34.5
constexpr float LIGHT_ROW_R  = CX + WIDTH * 0.183f;   // ~-23.5
} // namespace Corr

// ═════════════════════════════════════════════════════════════════════════════
//  initCorridor() – nothing to allocate (uses main.cpp VAOs)
// ═════════════════════════════════════════════════════════════════════════════
inline void initCorridor() { /* no extra GPU resources needed */ }

// ═════════════════════════════════════════════════════════════════════════════
//  SUB-DRAW FUNCTIONS
// ═════════════════════════════════════════════════════════════════════════════

// ─── 1. FLOOR ────────────────────────────────────────────────────────────────
static void drawCorridorFloor(unsigned int VAO, unsigned int sp,
                               glm::mat4 v, glm::mat4 p)
{
    using namespace Corr;

    // Main polished beige slab
    drawTexCube(sp, v, p,
        CX, FLOOR_Y - 0.05f, CZ,
        WIDTH, 0.10f, DEPTH,
        FLOOR_COL, tex_tile, 2);

    // Gold accent strips running toward hall entrance (Z direction)
    // Three strips evenly spaced across WIDTH, offset from centre
    const float stripSpacing = WIDTH / 4.0f;  // ~7.5
    for (float ox : {-stripSpacing, 0.0f, stripSpacing}) {
        drawTexCube(sp, v, p,
            CX + ox, FLOOR_Y + 0.01f, CZ,
            0.18f, 0.02f, DEPTH,
            FLOOR_STRIP, 0, 0);
    }

    // Grout grid lines (X direction, every 2 m)
    for (float zl = Z_LO + 2.0f; zl < Z_HI; zl += 2.0f) {
        drawTexCube(sp, v, p,
            CX, FLOOR_Y + 0.01f, zl,
            WIDTH, 0.012f, 0.06f,
            GROUT_COL, 0, 0);
    }
    // Grout grid lines (Z direction, every 2 m)
    for (float xl = X_LO + 2.0f; xl < X_HI; xl += 2.0f) {
        drawTexCube(sp, v, p,
            xl, FLOOR_Y + 0.01f, CZ,
            0.06f, 0.012f, DEPTH,
            GROUT_COL, 0, 0);
    }

    // Red carpet path strip — centred on CARPET_CX, leading toward hall entrance
    drawTexCube(sp, v, p,
        CARPET_CX, FLOOR_Y + 0.015f, Z_LO + 4.0f,
        3.20f, 0.018f, 8.0f,
        glm::vec3{0.502f, 0.082f, 0.086f}, tex_carpet, 2);

    // Carpet border (gold)
    drawTexCube(sp, v, p,
        CARPET_CX, FLOOR_Y + 0.016f, Z_LO + 4.0f,
        3.52f, 0.012f, 8.32f,
        GOLD, 0, 0);
}

// ─── 2. WALLS ────────────────────────────────────────────────────────────────
static void drawCorridorWalls(unsigned int VAO, unsigned int sp,
                               glm::mat4 v, glm::mat4 p)
{
    using namespace Corr;
    const float wallH = CEIL_Y;

    // --- LEFT WALL (X = X_LO) --------------------------------------------------
    // Main red wall panel
    drawTexCube(sp, v, p,
        X_LO, wallH * 0.5f, CZ,
        0.22f, wallH, DEPTH,
        WALL_COL, 0, 0);

    // Horizontal dado rail (gold stripe)
    drawTexCube(sp, v, p,
        X_LO, 1.2f, CZ,
        0.26f, 0.12f, DEPTH,
        GOLD, 0, 0);
    drawTexCube(sp, v, p,
        X_LO, 2.8f, CZ,
        0.26f, 0.08f, DEPTH,
        GOLD, 0, 0);

    // Wainscoting panel (dark walnut lower section)
    drawTexCube(sp, v, p,
        X_LO, 0.60f, CZ,
        0.24f, 1.20f, DEPTH - 0.4f,
        COUNTER_BOD, tex_wood, 2);

    // --- RIGHT WALL (X = X_HI) -------------------------------------------------
    drawTexCube(sp, v, p,
        X_HI, wallH * 0.5f, CZ,
        0.22f, wallH, DEPTH,
        WALL_COL, 0, 0);

    drawTexCube(sp, v, p,
        X_HI, 1.2f, CZ,
        0.26f, 0.12f, DEPTH,
        GOLD, 0, 0);
    drawTexCube(sp, v, p,
        X_HI, 2.8f, CZ,
        0.26f, 0.08f, DEPTH,
        GOLD, 0, 0);

    drawTexCube(sp, v, p,
        X_HI, 0.60f, CZ,
        0.24f, 1.20f, DEPTH - 0.4f,
        COUNTER_BOD, tex_wood, 2);

    // --- FRONT WALL (Z = Z_HI) — street facade --------------------------------
    // Two side wings (gap in centre for open lobby feel)
    drawTexCube(sp, v, p,
        X_LO + 3.5f, wallH * 0.5f, Z_HI,
        7.0f, wallH, 0.22f,
        WALL_COL, 0, 0);
    drawTexCube(sp, v, p,
        X_HI - 3.5f, wallH * 0.5f, Z_HI,
        7.0f, wallH, 0.22f,
        WALL_COL, 0, 0);

    // Gold top cornice
    drawTexCube(sp, v, p,
        CX, wallH - 0.15f, CZ,
        WIDTH + 0.4f, 0.30f, DEPTH + 0.4f,
        GOLD, 0, 0);

    // Red skirting board at floor
    drawTexCube(sp, v, p,
        X_LO, 0.10f, CZ,
        0.26f, 0.20f, DEPTH,
        glm::vec3{0.420f, 0.055f, 0.059f}, 0, 0);
    drawTexCube(sp, v, p,
        X_HI, 0.10f, CZ,
        0.26f, 0.20f, DEPTH,
        glm::vec3{0.420f, 0.055f, 0.059f}, 0, 0);
}

// ─── 3. CEILING ──────────────────────────────────────────────────────────────
static void drawCorridorCeiling(unsigned int VAO, unsigned int sp,
                                 glm::mat4 v, glm::mat4 p)
{
    using namespace Corr;

    // Main ceiling slab
    drawTexCube(sp, v, p,
        CX, CEIL_Y + 0.05f, CZ,
        WIDTH, 0.10f, DEPTH,
        CEIL_COL, tex_ceiling, 2);

    // Coffered recessed panels — 3 columns × 2 rows, distributed across WIDTH/DEPTH
    const float panelW = (WIDTH  - 4.0f) / 3.0f;   // ~8.67 → use 8.5
    const float panelD = (DEPTH  - 4.0f) / 2.0f;   // 6.0

    for (int col = 0; col < 3; ++col) {
        for (int row = 0; row < 2; ++row) {
            float px = X_LO + 2.0f + (col + 0.5f) * panelW;
            float pz = Z_LO + 2.0f + (row + 0.5f) * panelD;

            // Recessed panel
            drawTexCube(sp, v, p,
                px, CEIL_Y - 0.06f, pz,
                panelW - 2.0f, 0.12f, panelD - 1.0f,
                glm::vec3{0.102f, 0.090f, 0.118f}, 0, 0);
            // Gold edge trim
            drawTexCube(sp, v, p,
                px, CEIL_Y - 0.01f, pz,
                panelW - 1.7f, 0.04f, panelD - 0.7f,
                GOLD, 0, 0);
        }
    }
}

// ─── 4. DECORATIVE PILLARS (two pairs) ────────────────────────────────────
static void drawCorridorPillars(unsigned int VAO, unsigned int sp,
                                 glm::mat4 v, glm::mat4 p)
{
    using namespace Corr;

    // Pillar pair flanking the hall entrance — positioned symmetrically
    // relative to X_LO/X_HI so they follow corridor width changes.
    const float pillarXs[2] = { PILLAR_LX, PILLAR_RX };
    const float pillarZs[2] = { PILLAR_Z,  PILLAR_Z  };

    for (int i = 0; i < 2; ++i) {
        float px = pillarXs[i], pz = pillarZs[i];

        // Base plinth
        drawTexCube(sp, v, p,
            px, 0.20f, pz,
            0.80f, 0.40f, 0.80f,
            PILLAR_COL, tex_wood, 2);

        // Main pillar shaft
        drawCylinderUpright(sp, v, p,
            px, CEIL_Y * 0.5f, pz,
            0.55f, CEIL_Y - 0.80f,
            PILLAR_COL, tex_wood, 2);

        // Vertical gold channel lines
        for (float a : {0.f, 90.f, 180.f, 270.f}) {
            float ra = glm::radians(a);
            float ox = cosf(ra) * 0.27f;
            float oz = sinf(ra) * 0.27f;
            drawTexCube(sp, v, p,
                px + ox, CEIL_Y * 0.5f, pz + oz,
                0.04f, CEIL_Y - 0.8f, 0.04f,
                GOLD, 0, 0);
        }

        // Capital
        drawTexCube(sp, v, p,
            px, CEIL_Y - 0.42f, pz,
            0.90f, 0.30f, 0.90f,
            PILLAR_CAP, 0, 0);
        drawTexCube(sp, v, p,
            px, CEIL_Y - 0.18f, pz,
            0.70f, 0.22f, 0.70f,
            PILLAR_COL, 0, 0);

        // Plinth cap
        drawTexCube(sp, v, p,
            px, 0.42f, pz,
            0.82f, 0.06f, 0.82f,
            PILLAR_CAP, 0, 0);
    }

    // Velvet rope between pillars
    drawTexCube(sp, v, p,
        CX, 0.95f, PILLAR_Z,
        (PILLAR_RX - PILLAR_LX) - 0.55f, 0.06f, 0.06f,
        ROPE_COL, 0, 0);

    // Rope posts (brass stanchions) — 5 posts evenly between pillars
    const float ropeSpan = PILLAR_RX - PILLAR_LX;
    for (int k = 0; k < 5; ++k) {
        float rx = PILLAR_LX + (k + 0.5f) * ropeSpan / 5.0f;
        drawCylinderUpright(sp, v, p,
            rx, 0.55f, PILLAR_Z,
            0.10f, 1.10f, GOLD, 0, 0);
        drawSphereScaled(sp, v, p,
            rx, 1.15f, PILLAR_Z,
            0.13f, 0.13f, 0.13f, GOLD, 0, 0);
    }
}

// ─── 5. WALL POSTERS / MOVIE BOARDS (left wall) ───────────────────────────
static void drawCorridorPosters(unsigned int VAO, unsigned int sp,
                                 glm::mat4 v, glm::mat4 p)
{
    using namespace Corr;

    // Three poster frames on the LEFT wall — evenly spaced along DEPTH
    const float posterSpacing = (DEPTH - 4.0f) / 2.0f;  // ~6
    glm::vec3 posterColors[] = {
        {0.502f, 0.082f, 0.090f},
        {0.082f, 0.251f, 0.502f},
        {0.180f, 0.420f, 0.157f},
    };

    for (int i = 0; i < 3; ++i) {
        float pz = Z_LO + 2.0f + i * posterSpacing;
        glm::vec3 pc = posterColors[i];

        // Outer gold frame
        drawTexCube(sp, v, p,
            X_LO + 0.14f, 4.0f, pz,
            0.10f, 3.80f, 3.10f,
            GOLD, 0, 0);

        // Poster board background
        drawTexCube(sp, v, p,
            X_LO + 0.16f, 4.0f, pz,
            0.08f, 3.40f, 2.70f,
            POSTER_BG, 0, 0);

        // Poster colour fill
        drawTexCube(sp, v, p,
            X_LO + 0.18f, 4.10f, pz,
            0.06f, 2.80f, 2.30f,
            pc, 0, 0);

        // Title bar
        drawTexCube(sp, v, p,
            X_LO + 0.18f, 2.55f, pz,
            0.06f, 0.48f, 2.30f,
            COUNTER_TOP, 0, 0);

        // Film-strip decoration
        for (float dz : {-1.45f, 1.45f}) {
            drawTexCube(sp, v, p,
                X_LO + 0.11f, 4.0f, pz + dz,
                0.08f, 3.80f, 0.18f,
                FILM_DK, 0, 0);
            for (int h = -3; h <= 3; ++h) {
                drawTexCube(sp, v, p,
                    X_LO + 0.11f, 4.0f + h * 0.52f, pz + dz,
                    0.10f, 0.18f, 0.10f,
                    FILM_LT, 0, 0);
            }
        }
    }

    // Three info menu-boards on the RIGHT wall — evenly spaced along DEPTH
    for (int i = 0; i < 3; ++i) {
        float mz = Z_LO + 2.0f + i * posterSpacing;

        // Board housing
        drawTexCube(sp, v, p,
            X_HI - 0.14f, 3.80f, mz,
            0.10f, 3.20f, 2.90f,
            SIGN_COL, 0, 0);

        // Illuminated panel
        drawTexCube(sp, v, p,
            X_HI - 0.16f, 3.80f, mz,
            0.06f, 2.80f, 2.55f,
            SCREEN_COL, 0, 0);

        // Menu text rows
        for (int row = 0; row < 6; ++row) {
            float ry  = 2.40f + row * 0.40f;
            float rowW = (row % 2 == 0) ? 1.80f : 1.20f;
            drawTexCube(sp, v, p,
                X_HI - 0.17f, ry, mz,
                0.04f, 0.08f, rowW,
                SCREEN_GLO, 0, 0);
        }

        // Gold outer frame
        drawTexCube(sp, v, p,
            X_HI - 0.12f, 3.80f, mz,
            0.08f, 3.30f, 3.00f,
            GOLD, 0, 0);
    }
}

// ─── 6. OVERHEAD PENDANT LIGHTS ─────────────────────────────────────────────
static void drawCorridorLights(unsigned int VAO, unsigned int sp,
                                glm::mat4 v, glm::mat4 p)
{
    using namespace Corr;

    // Two rows of 5 pendant lights — symmetric about CX, running along DEPTH
    const float lightRows[2] = { LIGHT_ROW_L, LIGHT_ROW_R };

    for (float lx : lightRows) {
        for (int i = 0; i < 5; ++i) {
            float lz = Z_LO + 1.8f + i * (DEPTH - 3.6f) / 4.0f;

            // Suspension wire
            drawTexCube(sp, v, p,
                lx, CEIL_Y - 0.80f, lz,
                0.04f, 1.60f, 0.04f,
                STEEL_COL, 0, 0);

            // Shade dome
            drawSphereScaled(sp, v, p,
                lx, CEIL_Y - 1.90f, lz,
                0.44f, 0.28f, 0.44f,
                LAMP_BODY, 0, 0);

            // Gold rim ring
            drawTexCube(sp, v, p,
                lx, CEIL_Y - 2.10f, lz,
                0.56f, 0.06f, 0.56f,
                GOLD, 0, 0);

            // Inner globe
            drawSphereScaled(sp, v, p,
                lx, CEIL_Y - 2.05f, lz,
                0.20f, 0.20f, 0.20f,
                LAMP_GLO, 0, 0);

            // Bloom disc on ceiling
            drawTexCube(sp, v, p,
                lx, CEIL_Y - 0.02f, lz,
                1.80f, 0.02f, 1.80f,
                glm::vec3{0.980f, 0.941f, 0.760f}, 0, 0);

            // Light pool on floor
            drawTexCube(sp, v, p,
                lx, FLOOR_Y + 0.008f, lz,
                2.40f, 0.008f, 2.40f,
                glm::vec3{0.980f, 0.941f, 0.820f}, 0, 0);
        }
    }

    // Wall sconces — 4 per wall, evenly spaced along DEPTH
    const float sconceStep = (DEPTH - 2.0f) / 3.0f;

    for (int i = 0; i < 4; ++i) {
        float sz = Z_LO + 1.0f + i * sconceStep;

        // LEFT WALL sconce
        drawTexCube(sp, v, p,
            X_LO + 0.28f, 4.5f, sz,
            0.36f, 0.08f, 0.08f,
            GOLD, 0, 0);
        drawSphereScaled(sp, v, p,
            X_LO + 0.52f, 4.5f, sz,
            0.28f, 0.22f, 0.28f,
            LAMP_BODY, 0, 0);
        drawSphereScaled(sp, v, p,
            X_LO + 0.54f, 4.5f, sz,
            0.14f, 0.14f, 0.14f,
            LAMP_GLO, 0, 0);
        drawTexCube(sp, v, p,
            X_LO + 0.24f, 4.5f, sz,
            0.06f, 1.0f, 1.0f,
            glm::vec3{0.980f, 0.851f, 0.600f}, 0, 0);

        // RIGHT WALL sconce
        drawTexCube(sp, v, p,
            X_HI - 0.28f, 4.5f, sz,
            0.36f, 0.08f, 0.08f,
            GOLD, 0, 0);
        drawSphereScaled(sp, v, p,
            X_HI - 0.52f, 4.5f, sz,
            0.28f, 0.22f, 0.28f,
            LAMP_BODY, 0, 0);
        drawSphereScaled(sp, v, p,
            X_HI - 0.54f, 4.5f, sz,
            0.14f, 0.14f, 0.14f,
            LAMP_GLO, 0, 0);
        drawTexCube(sp, v, p,
            X_HI - 0.24f, 4.5f, sz,
            0.06f, 1.0f, 1.0f,
            glm::vec3{0.980f, 0.851f, 0.600f}, 0, 0);
    }
}

// ─── 7. TICKET COUNTER ───────────────────────────────────────────────────────
static void drawTicketCounter(unsigned int VAO, unsigned int sp,
                               glm::mat4 v, glm::mat4 p)
{
    using namespace Corr;

    const float CX_ = TC_X;
    const float CZ_ = TC_Z;
    const float LEN = TC_LEN;
    const float H   = TC_H;

    // ── Counter body (dark walnut) ──────────────────────────────────────────
    drawTexCube(sp, v, p,
        CX_, H * 0.5f, CZ_,
        1.80f, H, LEN,
        COUNTER_BOD, tex_wood, 2);

    // ── Glossy cream countertop ─────────────────────────────────────────────
    drawTexCube(sp, v, p,
        CX_, H + 0.06f, CZ_,
        2.00f, 0.12f, LEN + 0.20f,
        COUNTER_TOP, 0, 0);

    // Countertop edge trim (gold)
    drawTexCube(sp, v, p,
        CX_, H + 0.12f, CZ_,
        2.04f, 0.04f, LEN + 0.24f,
        GOLD, 0, 0);

    // ── Film-strip decorative panel on counter face ─────────────────────────
    // Dark strip base
    drawTexCube(sp, v, p,
        CX_ - 0.88f, 0.55f, CZ_,
        0.08f, 0.70f, LEN - 0.20f,
        FILM_DK, 0, 0);

    // Perforations (cream squares at regular intervals)
    for (int k = -3; k <= 3; ++k) {
        float fz = CZ_ + k * (LEN * 0.14f);
        // Top row
        drawTexCube(sp, v, p,
            CX_ - 0.90f, 0.80f, fz,
            0.10f, 0.12f, 0.18f,
            FILM_LT, 0, 0);
        // Bottom row
        drawTexCube(sp, v, p,
            CX_ - 0.90f, 0.28f, fz,
            0.10f, 0.12f, 0.18f,
            FILM_LT, 0, 0);
    }

    // Gold divider stripe on film strip
    drawTexCube(sp, v, p,
        CX_ - 0.88f, 0.55f, CZ_,
        0.06f, 0.06f, LEN - 0.20f,
        GOLD, 0, 0);

    // ── Glass partitions on top of counter ─────────────────────────────────
    // Three vertical glass panes
    for (float dz : {-2.8f, 0.0f, 2.8f}) {
        // Glass pane
        drawTexCube(sp, v, p,
            CX_ - 0.04f, H + 0.68f, CZ_ + dz,
            0.06f, 1.10f, 1.60f,
            GLASS_COL, 0, 0);

        // Steel frame for glass
        drawTexCube(sp, v, p,
            CX_ - 0.04f, H + 1.24f, CZ_ + dz,
            0.08f, 0.06f, 1.64f,
            STEEL_COL, 0, 0);
        drawTexCube(sp, v, p,
            CX_ - 0.04f, H + 0.68f, CZ_ + dz - 0.82f,
            0.08f, 1.14f, 0.06f,
            STEEL_COL, 0, 0);
        drawTexCube(sp, v, p,
            CX_ - 0.04f, H + 0.68f, CZ_ + dz + 0.82f,
            0.08f, 1.14f, 0.06f,
            STEEL_COL, 0, 0);
    }

    // ── Computer terminals / screens behind counter ─────────────────────────
    for (float dz : {-2.0f, 2.0f}) {
        // Monitor base
        drawTexCube(sp, v, p,
            CX_ + 0.58f, H + 0.12f, CZ_ + dz,
            0.36f, 0.06f, 0.28f,
            STEEL_COL, 0, 0);

        // Monitor stand
        drawTexCube(sp, v, p,
            CX_ + 0.58f, H + 0.32f, CZ_ + dz,
            0.06f, 0.40f, 0.06f,
            STEEL_COL, 0, 0);

        // Monitor screen (tilted slightly back)
        glm::mat4 monM = glm::translate(glm::mat4(1.f),
            {CX_ + 0.56f, H + 0.72f, CZ_ + dz});
        monM = glm::rotate(monM, glm::radians(-18.0f), {0.f, 0.f, 1.f});
        monM = glm::scale(monM, {0.06f, 0.52f, 0.76f});
        glUniformMatrix4fv(glGetUniformLocation(sp,"model"),     1, GL_FALSE, glm::value_ptr(monM));
        glUniformMatrix4fv(glGetUniformLocation(sp,"view"),      1, GL_FALSE, glm::value_ptr(v));
        glUniformMatrix4fv(glGetUniformLocation(sp,"projection"),1, GL_FALSE, glm::value_ptr(p));
        glUniform3fv(glGetUniformLocation(sp,"objectColor"), 1, glm::value_ptr(SCREEN_COL));
        glUniform1i(glGetUniformLocation(sp,"useTexture"), 0);
        glBindVertexArray(texCubeVAO);
        glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);

        // Screen glow rows
        for (int row = 0; row < 5; ++row) {
            glm::mat4 rowM = glm::translate(glm::mat4(1.f),
                {CX_ + 0.54f, H + 0.50f + row * 0.10f, CZ_ + dz});
            rowM = glm::rotate(rowM, glm::radians(-18.0f), {0.f, 0.f, 1.f});
            rowM = glm::scale(rowM, {0.04f, 0.04f, (row % 2 == 0) ? 0.52f : 0.30f});
            glUniformMatrix4fv(glGetUniformLocation(sp,"model"), 1, GL_FALSE, glm::value_ptr(rowM));
            glUniform3fv(glGetUniformLocation(sp,"objectColor"), 1, glm::value_ptr(SCREEN_GLO));
            glBindVertexArray(texCubeVAO);
            glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
        }

        // Keyboard (flat dark slab)
        drawTexCube(sp, v, p,
            CX_ + 0.58f, H + 0.16f, CZ_ + dz,
            0.08f, 0.04f, 0.52f,
            glm::vec3{0.110f, 0.102f, 0.094f}, 0, 0);
    }

    // ── Hanging digital display boards above counter ────────────────────────
    float boardZs[] = {CZ_ - 3.0f, CZ_, CZ_ + 3.0f};
    const char* labels[] = {"NOW SHOWING", "NEXT SHOWING", "TICKETS"};

    for (int bi = 0; bi < 3; ++bi) {
        float bz = boardZs[bi];

        // Suspension cables
        for (float dz2 : {-0.90f, 0.90f}) {
            drawTexCube(sp, v, p,
                CX_ - 0.22f, CEIL_Y - 1.10f, bz + dz2,
                0.04f, 2.20f, 0.04f,
                STEEL_COL, 0, 0);
        }

        // Board housing (dark, recessed)
        drawTexCube(sp, v, p,
            CX_ - 0.22f, CEIL_Y - 2.0f, bz,
            0.20f, 0.80f, 2.00f,
            SIGN_COL, 0, 0);

        // LED display face (blue-white glow)
        drawTexCube(sp, v, p,
            CX_ - 0.32f, CEIL_Y - 2.0f, bz,
            0.06f, 0.62f, 1.80f,
            SCREEN_COL, 0, 0);

        // Glow halo (bright outline)
        drawTexCube(sp, v, p,
            CX_ - 0.33f, CEIL_Y - 2.0f, bz,
            0.04f, 0.70f, 1.90f,
            glm::vec3{0.200f, 0.600f, 1.000f}, 0, 0);

        // Text line simulations (bright horizontal slabs)
        float lineY = CEIL_Y - 1.80f;
        for (int line = 0; line < 4; ++line) {
            float lw = (line == 0) ? 1.40f : (line % 2 == 1 ? 1.10f : 0.90f);
            drawTexCube(sp, v, p,
                CX_ - 0.34f, lineY - line * 0.12f, bz,
                0.03f, 0.06f, lw,
                SCREEN_GLO, 0, 0);
        }

        // Gold frame trim
        drawTexCube(sp, v, p,
            CX_ - 0.20f, CEIL_Y - 2.0f, bz,
            0.22f, 0.86f, 2.06f,
            GOLD, 0, 0);
    }

    // ── Counter overhead pendant row ────────────────────────────────────────
    for (float lz2 = CZ_ - 3.5f; lz2 <= CZ_ + 3.5f; lz2 += 2.33f) {
        drawTexCube(sp, v, p,
            CX_, CEIL_Y - 0.80f, lz2,
            0.04f, 1.60f, 0.04f,
            STEEL_COL, 0, 0);

        drawSphereScaled(sp, v, p,
            CX_, CEIL_Y - 1.88f, lz2,
            0.32f, 0.22f, 0.32f,
            LAMP_BODY, 0, 0);

        drawSphereScaled(sp, v, p,
            CX_, CEIL_Y - 1.88f, lz2,
            0.16f, 0.16f, 0.16f,
            LAMP_GLO, 0, 0);

        drawTexCube(sp, v, p,
            CX_, CEIL_Y - 0.01f, lz2,
            1.20f, 0.02f, 1.20f,
            glm::vec3{0.980f, 0.941f, 0.760f}, 0, 0);
    }

    // ── Queue barrier ropes ──────────────────────────────────────────────────
    float stanchionXs[] = {CX_ - 2.4f, CX_ - 2.4f, CX_ - 2.4f};
    float stanchionZs[] = {CZ_ - 3.6f, CZ_, CZ_ + 3.6f};

    for (int si = 0; si < 3; ++si) {
        float sx = stanchionXs[si], sz = stanchionZs[si];
        drawCylinderUpright(sp, v, p,
            sx, 0.55f, sz,
            0.10f, 1.10f, GOLD, 0, 0);
        drawSphereScaled(sp, v, p,
            sx, 1.15f, sz,
            0.14f, 0.14f, 0.14f, GOLD, 0, 0);
    }

    // Rope segments between stanchions
    for (int si = 0; si < 2; ++si) {
        float zA = stanchionZs[si], zB = stanchionZs[si + 1];
        drawTexCube(sp, v, p,
            stanchionXs[0], 1.0f, (zA + zB) * 0.5f,
            0.06f, 0.06f, std::abs(zB - zA) - 0.12f,
            ROPE_COL, 0, 0);
    }

    // "TICKET COUNTER" signage above
    drawTexCube(sp, v, p,
        CX_, CEIL_Y - 3.20f, CZ_,
        0.12f, 0.50f, 3.80f,
        SIGN_COL, 0, 0);
    // Arrow / gold chevron pointing down
    drawTexCube(sp, v, p,
        CX_ - 0.42f, CEIL_Y - 3.28f, CZ_,
        0.10f, 0.10f, 0.70f,
        GOLD, 0, 0,
        glm::radians(45.0f), {0.f, 0.f, 1.f});
}

// ─── 8. EMERGENCY EXIT & SIGNAGE ────────────────────────────────────────────
static void drawCorridorSigns(unsigned int VAO, unsigned int sp,
                               glm::mat4 v, glm::mat4 p)
{
    using namespace Corr;

    // "CINEMA" arch text above hall entrance — centred on carpet strip / X entrance
    drawTexCube(sp, v, p,
        CARPET_CX, CEIL_Y - 0.50f, Z_LO + 0.14f,
        5.80f, 0.80f, 0.20f,
        SIGN_COL, 0, 0);

    // Gold text simulation
    for (int row = 0; row < 4; ++row) {
        float rw = (row == 0) ? 4.0f : (row == 1 ? 3.2f : 2.4f);
        drawTexCube(sp, v, p,
            CARPET_CX, CEIL_Y - 0.35f - row * 0.14f, Z_LO + 0.12f,
            rw, 0.07f, 0.14f,
            GOLD, 0, 0);
    }

    // "NOW OPEN" illuminated box (right wall, near entrance)
    drawTexCube(sp, v, p,
        X_HI - 0.14f, 7.80f, Z_LO + 1.5f,
        0.10f, 0.60f, 1.60f,
        SIGN_COL, 0, 0);
    drawTexCube(sp, v, p,
        X_HI - 0.16f, 7.80f, Z_LO + 1.5f,
        0.06f, 0.44f, 1.44f,
        glm::vec3{0.180f, 0.780f, 0.286f}, 0, 0);  // green "OPEN"

    // Emergency exit (left wall, far end)
    drawTexCube(sp, v, p,
        X_LO + 0.14f, 7.50f, Z_HI - 1.5f,
        0.10f, 0.52f, 1.40f,
        SIGN_COL, 0, 0);
    drawTexCube(sp, v, p,
        X_LO + 0.16f, 7.50f, Z_HI - 1.5f,
        0.06f, 0.38f, 1.24f,
        EMERG_COL, 0, 0);

    // Decorative frieze band (gold geometric pattern near ceiling)
    drawTexCube(sp, v, p,
        X_LO + 0.13f, CEIL_Y - 1.20f, CZ,
        0.10f, 0.60f, DEPTH - 1.0f,
        GOLD, 0, 0);
    drawTexCube(sp, v, p,
        X_HI - 0.13f, CEIL_Y - 1.20f, CZ,
        0.10f, 0.60f, DEPTH - 1.0f,
        GOLD, 0, 0);

    // Geometric diamond patterns on frieze
    for (float fz = Z_LO + 2.0f; fz < Z_HI - 1.0f; fz += 3.5f) {
        drawTexCube(sp, v, p,
            X_LO + 0.12f, CEIL_Y - 1.20f, fz,
            0.12f, 0.30f, 0.30f,
            WALL_COL, 0, 0,
            glm::radians(45.0f), {1.f, 0.f, 0.f});
        drawTexCube(sp, v, p,
            X_HI - 0.12f, CEIL_Y - 1.20f, fz,
            0.12f, 0.30f, 0.30f,
            WALL_COL, 0, 0,
            glm::radians(45.0f), {1.f, 0.f, 0.f});
    }
}

// ─── 9. GUIDE PATH MARKERS ────────────────────────────────────────────────
static void drawPathMarkers(unsigned int VAO, unsigned int sp,
                             glm::mat4 v, glm::mat4 p)
{
    using namespace Corr;

    // Directional floor arrows — along carpet strip, pointing toward hall entrance
    for (int i = 0; i < 4; ++i) {
        float az = Z_LO + 2.0f + i * 2.8f;

        // Arrow body
        drawTexCube(sp, v, p,
            CARPET_CX, FLOOR_Y + 0.012f, az,
            0.18f, 0.016f, 0.80f,
            GOLD, 0, 0);

        // Arrow head
        drawTexCube(sp, v, p,
            CARPET_CX, FLOOR_Y + 0.012f, az - 0.48f,
            0.36f, 0.016f, 0.36f,
            GOLD, 0, 0,
            glm::radians(45.0f), {0.f, 1.f, 0.f});
    }

    // Small gold dots along the corridor centre line at 2 m intervals
    for (float dz = Z_LO + 1.0f; dz < Z_HI; dz += 2.0f) {
        drawSphereScaled(sp, v, p,
            CX, FLOOR_Y + 0.012f, dz,
            0.12f, 0.012f, 0.12f,
            GOLD, 0, 0);
    }
}

// ═════════════════════════════════════════════════════════════════════════════
//  PUBLIC ENTRY POINT
// ═════════════════════════════════════════════════════════════════════════════
inline void drawCorridor(unsigned int VAO, unsigned int sp,
                          glm::mat4 view, glm::mat4 proj)
{
    drawCorridorFloor (VAO, sp, view, proj);
    drawCorridorWalls (VAO, sp, view, proj);
    drawCorridorCeiling(VAO, sp, view, proj);
    drawCorridorPillars(VAO, sp, view, proj);
    drawCorridorPosters(VAO, sp, view, proj);
    drawCorridorLights (VAO, sp, view, proj);
    drawTicketCounter  (VAO, sp, view, proj);
    drawCorridorSigns  (VAO, sp, view, proj);
    drawPathMarkers    (VAO, sp, view, proj);
}
