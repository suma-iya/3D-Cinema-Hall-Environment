# Shape & Geometry Reference Guide

## Overview
This document contains all shape-related code from your cinema project, including geometry generation, setup, and drawing functions.

---

## 1. GEOMETRY BUFFERS & GLOBAL VARIABLES

```cpp
// Sphere geometry
std::vector<float>        sphereVertices;
std::vector<unsigned int> sphereIndices;
unsigned int sphereVAO, sphereVBO, sphereEBO;

// Cone geometry
std::vector<float>        coneVertices;
std::vector<unsigned int> coneIndices;
unsigned int coneVAO, coneVBO, coneEBO;

// Cylinder geometry
std::vector<float> cylVertices;
unsigned int cylVAO2, cylVBO2;
int cylCount2 = 0;

// Cube geometry (textured)
unsigned int texCubeVAO, texCubeVBO, texCubeEBO;
```

---

## 2. TEXTURED CUBE SETUP

```cpp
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
```

---

## 3. SPHERE GENERATION

```cpp
void generateSphere(float radius, int sectors, int stacks){
    sphereVertices.clear(); 
    sphereIndices.clear();
    float sStep = 2.f * 3.14159265f / sectors, 
          tStep = 3.14159265f / stacks, 
          inv = 1.f / radius;
    
    for(int i = 0; i <= stacks; ++i){
        float ta = 3.14159265f / 2.f - i * tStep, 
              xy = radius * cosf(ta), 
              z = radius * sinf(ta);
        for(int j = 0; j <= sectors; ++j){
            float sa = j * sStep, 
                  x = xy * cosf(sa), 
                  y = xy * sinf(sa);
            sphereVertices.insert(sphereVertices.end(), {
                x, z, y, 
                x * inv, z * inv, y * inv, 
                (float)j / sectors, (float)i / stacks
            });
        }
    }
    for(int i = 0; i < stacks; ++i){
        int k1 = i * (sectors + 1), k2 = k1 + sectors + 1;
        for(int j = 0; j < sectors; ++j, ++k1, ++k2){
            if(i != 0)        
                sphereIndices.insert(sphereIndices.end(), {(unsigned)k1, (unsigned)k2, (unsigned)k1 + 1});
            if(i != stacks - 1) 
                sphereIndices.insert(sphereIndices.end(), {(unsigned)k1 + 1, (unsigned)k2, (unsigned)k2 + 1});
        }
    }
}

void setupSphereBuffers(){
    glGenVertexArrays(1, &sphereVAO); glGenBuffers(1, &sphereVBO); glGenBuffers(1, &sphereEBO);
    glBindVertexArray(sphereVAO);
    glBindBuffer(GL_ARRAY_BUFFER, sphereVBO);
    glBufferData(GL_ARRAY_BUFFER, sphereVertices.size() * sizeof(float), &sphereVertices[0], GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, sphereEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sphereIndices.size() * sizeof(unsigned int), &sphereIndices[0], GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);                
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float))); 
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float))); 
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}
```

---

## 4. CONE GENERATION

```cpp
void generateCone(float radius, float height, int sectors){
    coneVertices.clear(); 
    coneIndices.clear();
    float step = 2.f * 3.14159265f / sectors;
    float sl = sqrtf(radius * radius + height * height), 
          nby = radius / sl, 
          nLen = height / sl;
    
    // Apex
    coneVertices.insert(coneVertices.end(), {0, height, 0, 0, 1, 0, 0.5f, 1.0f});
    
    // Base vertices
    for(int i = 0; i <= sectors; ++i){
        float a = i * step, 
              x = radius * cosf(a), 
              z = radius * sinf(a);
        coneVertices.insert(coneVertices.end(), {
            x, 0, z, 
            cosf(a) * nLen, nby, sinf(a) * nLen, 
            (float)i / sectors, 0.f
        });
    }
    
    // Side faces
    for(int i = 1; i <= sectors; ++i)
        coneIndices.insert(coneIndices.end(), {0, (unsigned)i, (unsigned)i + 1});
    
    // Bottom cap
    int bc = (int)(coneVertices.size() / 8);
    coneVertices.insert(coneVertices.end(), {0, 0, 0, 0, -1, 0, 0.5f, 0.5f});
    for(int i = 1; i <= sectors; ++i)
        coneIndices.insert(coneIndices.end(), {(unsigned)bc, (unsigned)i + 1, (unsigned)i});
}

void setupConeBuffers(){
    glGenVertexArrays(1, &coneVAO); glGenBuffers(1, &coneVBO); glGenBuffers(1, &coneEBO);
    glBindVertexArray(coneVAO);
    glBindBuffer(GL_ARRAY_BUFFER, coneVBO);
    glBufferData(GL_ARRAY_BUFFER, coneVertices.size() * sizeof(float), &coneVertices[0], GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, coneEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, coneIndices.size() * sizeof(unsigned int), &coneIndices[0], GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);                
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float))); 
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float))); 
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}
```

