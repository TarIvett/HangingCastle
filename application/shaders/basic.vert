#version 410 core

layout (location = 0) in vec3 vertexPosition;
layout (location = 1) in vec3 vertexNormal;
layout (location = 2) in vec2 vertexTexCoords;

out vec3 fPosition;
out vec3 fNormal;
out vec2 fTexCoords;
out vec4 fragPosLightSpace;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 normalMatrix;
uniform mat4 lightSpaceMatrix;

void main() 
{
	gl_Position = projection * view * model * vec4(vertexPosition, 1.0f);
	fPosition = vertexPosition;
	fNormal = normalize(normalMatrix * vertexNormal);
	fTexCoords = vertexTexCoords;
	fragPosLightSpace = lightSpaceMatrix * vec4(fPosition, 1.0f);
}
