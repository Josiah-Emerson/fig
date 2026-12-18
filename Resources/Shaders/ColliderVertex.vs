#version 420 core

layout(location = 0) in vec3 vertexPosition_modelSpace;

layout(binding = 0, std140) uniform FIG_CAMERA_DATA{
   mat4 MVP;
} camera;

void main (){
   gl_Position = camera.MVP * vec4(vertexPosition_modelSpace, 1); 
   gl_Position.z -= 1e-4 * gl_Position.w; // NDC z shifts by minus the value multiplied by w (assuming w is 1)
}