---

## 5. CYLINDER GENERATION

```cpp
void generateCylinder(int segs){
    cylVertices.clear();
    const float r = 0.5f, h = 1.0f, PI = 3.14159265f;
    for(int i = 0; i < segs; ++i){
        float t0 = 2.f * PI * (float)i / segs, 
              t1 = 2.f * PI * (float)(i + 1) / segs;
        float x0 = r * cosf(t0), z0 = r * sinf(t0), 
              x1 = r * cosf(t1), z1 = r * sinf(t1);
        float u0 = (float)i / segs, u1 = (float)(i + 1) / segs;
        
        auto push = [&](float x, float y, float z, float nx, float ny, float nz, float u, float v){
            cylVertices.insert(cylVertices.end(), {x, y, z, nx, ny, nz, u, v});
        };
        
        // Side surface
        push(x0, -h / 2, z0, x0, 0, z0, u0, 0); 
        push(x1, -h / 2, z1, x1, 0, z1, u1, 0);
        push(x0,  h / 2, z0, x0, 0, z0, u0, 1); 
        push(x1, -h / 2, z1, x1, 0, z1, u1, 0);
        push(x1,  h / 2, z1, x1, 0, z1, u1, 1); 
        push(x0,  h / 2, z0, x0, 0, z0, u0, 1);
        
        // Top cap
        push(0,  h / 2, 0, 0, 1, 0, 0.5f, 0.5f);
        push(x0, h / 2, z0, 0, 1, 0, 0.5f + x0 * 0.5f, 0.5f + z0 * 0.5f);
        push(x1, h / 2, z1, 0, 1, 0, 0.5f + x1 * 0.5f, 0.5f + z1 * 0.5f);
        
        // Bottom cap
        push(0, -h / 2, 0, 0, -1, 0, 0.5f, 0.5f);
        push(x1, -h / 2, z1, 0, -1, 0, 0.5f + x1 * 0.5f, 0.5f + z1 * 0.5f);
        push(x0, -h / 2, z0, 0, -1, 0, 0.5f + x0 * 0.5f, 0.5f + z0 * 0.5f);
    }
    cylCount2 = (int)(cylVertices.size() / 8);
}

void setupCylinderBuffers(){
    glGenVertexArrays(1, &cylVAO2); glGenBuffers(1, &cylVBO2);
    glBindVertexArray(cylVAO2);
    glBindBuffer(GL_ARRAY_BUFFER, cylVBO2);
    glBufferData(GL_ARRAY_BUFFER, cylVertices.size() * sizeof(float), cylVertices.data(), GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);                
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float))); 
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(6 * sizeof(float))); 
    glEnableVertexAttribArray(2);
    glBindVertexArray(0);
}
```

---

## 6. DRAW HELPER FUNCTIONS

### Texture Binding
```cpp
inline void bindTex(unsigned int sp, unsigned int tex, int mode){
    glUniform1i(glGetUniformLocation(sp,"useTexture"), mode);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, tex);
    glUniform1i(glGetUniformLocation(sp,"texture1"), 0);
}
```

