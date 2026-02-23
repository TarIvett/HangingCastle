#version 410 core

in vec3 textureCoordinates;
out vec4 color;

uniform samplerCube skybox;
uniform float time;       
uniform vec3 lightColor;  

float hash(vec3 p) {
    p = fract(p * 0.3183099 + .1);
    p *= 17.0;
    return fract(p.x * p.y * p.z * (p.x + p.y + p.z));
}

float noise(vec3 x) {
    vec3 i = floor(x);
    vec3 f = fract(x);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(mix(hash(i + vec3(0,0,0)), hash(i + vec3(1,0,0)), f.x),
                   mix(hash(i + vec3(0,1,0)), hash(i + vec3(1,1,0)), f.x), f.y),
               mix(mix(hash(i + vec3(0,0,1)), hash(i + vec3(1,0,1)), f.x),
                   mix(hash(i + vec3(0,1,1)), hash(i + vec3(1,1,1)), f.x), f.y), f.z);
}

float fbm(vec3 x) {
    float v = 0.0;
    float a = 0.5;
    vec3 shift = vec3(100.0);
    for (int i = 0; i < 5; ++i) {
        v += a * noise(x);
        x = x * 2.0 + shift;
        a *= 0.5;
    }
    return v;
}

void main()
{
    // Procedural Gradient Sky
    vec3 dir = normalize(textureCoordinates);
    
    // top of sky: Deep Magical Purple
    vec3 topColor = vec3(0.2, 0.0, 0.5);    
    
    // horizon: Soft Pink / Peach
    vec3 bottomColor = vec3(1.0, 0.4, 0.7); 
    
    // mix them based on height
    vec3 skyBase = mix(bottomColor, topColor, 0.5 * (dir.y + 1.0));

    // ensure the sky turns dark at night and vibrant at sunset
    vec3 dynamicSky = skyBase * lightColor;

    vec3 cloudCoord = textureCoordinates * 4.0; 
    cloudCoord.x += time * 0.03; 
    float n = fbm(cloudCoord);
    float cloudDensity = smoothstep(0.4, 0.7, n);

    float isNight = 1.0 - smoothstep(0.0, 0.5, lightColor.y); 
    float starNoise = hash(textureCoordinates * 100.0); 
    float stars = smoothstep(0.995, 1.0, starNoise) * isNight; 

    vec3 finalColor = mix(dynamicSky, vec3(1.0) * lightColor, cloudDensity * 0.8);
    finalColor += vec3(stars);

    float bottomFogDensity = smoothstep(0.1, -0.4, textureCoordinates.y);

    finalColor = mix(finalColor, lightColor, bottomFogDensity);

    color = vec4(finalColor, 1.0);
}