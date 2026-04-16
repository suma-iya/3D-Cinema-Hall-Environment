# 3D CINEMA HALL - Project Overview

## 🎬 Executive Summary

A fully-featured **3D OpenGL cinema hall application** featuring a modern architectural lobby with immersive lighting, animated elements, and multiple viewing environments. The project showcases professional graphics programming techniques including Phong lighting, texture mapping, procedural geometry generation, and real-time 3D rendering.

**Current Build Status:** ✅ Stable | Compiles without errors | Fully functional

---

## 🏗️ Project Architecture

### Core Framework
- **Language:** C++17
- **Graphics API:** OpenGL 3.3+
- **Mathematics Library:** GLM (OpenGL Mathematics)
- **Window Management:** GLFW3
- **Image Loading:** STB Image (stb_image.h)
- **Shader System:** GLSL (Vertex & Fragment shaders)

### Compilation & Build
- **Compiler:** Clang++ (macOS native)
- **Build System:** Makefile
- **Optimization:** -O2 (Release mode)
- **Target Platform:** macOS (with GLFW + OpenGL frameworks)

---

## 📁 Project Structure

```
Final project/
├── main.cpp                 # Core application (2363 lines)
│   ├── Camera system
│   ├── Lighting pipeline (Directional, Point, Spot)
│   ├── Geometry generation (Sphere, Cone, Cylinder, Cube)
│   ├── Draw helper functions
│   ├── Cinema hall rendering
│   ├── Viewport management
│   └── Event handling & Input
│
├── corridor.h              # Cinema lobby corridor (913 lines)
│   ├── 3D corridor geometry
│   ├── Ticket counter system
│   ├── Decorative elements
│   ├── Lighting fixtures
│   ├── Signage & wayfinding
│   └── Proportional layout system
│
├── washroom.h/cpp          # Luxe bathroom suite
│   ├── Room geometry & fixtures
│   ├── Bezier surface rendering
│   ├── Animated fan
│   ├── Light toggle
│   └── Door interaction
│
├── washroomDoor.h/cpp      # Animated door system
│   ├── Hinged door mechanics
│   ├── Frame geometry
│   └── Animation state
│
├── vertex_shader.glsl      # Vertex shader
│   ├── Position transformation
│   ├── Normal calculation
│   ├── Lighting computation
│   └── Texture coordinate passing
│
├── fragment_shader.glsl    # Fragment shader
│   ├── Phong lighting model
│   ├── Texture sampling (4 modes)
│   ├── Normal mapping
│   └── Material properties
│
├── dependencies/
│   ├── include/
│   │   ├── GLFW/glfw3.h
│   │   ├── glad/glad.h
│   │   └── KHR/khrplatform.h
│   └── library/ (prebuilt libs)
│
├── photo/                  # Texture assets
│   ├── brick.jpg
│   ├── carpet.jpg
│   ├── ceiling.jpg
│   ├── galaxy.avif
│   ├── sun/
│   ├── tile.jpg
│   ├── traffic.jpg
│   ├── wood.avif
│   └── green.jpg
│
├── Makefile               # Build configuration
└── stb_image.h           # Image loading library
```

---

## 🎯 Key Features

### 1. **Cinema Hall Environment**
- **Dimensions:** 28 units wide × 30 units deep × ~10 units tall
- **Architecture:** Professional cinema design with tiered seating
- **Walls:** Brick-textured red walls with theatrical styling
- **Floor:** Dark tiled base with accent patterns
- **Ceiling:** Coffered design with LED lighting arrays
- **Screen:** 16:9 aspect ratio main display (16×9 units)

### 2. **Lobby Corridor System** (`corridor.h`)
- **Location:** Behind popcorn stall front wall
- **Dimensions:** X: [-44, -14] (30 units) × Z: [10, 26] (16 units deep)
- **Components:**
  - Polished beige floor with accent strips
  - Cinema red walls with gold dado rails
  - Decorative pillar pair with rope barrier
  - Three movie poster frames (left wall)
  - Three illuminated menu boards (right wall)
  - 10 overhead pendant lights (2 rows × 5)
  - Wall sconces for ambient lighting
  - Ticket counter with glass partitions & computer terminals
  - Hanging digital display boards
  - "CINEMA" arch signage
  - Gold floor arrows for wayfinding

### 3. **Popcorn Stall**
- **Bounds:** X: [-44, -14] × Z: [-20, 10]
- **Features:**
  - Elegant ticket counter with cream worktop
  - Dark walnut cabinetry and shelving
  - Glass candy display cases
  - Operational prep zone with equipment
  - Double doors with glass panels
  - Hierarchical shelving & product displays
  - Archway entrance with trim