### Draw Textured Cube
```cpp
void drawTexCube(unsigned int sp, glm::mat4 view, glm::mat4 proj,
                 float x, float y, float z, float sx, float sy, float sz,
                 glm::vec3 color, unsigned int tex = 0, int mode = 0,
                 float angle = 0.f, glm::vec3 axis = {0, 1, 0}){
    glm::mat4 model = glm::translate(glm::mat4(1), {x, y, z});
    if(angle != 0) model = myRotate(model, angle, axis);
    model = glm::scale(model, {sx, sy, sz});
    glUniformMatrix4fv(glGetUniformLocation(sp,"model"),      1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sp,"view"),       1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sp,"projection"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniform3fv(glGetUniformLocation(sp,"objectColor"), 1, glm::value_ptr(color));
    bindTex(sp, tex, mode);
    glBindVertexArray(texCubeVAO); 
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
}
```

### Draw Cube (Flat Color)
```cpp
void drawCube(unsigned int VAO, unsigned int sp, glm::mat4 view, glm::mat4 proj,
              float x, float y, float z, float sx, float sy, float sz,
              glm::vec3 color, float angle = 0.f, glm::vec3 axis = {0, 1, 0}){
    glm::mat4 model = glm::translate(glm::mat4(1), {x, y, z});
    if(angle != 0) model = myRotate(model, angle, axis);
    model = glm::scale(model, {sx, sy, sz});
    glUniformMatrix4fv(glGetUniformLocation(sp,"model"),      1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sp,"view"),       1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sp,"projection"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniform3fv(glGetUniformLocation(sp,"objectColor"), 1, glm::value_ptr(color));
    glUniform1i(glGetUniformLocation(sp,"useTexture"), 0);
    glBindVertexArray(VAO); 
    glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0);
}
```

### Draw Scaled Sphere
```cpp
void drawSphereScaled(unsigned int sp, glm::mat4 view, glm::mat4 proj,
                      float x, float y, float z, float sx, float sy, float sz,
                      glm::vec3 color, unsigned int tex = 0, int mode = 0){
    glm::mat4 model = glm::scale(glm::translate(glm::mat4(1), {x, y, z}), {sx, sy, sz});
    glUniformMatrix4fv(glGetUniformLocation(sp,"model"),      1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sp,"view"),       1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sp,"projection"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniform3fv(glGetUniformLocation(sp,"objectColor"), 1, glm::value_ptr(color));
    bindTex(sp, tex, mode);
    glBindVertexArray(sphereVAO);
    glDrawElements(GL_TRIANGLES, (int)sphereIndices.size(), GL_UNSIGNED_INT, 0);
}
```

### Draw Sphere (Uniform Scale)
```cpp
void drawSphere(unsigned int sp, glm::mat4 view, glm::mat4 proj,
                float x, float y, float z, float r, glm::vec3 color){
    drawSphereScaled(sp, view, proj, x, y, z, r, r, r, color, 0, 0);
}
```

### Draw Pillow Cylinder (Rotated)
```cpp
void drawPillowCylinder(unsigned int sp, glm::mat4 view, glm::mat4 proj,
                        float cx, float cy, float cz,
                        float diameter, float length, glm::vec3 color,
                        unsigned int tex = 0, int mode = 0){
    glm::mat4 model = glm::translate(glm::mat4(1.f), {cx, cy, cz});
    model = glm::rotate(model, glm::radians(90.f), {0.f, 0.f, 1.f});
    model = glm::scale(model, {diameter, length, diameter});
    glUniformMatrix4fv(glGetUniformLocation(sp,"model"),      1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sp,"view"),       1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sp,"projection"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniform3fv(glGetUniformLocation(sp,"objectColor"), 1, glm::value_ptr(color));
    bindTex(sp, tex, mode);
    glBindVertexArray(cylVAO2); 
    glDrawArrays(GL_TRIANGLES, 0, cylCount2);
}
```

