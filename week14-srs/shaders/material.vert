#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aUV;
uniform mat4 model, view, projection;
out vec3 worldPos, normal;
out vec2 uv;
void main(){
    worldPos=vec3(model*vec4(aPos,1.0));
    normal=mat3(transpose(inverse(model)))*aNormal;
    uv=aUV;
    gl_Position=projection*view*vec4(worldPos,1.0);
}
