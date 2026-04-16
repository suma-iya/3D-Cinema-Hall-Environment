#pragma once

/*
 * washroom.h  –  Cinema Hall Washroom
 *
 * The washroom is placed BEHIND the popcorn stall's back wall (ST_Z_MIN = -20).
 * Room bounds: X ∈ [-44, -14],  Z ∈ [-30, -20],  height 0..4
 *
 * Entry:
 *   drawWashroom(shaderProgram)   – draw all geometry
 *   updateWashroomFan()           – call once per frame for fan animation
 *   toggleWashroomLight()         – toggle overhead light on/off
 *
 * External textures expected (same photo/ folder as main scene):
 *   texTile      → photo/carpet.jpg   (repurposed as floor tile)
 *   texConcrete  → photo/ceiling.jpg  (wall plaster)
 *   (both loaded in main.cpp; passed via extern globals below)
 */

// Texture handles — defined in main.cpp, used inside washroom.cpp
extern unsigned int tex_carpet;   // used as texTile
extern unsigned int tex_ceiling;  // used as texConcrete

// Aliases so washroom.cpp can use the descriptive names
#define texTile     tex_carpet
#define texConcrete tex_ceiling

void drawWashroom(unsigned int shaderProgram);
void updateWashroomFan();
void toggleWashroomLight();