### Draw Cylinder Upright
```cpp
void drawCylinderUpright(unsigned int sp, glm::mat4 view, glm::mat4 proj,
                         float cx, float cy, float cz,
                         float diameter, float height, glm::vec3 color,
                         unsigned int tex = 0, int mode = 0){
    glm::mat4 model = glm::translate(glm::mat4(1.f), {cx, cy, cz});
    model = glm::scale(model, {diameter, height, diameter});
    glUniformMatrix4fv(glGetUniformLocation(sp,"model"),      1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sp,"view"),       1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sp,"projection"), 1, GL_FALSE, glm::value_ptr(proj));
    glUniform3fv(glGetUniformLocation(sp,"objectColor"), 1, glm::value_ptr(color));
    bindTex(sp, tex, mode);
    glBindVertexArray(cylVAO2); 
    glDrawArrays(GL_TRIANGLES, 0, cylCount2);
}
```

### Draw Traffic Cone
```cpp
void drawTrafficCone(unsigned int VAO, unsigned int sp, glm::mat4 view, glm::mat4 proj,
                     float x, float z, float baseY = 0.f){
    int coneBodyMode = coneRawTex ? 1 : 2;
    glm::mat4 model = glm::scale(glm::translate(glm::mat4(1.f), {x, baseY, z}), {0.18f, 0.55f, 0.18f});
    glUniformMatrix4fv(glGetUniformLocation(sp,"model"),      1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sp,"view"),       1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sp,"projection"), 1, GL_FALSE, glm::value_ptr(proj));
    
    // Cone body: deep amber-orange
    glUniform3f(glGetUniformLocation(sp,"objectColor"), 0.847f, 0.318f, 0.059f);
    bindTex(sp, tex_traffic, coneBodyMode);
    glBindVertexArray(coneVAO);
    glDrawElements(GL_TRIANGLES, (int)coneIndices.size(), GL_UNSIGNED_INT, 0);
    
    // White band
    model = glm::scale(glm::translate(glm::mat4(1.f), {x, baseY + 0.18f, z}), {0.13f, 0.06f, 0.13f});
    glUniformMatrix4fv(glGetUniformLocation(sp,"model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniform3f(glGetUniformLocation(sp,"objectColor"), 0.949f, 0.945f, 0.933f);
    bindTex(sp, tex_traffic, 1);
    glBindVertexArray(coneVAO);
    glDrawElements(GL_TRIANGLES, (int)coneIndices.size(), GL_UNSIGNED_INT, 0);
    
    // Base
    drawCube(VAO, sp, view, proj, x, baseY + 0.04f, z, 0.24f, 0.08f, 0.24f, {0.094f, 0.086f, 0.082f});
}
```

---

## 7. SPECIALIZED SHAPES

### Draw Ceiling LED Light
```cpp
void drawCeilingLEDLight(unsigned int sp, glm::mat4 view, glm::mat4 proj,
                         float cx, float cy, float cz, float panelRadius)
{
    // Material palette
    glm::vec3 housingOuter {0.220f, 0.218f, 0.212f};  // dark gunmetal
    glm::vec3 housingInner {0.310f, 0.306f, 0.298f};  // lighter inner
    glm::vec3 bezelRing    {0.480f, 0.472f, 0.455f};  // polished pewter
    glm::vec3 diffuserOuter{0.880f, 0.862f, 0.820f};  // warm off-white
    glm::vec3 diffuserMid  {0.968f, 0.952f, 0.900f};  // bright body
    glm::vec3 hotSpot      {1.000f, 0.992f, 0.960f};  // near-white hot
    glm::vec3 glowHalo     {0.996f, 0.960f, 0.820f};  // amber halo
    glm::vec3 ceilingBloom {0.980f, 0.945f, 0.780f};  // soft bloom

    const float houseH   = 0.28f;
    const float bezelH   = 0.08f;
    const float diffH    = 0.06f;
    const float housingR = panelRadius + 0.30f;

    // 1. Recessed housing (dark outer shell)
    drawSphereScaled(sp, view, proj,
        cx, cy, cz,
        housingR, houseH, housingR, housingOuter);

    // 2. Inner housing (slightly inset, lighter)
    drawSphereScaled(sp, view, proj,
        cx, cy - houseH * 0.15f, cz,
        panelRadius + 0.14f, houseH * 0.85f, panelRadius + 0.14f, housingInner);

    // 3. Polished bezel ring (segmented for faceted look)
    const int bezelSegs = 40;
    for (int i = 0; i < bezelSegs; ++i) {
        float a = (float)i / bezelSegs * 2.f * 3.14159265f;
        float bx = cx + (panelRadius + 0.10f) * cosf(a);
        float bz = cz + (panelRadius + 0.10f) * sinf(a);
        drawSphereScaled(sp, view, proj,
            bx, cy - houseH * 0.05f, bz,
            0.08f, houseH * 0.2f, 0.08f, bezelRing);
    }
    // ... (continues with diffuser rings, light pools, etc.)
}
```