### 4. **Luxe Washroom** (`washroom.h/cpp`)
- **Location:** Behind popcorn stall (Z = -20 to -30)
- **Dimensions:** 30×8×10 units
- **Fixtures:**
  - Multiple toilets with Bezier-surface modeling
  - Wall-mounted sinks with pedestals
  - Bathtub with tile surrounds
  - Shower enclosure with brass fixtures
  - Accent lighting & ventilation fan
  - Animated door with hinge mechanics
  - Elegant tile flooring & wainscoting

### 5. **Lighting System**

#### Multi-Mode Lighting
```
Mode 0: Flat color (no shading)
Mode 1: Raw texture only (no lighting)
Mode 2: Phong + texture blended
Mode 3: Gouraud vertex lighting + texture
```

#### Light Types
- **Directional:** Main cinema spotlight
- **Point Lights:** Distributed LED array
- **Spot Lights:** Focused accent lighting
- **Toggleable Channels:** Ambient, Diffuse, Specular, Emissive

#### Lighting Components (Toggle Keys)
```
1 → Directional Light On/Off
2 → Point Lights On/Off
3 → Spot Light On/Off
5 → Ambient On/Off
6 → Diffuse On/Off
7 → Specular On/Off
8 → Emissive On/Off
```

### 6. **Advanced Rendering Features**

#### Procedural Geometry
- **Sphere:** UV-mapped procedural generation (configurable sectors/stacks)
- **Cone:** Apex-based rendering for traffic cones
- **Cylinder:** Pillar-based rendering (vertical & rotated variants)
- **Cube:** Textured cube with full normal mapping

#### Texture System
- **4 Rendering Modes:** Flat color, raw texture, Phong+texture, Gouraud
- **MipMap Support:** Automatic mipmap generation for distant objects
- **Texture Wrapping:** GL_REPEAT for seamless tiling
- **Filter Modes:** Linear mipmap interpolation for smooth scaling
- **8 Loaded Textures:** Brick, carpet, ceiling, wood, tile, traffic, galaxy, green

#### Camera System
### Camera System
- **Free Look Navigation:** Full 6-DOF movement with keyboard controls
- **Orbit Mode:** Auto-rotating cinematic view around the cinema center
  - Speed: 15°/second
  - Radius: 15 units from center
  - Height: 5 units above ground
- **Top View Mode:** Bird's-eye perspective for layout overview
  - Position: 20 units above ground, directly above center
  - Fixed downward orientation
- **Scene Navigation:** Quick teleport to key locations
  - Corridor: Lobby ticket counter area
  - Washroom: Interior bathroom suite
  - Main Hall: Default starting position
- **Camera Reset:** One-key return to default position/orientation

### 7. **Specialized Rendering**

#### Ceiling LED Lights
- Complex assembly with housing, bezel, diffuser
- Recessed lighting with bloom effects
- Per-frame animation support
- 40+ segmented bezels for photorealism

#### Cinema Seats
- Multi-component assemblies (base, cushion, backrest, armrests)
- Tiered platform seating rows
- Procedural layout generation
- Material variation per row

#### Traffic Cones
- Deep amber-orange body with procedural normals
- White safety band
- Dark base platform
- Used for scene decoration

#### Screen Assembly
- 16×9 main display with frame borders
- Dark surround (1080p equivalent)
- Side support structures
- Optional texture mapping

---

## 🎮 User Interface & Controls

### Navigation
```
W          Move forward
S          Move backward
A          Strafe left
D          Strafe right
E          Move up
Q          Move down
X          Pitch up (look down)
C          Pitch down (look up)
Y          Yaw right (turn right)
H          Yaw left (turn left)
Z          Roll clockwise
V          Roll counter-clockwise
```

### 🎥 Camera Modes
```
O          Orbit Mode — Auto-rotates camera around cinema hall for cinematic view
I          Top View Mode — Bird's-eye view of entire environment
P          Reset Camera — Returns to default position and orientation
```

### 🚪 Scene Navigation
```
R          Enter Corridor — Moves to lobby corridor with ticket counter
J          Enter Interior — Moves into washroom/interior spaces
B          Return to Main Hall — Returns to default starting position
```

### 💡 Lighting Controls
```
1          Toggle directional light
2          Toggle point lights
3          Toggle spot light
5          Toggle ambient component
6          Toggle diffuse component
7          Toggle specular component
8          Toggle emissive component
```

