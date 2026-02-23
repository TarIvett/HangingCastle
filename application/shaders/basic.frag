#version 410 core

in vec3 fPosition;
in vec3 fNormal;
in vec2 fTexCoords;
in vec4 fragPosLightSpace;

out vec4 fColor;

//matrices
uniform mat4 model;
uniform mat4 view;
uniform mat3 normalMatrix;

//directional light - sun/moon
uniform vec3 lightDir;
uniform vec3 lightColor;

// point light - crystal
uniform vec3 pointLightPos;
uniform vec3 pointLightColor;

// spot light - portal
uniform vec3 spotLightPos;
uniform vec3 spotLightDir;
uniform vec3 spotLightColor;

// textures
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform sampler2D shadowMap;

//components
vec3 ambient;
float ambientStrength = 0.2f;
vec3 diffuse;
vec3 specular;
float specularStrength = 0.5f;

//fog
uniform vec3 fogColor;

void computeDirLight()
{
    //compute eye space coordinates
    vec4 fPosEye = view * model * vec4(fPosition, 1.0f);
    vec3 normalEye = normalize(normalMatrix * fNormal);

    //normalize light direction
    vec3 lightDirN = vec3(normalize(view * vec4(lightDir, 0.0f)));

    //compute view direction (in eye coordinates, the viewer is situated at the origin
    vec3 viewDir = normalize(- fPosEye.xyz);

    //compute ambient light
    ambient = ambientStrength * lightColor;

    //compute diffuse light
    diffuse = max(dot(normalEye, lightDirN), 0.0f) * lightColor;

    //compute specular light
    vec3 reflectDir = reflect(-lightDirN, normalEye);
    float specCoeff = pow(max(dot(viewDir, reflectDir), 0.0f), 32);
    specular = specularStrength * specCoeff * lightColor;
}

float shadowCalculation(vec4 fragPosLightSpace)
{
    // Perspective divide
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    
    // Transform to [0,1] range
    projCoords = projCoords * 0.5 + 0.5;
    
    // Get closest depth value from light's perspective
    float closestDepth = texture(shadowMap, projCoords.xy).r;
    
    // Get depth of current fragment from light's perspective
    float currentDepth = projCoords.z;
    
    // Check whether current frag pos is in shadow
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    
    // PCF - Percentage-Closer Filtering for smoother shadows
    for(int x = -1; x <= 1; ++x) {
        for(int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r;
            shadow += currentDepth - 0.005 > pcfDepth ? 1.0 : 0.0;
        }
    }
    shadow /= 9.0;
    
    if(projCoords.z > 1.0)
        shadow = 0.0;
    
    return shadow;
}

vec3 computePointLight(vec3 normal, vec3 viewDir) {
    vec3 lightVec = pointLightPos - fPosition;
    float dist = length(lightVec);
    vec3 lightDirNorm = normalize(lightVec);

    // Attenuation (Fade out over distance)
    float attenuation = 1.0 / (1.0 + 0.045 * dist + 0.0075 * (dist * dist));

    // Shading
    float diff = max(dot(normal, lightDirNorm), 0.0);
    vec3 reflectDir = reflect(-lightDirNorm, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);

    // Combine
    vec3 ambient  = 0.05 * pointLightColor * attenuation; 
    vec3 diffuse  = diff * pointLightColor * attenuation;
    vec3 specular = 0.5 * spec * pointLightColor * attenuation;
    
    return (ambient + diffuse + specular);
}

vec3 computeSpotLight(vec3 normal, vec3 viewDir) {
    vec3 lightDirNorm = normalize(spotLightPos - fPosition);
    
    // Cone logic
    float theta = dot(lightDirNorm, normalize(-spotLightDir));
    float cutOff = cos(radians(50.0f));      // Inner beam width
    float outerCutOff = cos(radians(75.0f)); // Soft outer edge
    float epsilon = cutOff - outerCutOff;
    float intensity = clamp((theta - outerCutOff) / epsilon, 0.0, 1.0);

    // Attenuation
    float dist = length(spotLightPos - fPosition);
    float attenuation = 1.0 / (1.0 + 0.02 * dist + 0.001 * (dist * dist));

    // Shading
    float diff = max(dot(normal, lightDirNorm), 0.0);
    vec3 reflectDir = reflect(-lightDirNorm, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);

    vec3 diffuse  = diff * spotLightColor * intensity * attenuation;
    vec3 specular = spec * spotLightColor * intensity * attenuation;
    
    return (diffuse + specular);
}

void main() 
{
    //ambient lighting
    float ambientStrength = 0.3;
    vec3 ambient = ambientStrength * lightColor;

    //diffuse lighting
    vec3 norm = normalize(fNormal);
    vec3 lightDirNorm = normalize(lightDir);
    float diff = max(dot(norm, lightDirNorm), 0.0);
    vec3 diffuse = diff * lightColor;

    //specular lighting
    float specularStrength = 0.5;
    vec3 viewDir = normalize(-fPosition);
    vec3 reflectDir = reflect(-lightDirNorm, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32.0);
    vec3 specular = specularStrength * spec * lightColor;

    // Shadow calculation
    float shadow = shadowCalculation(fragPosLightSpace);

    //compute final vertex color
    vec3 lighting = (ambient + (1.0 - shadow) * (diffuse + specular));

    // point light - crystal
    vec3 pointLight = computePointLight(norm, viewDir);

    // spot light - portal
    vec3 spotLight = computeSpotLight(norm, viewDir);

    vec3 totalLighting = lighting + pointLight + spotLight;

    vec3 color = texture(diffuseTexture, fTexCoords).rgb * totalLighting;

    // Define the Fog Zone (Vertical limits)
    // -100.0 is deep in the void (full fog)
    // -20.0 is just below your island/castle (clear)
    float lowerLimit = -100.0f; 
    float upperLimit = -20.0f;

    // crate the vertical fog gradient: 1.0 (full fog) at bottom, 0.0 (clear) at top
    float fogFactor = (upperLimit - fPosition.y) / (upperLimit - lowerLimit);
    fogFactor = clamp(fogFactor, 0.0, 1.0);

    color = mix(color, fogColor, fogFactor);

    fColor = vec4(color, 1.0f);
}