---

## 8. COMPOSITE SCENE DRAWING

### Draw Floor
```cpp
void drawFloor(unsigned int V, unsigned int sp, glm::mat4 v, glm::mat4 p){
    drawTexCube(sp, v, p, 0, -0.1f, 0, 28, 0.1f, 30, {0.082f, 0.071f, 0.094f}, 0, 0);
}
```

### Draw Walls
```cpp
void drawWalls(unsigned int V, unsigned int sp, glm::mat4 v, glm::mat4 p){
    glm::vec3 wc{0.580f, 0.098f, 0.102f};  // cinema red
    unsigned int wTex = tex_brick;
    int wallMode = 2;
    
    drawTexCube(sp, v, p,  0.f,  5.f, -15.f,  28,   10, 0.2f, wc, wTex, wallMode);
    drawTexCube(sp, v, p, 14.f,  5.f,   0.f, 0.2f,  10,  30,  wc, wTex, wallMode);
    drawTexCube(sp, v, p,-14.f,  5.f,  2.5f, 0.2f,  10, 25.f, wc, wTex, wallMode);
    drawTexCube(sp, v, p,-14.f,  5.f,-14.1f, 0.2f,  10,  2.0f, wc, wTex, wallMode);
    drawTexCube(sp, v, p,-14.f,  6.5f,-11.5f, 0.2f, 7.f, 3.0f, wc, wTex, wallMode);
}
```

### Draw Screen
```cpp
void drawScreen(unsigned int V, unsigned int sp, glm::mat4 v, glm::mat4 p){
    // Screen parameters
    float screenCenterX = 0.f, screenCenterY = 5.f, screenCenterZ = -15.f;
    float screenWidth = 16.0f, screenHeight = 9.0f;
    glm::vec3 frameCol{0.047f, 0.047f, 0.047f};  // black frame
    glm::vec3 screenCol{0.110f, 0.220f, 0.400f}; // screen blue
    float frameThickness = 0.60f;
    
    // Outer frame border
    drawCube(V, sp, v, p, screenCenterX, screenCenterY + screenHeight/2.0f + frameThickness/2.0f, screenCenterZ,
        screenWidth + 2 * frameThickness, frameThickness, frameThickness, frameCol);
    drawCube(V, sp, v, p, screenCenterX, screenCenterY - screenHeight/2.0f - frameThickness/2.0f, screenCenterZ,
        screenWidth + 2 * frameThickness, frameThickness, frameThickness, frameCol);
    drawCube(V, sp, v, p, screenCenterX - screenWidth/2.0f - frameThickness/2.0f, screenCenterY, screenCenterZ,
        frameThickness, screenHeight + 2 * frameThickness, frameThickness, frameCol);
    drawCube(V, sp, v, p, screenCenterX + screenWidth/2.0f + frameThickness/2.0f, screenCenterY, screenCenterZ,
        frameThickness, screenHeight + 2 * frameThickness, frameThickness, frameCol);
    
    // Screen surface
    drawTexCube(sp, v, p, screenCenterX, screenCenterY, screenCenterZ,
        screenWidth, screenHeight, 0.20f, screenCol, 0, 0);
    
    // Side supports
    drawCube(V, sp, v, p, -screenWidth/2.0f - 1.5f, screenCenterY - 1.0f, screenCenterZ - 0.5f,
        0.30f, screenHeight - 2.0f, 0.30f, frameCol);
    drawCube(V, sp, v, p, screenWidth/2.0f + 1.5f, screenCenterY - 1.0f, screenCenterZ - 0.5f,
        0.30f, screenHeight - 2.0f, 0.30f, frameCol);
}
```