### 🎨 Rendering Modes
```
T          Toggle screen raw texture
F          Toggle floor raw texture
N          Toggle cone raw texture
U          Toggle wall raw texture
```

### 🖥️ Viewport & Scene System
```
4          Toggle washroom ceiling light
G          Open/Close Hall ↔ Stall swing gate
M          Open/Close washroom door
9          Cycle Viewports (Full / Isometric / Top / Front / Inside)
L          Toggle solar system animation pause/play
ESC        Quit application
```

---

## 🛠️ Technical Implementation

### Geometry Generation Pipeline
1. **Sphere Generation** (`generateSphere`)
   - Input: radius, sectors (longitude), stacks (latitude)
   - Output: Interleaved vertex data (position, normal, texcoord)
   - Used for: Planets, lights, decorative spheres

2. **Cone Generation** (`generateCone`)
   - Input: radius, height, sectors
   - Output: Apex-based cone with triangulated sides & cap
   - Used for: Traffic cones, architectural elements

3. **Cylinder Generation** (`generateCylinder`)
   - Input: segment count (around circumference)
   - Output: Interleaved vertices with caps & sides
   - Used for: Pillars, railings, fixtures

4. **Cube Setup** (`setupTexturedCube`)
   - Pre-computed 24 vertices (per-face normals)
   - 36-index element buffer
   - Used for: Walls, floors, boxes, signage

### Lighting Model
```glsl
// Phong Illumination
L = Ambient + Diffuse + Specular
  = Ka·Ia + Kd·Id·(N·L) + Ks·Is·(R·V)^alpha

Where:
  Ka, Kd, Ks = Material coefficients
  Ia, Id, Is = Light intensities
  N = Surface normal
  L = Light direction
  R = Reflected light
  V = View direction
  alpha = Shininess exponent
```

### Coordinate Systems
- **World Space:** Cinema hall origin at (0, 0, 0)
- **Corridor Space:** Relative to corridor bounds (X_LO/X_HI, Z_LO/Z_HI)
- **Camera Space:** Computed via view matrix
- **Screen Space:** Perspective projection to 2D viewport

### Viewport Rendering
- **Primary Viewport:** Full screen main scene
- **Split Viewport:** Side-by-side comparison
- **Cycling:** Via key press (supports 3+ configurations)

---

## 🎨 Color & Material Palette

### Dominant Colors
```cpp
Cinema Red:        RGB(147, 25, 26)  - Primary wall color
Warm Beige:        RGB(210, 215, 209) - Floor base
Polished Pewter:   RGB(210, 205, 190) - Accent trim
Dark Walnut:       RGB(51, 36, 20)   - Furniture
Gold Accent:       RGB(201, 168, 76) - Decorative trim
Screen Blue:       RGB(28, 56, 102)  - Display surface
Warm White:        RGB(255, 254, 245) - Ceiling/diffuser
Cinema Red Dark:   RGB(107, 14, 15)  - Shadow tone
```

---

## 🔧 Recent Development History

### Phase 1: Fractal Tree Integration
- Adapted friend's fractal tree code with matrix transforms
- Implemented barrel trunks + cone leaves with 3-branch logic
- Integrated into main scene rendering

### Phase 2: Texture Removal
- Removed textures from VIP sofa, staircase, floor
- Changed to flat color rendering (mode 0)
- 6 total modifications completed

### Phase 3: Corridor Integration (3-Step Process)
1. Created `corridor.h` header with full geometry
2. Called `initCorridor()` post-OpenGL initialization
3. Invoked `drawCorridor()` inside `renderScene()`
- Result: 902-line modular system with no redefinition errors

### Phase 4: Coordinate System Documentation
- Documented X/Y/Z bounds rationale
- Explained alignment with popcorn stall walls
- Corridor X bounds: [-44, -14] matches ST_X_MIN/ST_X_MAX

### Phase 5: Corridor Repositioning
- Updated corridor X bounds from [-14, 14] to [-44, -14]
- Aligned corridor with popcorn stall left/right walls
- Proportional spacing maintains visual coherence

### Phase 6: Comprehensive Prop Refactoring
- Audited 900+ lines of corridor code
- Identified hardcoded absolute world-space positions
- Replaced with computed corridor-relative offsets
- Added 8 derived layout helper constants:
  - `CARPET_CX` (one-third from left wall)
  - `PILLAR_INSET/LX/RX/Z` (symmetric pillars)
  - `LIGHT_ROW_L/R` (symmetric pendant rows)
- Updated 9 sub-draw functions for proportional positioning
- Result: All props auto-cascade when corridor bounds change

