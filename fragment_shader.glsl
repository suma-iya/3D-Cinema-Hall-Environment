#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoord;
in vec3 VertexLitColor;

uniform vec3 objectColor;
uniform vec3 viewPos;
uniform sampler2D texture1;
uniform int useTexture; // 0=flat, 1=raw texture, 2=frag phong textured, 3=vertex-lit textured

// Light toggles
uniform bool directionalOn;
uniform bool pointLightsOn;
uniform bool spotLightOn;

// Light component toggles
uniform bool ambientOn;
uniform bool diffuseOn;
uniform bool specularOn;

// Directional light
uniform vec3 dirLightDir;
uniform vec3 dirLightColor;

// Point lights (4 lights) - FIX 3: array size matches C++
uniform vec3 pointLightPos[4];
uniform vec3 pointLightColor[4];

// Spotlight
uniform vec3 spotLightPos;
uniform vec3 spotLightDir;
uniform vec3 spotLightColor;
uniform float spotCutOff;
// FIX 2: add the outer cutoff uniform
uniform float spotOuterCutOff;
// FIX 4: read the attenuation uniforms you already pass from C++
uniform float spotConstant;
uniform float spotLinear;
uniform float spotQuadratic;

// Emissive light
uniform bool emissiveOn;
uniform vec3 emissiveColor;

vec3 CalcDirectionalLight(vec3 normal, vec3 viewDir)
{
    vec3 lightDir = normalize(-dirLightDir);
    
    // Ambient
    vec3 ambient = vec3(0.0);
    if (ambientOn) {
        ambient = 0.4 * dirLightColor;
    }
    
    // Diffuse
    vec3 diffuse = vec3(0.0);
    if (diffuseOn) {
        float diff = max(dot(normal, lightDir), 0.0);
        diffuse = 0.6 * diff * dirLightColor;
    }
    
    // Specular
    vec3 specular = vec3(0.0);
    if (specularOn) {
        vec3 reflectDir = reflect(-lightDir, normal);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
        specular = 0.3 * spec * dirLightColor;
    }
    
    return (ambient + diffuse + specular);
}

vec3 CalcPointLight(vec3 lightPos, vec3 lightColor, vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(lightPos - fragPos);
    float distance = length(lightPos - fragPos);
    float attenuation = 1.0 / (1.0 + 0.07 * distance + 0.017 * distance * distance);
    
    // Ambient
    vec3 ambient = vec3(0.0);
    if (ambientOn) {
        ambient = 0.3 * lightColor;
    }
    
    // Diffuse
    vec3 diffuse = vec3(0.0);
    if (diffuseOn) {
        float diff = max(dot(normal, lightDir), 0.0);
        diffuse = 0.8 * diff * lightColor;
    }
    
    // Specular
    vec3 specular = vec3(0.0);
    if (specularOn) {
        vec3 reflectDir = reflect(-lightDir, normal);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
        specular = 0.5 * spec * lightColor;
    }
    
    return (ambient + diffuse + specular) * attenuation;
}

vec3 CalcSpotLight(vec3 normal, vec3 fragPos, vec3 viewDir)
{
    vec3 lightDir = normalize(spotLightPos - fragPos);
    float distance = length(spotLightPos - fragPos);
    
    // FIX 4: use passed-in attenuation coefficients
    float attenuation = 1.0 / (spotConstant
                              + spotLinear    * distance
                              + spotQuadratic * distance * distance);
    
    // Spotlight intensity
    float theta = dot(lightDir, normalize(-spotLightDir));
    
    // FIX 1 + 2: proper two-cutoff soft falloff
    // epsilon is the angular width of the penumbra ring (always > 0)
    float epsilon   = spotCutOff - spotOuterCutOff;
    // intensity is 1 in the hot centre, 0 outside the outer cone, smooth between
    float intensity = clamp((theta - spotOuterCutOff) / epsilon, 0.0, 1.0);
    
    // FIX 5: ambient also respects attenuation and intensity
    vec3 ambient = vec3(0.0);
    if (ambientOn) {
        ambient = 0.1 * spotLightColor * attenuation * intensity;
    }
    
    // Diffuse
    vec3 diffuse = vec3(0.0);
    if (diffuseOn) {
        float diff = max(dot(normal, lightDir), 0.0);
        diffuse = 1.5 * diff * spotLightColor;
    }
    
    // Specular
    vec3 specular = vec3(0.0);
    if (specularOn) {
        vec3 reflectDir = reflect(-lightDir, normal);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), 64.0);
        specular = 1.0 * spec * spotLightColor;
    }
    
    return (ambient + diffuse + specular) * attenuation * intensity;
}

void main()
{
    vec3 texColor = texture(texture1, TexCoord).rgb;

    if (useTexture == 1) {
        FragColor = vec4(texColor, 1.0);
        return;
    }
    if (useTexture == 3) {
        FragColor = vec4(VertexLitColor * texColor, 1.0);
        return;
    }

    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    
    // Base ambient light (always present, very dim)
    vec3 result = vec3(0.05);
    
    // Directional light
    if (directionalOn) {
        result += CalcDirectionalLight(norm, viewDir);
    }
    
    // Point lights
    if (pointLightsOn) {
        for(int i = 0; i < 4; i++) {  // FIX 3: loop to 4
            result += CalcPointLight(pointLightPos[i], pointLightColor[i], norm, FragPos, viewDir);
        }
    }
    
    // Spotlight
    if (spotLightOn) {
        result += CalcSpotLight(norm, FragPos, viewDir);
    }
    
    // Emissive
    if (emissiveOn) {
        result += emissiveColor;
    }
    
    // Apply to object color
    vec3 baseColor = objectColor;
    if (useTexture == 2) {
        // Blend material tint with sampled texture for textured fragment lighting.
        baseColor = texColor * objectColor;
    }
    vec3 finalColor = result * baseColor;
    
    FragColor = vec4(finalColor, 1.0);
}