### Draw Cinema Seat
```cpp
void drawCinemaSeat(unsigned int V, unsigned int sp,
                    glm::mat4 view, glm::mat4 proj,
                    float cx, float cy, float cz)
{
    // Base platform
    drawTexCube(sp, view, proj,
        cx, cy - SEAT_H * 0.5f, cz,
        1.20f, SEAT_H, 1.20f, seatBase, 0, 0);
    
    // Seat cushion
    drawTexCube(sp, view, proj,
        cx, cy + 0.15f, cz,
        1.00f, 0.30f, 0.90f, seatCushion, 0, 0);
    
    // Backrest
    drawTexCube(sp, view, proj,
        cx, cy + 0.75f, cz + 0.35f,
        1.00f, 0.80f, 0.15f, backrestCol, 0, 0);
    
    // Armrests
    for(float dx : {-0.60f, 0.60f}) {
        drawSphereScaled(sp, view, proj,
            cx + dx, cy + 0.45f, cz - 0.20f,
            0.12f, 0.35f, 0.12f, armrestCol);
    }
    
    // Leg supports
    drawCylinderUpright(sp, view, proj,
        cx - 0.45f, cy - SEAT_H * 0.5f, cz - 0.35f,
        0.08f, SEAT_H * 0.9f, {0.110f, 0.102f, 0.094f}, 0, 0);
    drawCylinderUpright(sp, view, proj,
        cx + 0.45f, cy - SEAT_H * 0.5f, cz - 0.35f,
        0.08f, SEAT_H * 0.9f, {0.110f, 0.102f, 0.094f}, 0, 0);
    // ... (continues with more details)
}
```

---

## 9. TEXTURE LOADING

```cpp
unsigned int loadTexture(const char* path){
    unsigned int id; 
    glGenTextures(1, &id);
    int w, h, ch; 
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &w, &h, &ch, 0);
    if(data){
        GLenum fmt = (ch == 1) ? GL_RED : (ch == 3) ? GL_RGB : GL_RGBA;
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        std::cout << "Loaded texture: " << path << " (" << w << "x" << h << ")\n";
    } else {
        std::cout << "WARNING: texture not found: " << path << " — using flat color\n";
        unsigned char white[] = {255, 255, 255};
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1, 1, 0, GL_RGB, GL_UNSIGNED_BYTE, white);
    }
    stbi_image_free(data); 
    return id;
}
```

---

## Shape Summary

| Shape | Generator | Setup Function | Draw Function | Use Cases |
|-------|-----------|-----------------|---------------|-----------|
| **Cube** | Hardcoded | `setupTexturedCube()` | `drawTexCube()`, `drawCube()` | Walls, floors, boxes, signage |
| **Sphere** | `generateSphere()` | `setupSphereBuffers()` | `drawSphereScaled()`, `drawSphere()` | Planets, lights, decorative elements |
| **Cone** | `generateCone()` | `setupConeBuffers()` | `drawTrafficCone()` | Traffic cones |
| **Cylinder** | `generateCylinder()` | `setupCylinderBuffers()` | `drawCylinderUpright()`, `drawPillowCylinder()` | Pillars, pipes, light fixtures |

---

## Initialization Order

1. `setupTexturedCube()` – Create cube VAO/VBO/EBO
2. `generateSphere()` → `setupSphereBuffers()` – Create sphere geometry
3. `generateCone()` → `setupConeBuffers()` – Create cone geometry
4. `generateCylinder()` → `setupCylinderBuffers()` – Create cylinder geometry
5. All texture `loadTexture()` calls

---

## Key Parameters

- **Sphere**: `radius`, `sectors` (vertical divisions), `stacks` (horizontal divisions)
- **Cone**: `radius`, `height`, `sectors` (circular divisions)
- **Cylinder**: `segs` (number of segments around circumference)
- **All shapes**: Position (x, y, z), scale (sx, sy, sz), color (RGB vec3), texture (optional)