### Current Phase: Texture Cleanup
- Removed popcorn stall textures (6 instances)
- Removed washroom wall textures (4 instances)
- Washroom floor texture removed
- Project maintains clean flat-color aesthetic in target areas

---

## 📊 Code Statistics

| Component | Lines | Purpose |
|-----------|-------|---------|
| main.cpp | 2,363 | Core engine |
| corridor.h | 913 | Lobby corridor |
| washroom.cpp | 521 | Bathroom fixtures |
| fragment_shader.glsl | ~100 | Lighting & texture |
| vertex_shader.glsl | ~80 | Transform pipeline |
| **Total** | **~3,977** | Full application |

---

## 🚀 Compilation & Execution

### Build
```bash
make clean && make
```

### Run
```bash
make run
# or
./cinema
```

### Expected Output
```
Loaded texture: photo/brick.jpg (1280x853)
Loaded texture: photo/carpet.jpg (1200x673)
Loaded texture: photo/ceiling.jpg (1280x960)
Loaded texture: photo/wood.avif (1280x960)
Loaded texture: photo/tile.jpg (1024x1024)
Loaded texture: photo/traffic.jpg (256x256)
Loaded texture: photo/galaxy.avif (1024x1024)
Loaded texture: photo/green.jpg (512x512)
[... OpenGL context initialized ...]
```

**Exit Code:** 0 (Success)

---

## 🎓 Learning Outcomes & Best Practices Demonstrated

### Graphics Programming
- ✅ Phong illumination model implementation
- ✅ Multi-light rendering (directional, point, spot)
- ✅ Procedural geometry generation
- ✅ Normal mapping & tangent space calculations
- ✅ Texture mapping with multiple blend modes
- ✅ Viewport & projection transformations
- ✅ Shader pipeline management

### Software Architecture
- ✅ Modular header-based design (corridor.h)
- ✅ Proportional layout systems (auto-scaling)
- ✅ Derived constant pattern (eliminate hardcoding)
- ✅ Clear separation of concerns
- ✅ Forward-declaration management
- ✅ Namespace organization

### C++ Modern Features
- ✅ C++17 standard compliance
- ✅ GLM vector/matrix mathematics
- ✅ STL containers (vector, array)
- ✅ Lambda functions for parameter passing
- ✅ Scope-based resource management

### Performance Optimization
- ✅ Static geometry buffering (VAO/VBO/EBO)
- ✅ Mipmap generation for texture filtering
- ✅ Clang++ -O2 optimization flag
- ✅ Efficient draw call batching
- ✅ Proportional layout (reduces redundant updates)

---

## 🔮 Future Enhancement Opportunities

1. **Lighting Enhancements**
   - Shadow mapping implementation
   - Ambient occlusion
   - Dynamic light flicker animation

2. **Interactive Features**
   - Mouse-based camera control
   - Pick/select geometry
   - Real-time property editing UI

3. **Advanced Geometry**
   - Bump mapping on walls
   - Parallax occlusion mapping
   - Skeletal animation for characters

4. **Physics Integration**
   - Simple collision detection
   - Object physics simulation
   - Camera constraint zones

5. **Performance & Scale**
   - Instanced rendering for seats
   - Frustum culling optimization
   - LOD system for distant props

6. **Content Expansion**
   - Movie posters with custom imagery
   - Digital signage with text rendering
   - Sound spatialization system

---

## 📝 File Cross-References

- [SHAPES_REFERENCE.md](SHAPES_REFERENCE.md) — Complete geometry generation & draw helper documentation
- [vertex_shader.glsl](vertex_shader.glsl) — Transformation & normal calculation pipeline
- [fragment_shader.glsl](fragment_shader.glsl) — Phong lighting & texture blending
- [corridor.h](corridor.h) — Proportional layout constants & derived helpers
- [washroom.h/cpp](washroom.h) — Bezier surface & animation systems

---

## 🎬 Conclusion

This project represents a **professional-grade 3D graphics application** demonstrating:
- **Complete OpenGL 3.3+ pipeline** from buffer setup to screen rendering
- **Sophisticated lighting model** with multi-light support
- **Modular architecture** enabling independent development of major systems
- **Best practices in C++ graphics programming** with modern language features
- **Production-quality rendering** of a complex architectural environment

The cinema hall environment serves as both a **portfolio piece** and a **technical foundation** for further graphics research and development.

---

**Last Updated:** April 12, 2026
**Status:** ✅ Stable & Fully Functional
**Compilation:** 0 Errors | 0 Warnings
