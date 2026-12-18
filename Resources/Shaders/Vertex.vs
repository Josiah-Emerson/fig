#version 420 core

layout(location = 0) in vec3 vertexPosition_modelSpace;

layout(binding = 0, std140) uniform FIG_CAMERA_DATA{
   mat4 MVP;
} camera;

uniform vec3 color;

out vec3 fragmentColor;

void main(){
   gl_Position = camera.MVP * vec4(vertexPosition_modelSpace, 1);
   // fragmentColor = vertexPosition_modelSpace;
   fragmentColor = color;
}
