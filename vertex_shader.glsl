#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoord;

out vec3 FragPos;
out vec3 Normal;
out vec2 TexCoord;
out vec3 VertexLitColor;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform vec3 objectColor;
uniform vec3 viewPos;

uniform bool directionalOn;
uniform bool pointLightsOn;
uniform bool spotLightOn;
uniform bool ambientOn;
uniform bool diffuseOn;
uniform bool specularOn;
uniform bool emissiveOn;
uniform vec3 emissiveColor;

uniform vec3 dirLightDir;
uniform vec3 dirLightColor;
uniform vec3 pointLightPos[4];
uniform vec3 pointLightColor[4];
uniform vec3 spotLightPos;
uniform vec3 spotLightDir;
uniform vec3 spotLightColor;
uniform float spotCutOff;
// FIX 2: outer cutoff for Gouraud path too
uniform float spotOuterCutOff;
// FIX 4: attenuation uniforms
uniform float spotConstant, spotLinear, spotQuadratic;

vec3 calcDirectionalLight(vec3 normal, vec3 viewDir) {
    vec3 lightDir = normalize(-dirLightDir);
    vec3 ambient = ambientOn ? 0.4 * dirLightColor : vec3(0.0);
    vec3 diffuse = vec3(0.0);
    if (diffuseOn) {
        float diff = max(dot(normal, lightDir), 0.0);
        diffuse = 0.6 * diff * dirLightColor;
    }
    vec3 specular = vec3(0.0);
    if (specularOn) {
        vec3 reflectDir = reflect(-lightDir, normal);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
        specular = 0.3 * spec * dirLightColor;
    }
    return ambient + diffuse + specular;
}

vec3 calcPointLight(vec3 lightPos, vec3 lightColor, vec3 normal, vec3 fragPos, vec3 viewDir) {
    vec3 lightDir = normalize(lightPos - fragPos);
    float distance = length(lightPos - fragPos);
    float attenuation = 1.0 / (1.0 + 0.07 * distance + 0.017 * distance * distance);
    vec3 ambient = ambientOn ? 0.3 * lightColor : vec3(0.0);
    vec3 diffuse = vec3(0.0);
    if (diffuseOn) {
        float diff = max(dot(normal, lightDir), 0.0);
        diffuse = 0.8 * diff * lightColor;
    }
    vec3 specular = vec3(0.0);
    if (specularOn) {
        vec3 reflectDir = reflect(-lightDir, normal);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
        specular = 0.5 * spec * lightColor;
    }
    return (ambient + diffuse + specular) * attenuation;
}

vec3 calcSpotLight(vec3 normal, vec3 fragPos, vec3 viewDir) {
    vec3 lightDir = normalize(spotLightPos - fragPos);
    float distance = length(spotLightPos - fragPos);
    
    // FIX 4: use passed-in attenuation coefficients
    float attenuation = 1.0 / (spotConstant + spotLinear * distance
                                             + spotQuadratic * distance * distance);
    
    float theta = dot(lightDir, normalize(-spotLightDir));
    
    // FIX 1 + 2: proper two-cutoff soft falloff
    float epsilon   = spotCutOff - spotOuterCutOff;
    float intensity = clamp((theta - spotOuterCutOff) / epsilon, 0.0, 1.0);

    vec3 ambient = vec3(0.0);
    if (ambientOn) {
        ambient = 0.1 * spotLightColor * attenuation * intensity;
    }
    
    vec3 diffuse = vec3(0.0);
    if (diffuseOn) {
        float diff = max(dot(normal, lightDir), 0.0);
        diffuse = 1.5 * diff * spotLightColor;
    }
    
    vec3 specular = vec3(0.0);
    if (specularOn) {
        vec3 reflectDir = reflect(-lightDir, normal);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), 64.0);
        specular = 1.0 * spec * spotLightColor;
    }
    
    return (ambient + diffuse + specular) * attenuation * intensity;
}

void main() {
    FragPos = vec3(model * vec4(aPos, 1.0));
    Normal = mat3(transpose(inverse(model))) * aNormal;
    TexCoord = aTexCoord;

    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 lit = vec3(0.05);
    if (directionalOn) lit += calcDirectionalLight(norm, viewDir);
    if (pointLightsOn) {
        for (int i = 0; i < 4; i++)  // FIX 3: loop to 4
            lit += calcPointLight(pointLightPos[i], pointLightColor[i], norm, FragPos, viewDir);
    }
    if (spotLightOn) lit += calcSpotLight(norm, FragPos, viewDir);
    if (emissiveOn)  lit += emissiveColor;
    VertexLitColor = lit * objectColor;

    gl_Position = projection * view * vec4(FragPos, 1.0);
}
