// Shared OpenGL 3.3 lab support: camera, image loading, cube and real framebuffer captures.
#pragma once
#include "gl_app.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace texture_lab {
inline int width=1280,height=800;
inline glm::vec3 camPos(0,0,3.3f),front(0,0,-1),up(0,1,0);
inline float yaw=-90,pitch=0,fov=45,uvScale=1,blend=.5f;
inline float advanceUV(float value,float axis,float dt){return std::clamp(value+2.f*axis*dt,.5f,8.f);}
inline float advanceBlend(float value,float axis,float dt){return std::clamp(value+.5f*axis*dt,0.f,1.f);}
inline bool checkControls(){
    auto simulate=[](int fps){float uv=1,b=.1f;for(int i=0;i<fps;++i){uv=advanceUV(uv,1,1.f/fps);b=advanceBlend(b,1,1.f/fps);}return glm::vec2(uv,b);};
    auto a=simulate(30),b=simulate(144);
    bool ok=glm::length(a-b)<.0001f&&std::abs(a.x-3.f)<.0001f&&std::abs(a.y-.6f)<.0001f
        &&advanceUV(7,1,100)==8&&advanceUV(1,-1,100)==.5f&&advanceBlend(.5f,1,100)==1&&advanceBlend(.5f,-1,100)==0;
    std::cout<<"Controls: 30 vs 144 FPS, UV/blend rate and clamps: "<<(ok?"PASS":"FAIL")<<'\n';return ok;
}
inline bool firstMouse=true;
inline double lastX=0,lastY=0;
inline void resetCamera(){camPos={0,0,3.3f};front={0,0,-1};yaw=-90;pitch=0;fov=45;firstMouse=true;}
inline void resize(GLFWwindow*,int w,int h){width=w;height=h;glViewport(0,0,w,h);}
inline void mouse(GLFWwindow* w,double x,double y){
    if(glfwGetInputMode(w,GLFW_CURSOR)!=GLFW_CURSOR_DISABLED)return;
    if(firstMouse){lastX=x;lastY=y;firstMouse=false;return;}
    yaw+=float(x-lastX)*.1f;pitch=std::clamp(pitch+float(lastY-y)*.1f,-89.f,89.f);
    lastX=x;lastY=y;
    front=glm::normalize(glm::vec3(cos(glm::radians(yaw))*cos(glm::radians(pitch)),sin(glm::radians(pitch)),sin(glm::radians(yaw))*cos(glm::radians(pitch))));
}
inline void scroll(GLFWwindow*,double,double y){fov=std::clamp(fov-float(y),5.f,90.f);}
inline void cameraInput(GLFWwindow* w,gl_app::Keyboard& k,float dt){
    if(k.held(GLFW_KEY_ESCAPE))glfwSetWindowShouldClose(w,true);
    float speed=(k.held(GLFW_KEY_LEFT_CONTROL)?5.f:2.5f)*dt;
    auto right=glm::normalize(glm::cross(front,up));
    if(k.held(GLFW_KEY_W))camPos+=front*speed;
    if(k.held(GLFW_KEY_S))camPos-=front*speed;
    if(k.held(GLFW_KEY_A))camPos-=right*speed;
    if(k.held(GLFW_KEY_D))camPos+=right*speed;
    if(k.held(GLFW_KEY_SPACE))camPos+=up*speed;
    if(k.held(GLFW_KEY_LEFT_SHIFT))camPos-=up*speed;
    if(k.pressed(GLFW_KEY_R))resetCamera();
    if(k.pressed(GLFW_KEY_TAB)){
        bool captured=glfwGetInputMode(w,GLFW_CURSOR)==GLFW_CURSOR_DISABLED;
        glfwSetInputMode(w,GLFW_CURSOR,captured?GLFW_CURSOR_NORMAL:GLFW_CURSOR_DISABLED);firstMouse=true;
    }
}
inline GLuint loadTexture(const char* path,bool mipmaps=true){
    stbi_set_flip_vertically_on_load(true);
    int w,h,n;unsigned char* data=stbi_load(path,&w,&h,&n,0);
    if(!data)throw std::runtime_error(std::string("Image load failed: ")+path+" / "+stbi_failure_reason());
    GLenum fmt=n==4?GL_RGBA:n==3?GL_RGB:n==2?GL_RG:GL_RED;
    GLenum internal=n==4?GL_RGBA8:n==3?GL_RGB8:n==2?GL_RG8:GL_R8;
    GLuint id;glGenTextures(1,&id);glBindTexture(GL_TEXTURE_2D,id);
    glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexImage2D(GL_TEXTURE_2D,0,internal,w,h,0,fmt,GL_UNSIGNED_BYTE,data);
    if(mipmaps)glGenerateMipmap(GL_TEXTURE_2D);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,mipmaps?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR);
    std::cout<<path<<"  "<<w<<"x"<<h<<"  channels: "<<n<<"  ID: "<<id<<'\n';
    stbi_image_free(data);return id;
}
inline GLuint loadAsset(const char* name,bool mipmaps=true){return loadTexture((std::string(ASSET_DIR)+"/"+name).c_str(),mipmaps);}
inline void uniform(GLuint p,const char* name,int value){glUniform1i(glGetUniformLocation(p,name),value);}
inline void uniform(GLuint p,const char* name,float value){glUniform1f(glGetUniformLocation(p,name),value);}
inline void matrix(GLuint p,const char* name,const glm::mat4& m){glUniformMatrix4fv(glGetUniformLocation(p,name),1,GL_FALSE,glm::value_ptr(m));}
inline bool noError(const char* context){
    bool ok=true;for(GLenum e;(e=glGetError())!=GL_NO_ERROR;){std::cerr<<context<<": GL error 0x"<<std::hex<<e<<std::dec<<'\n';ok=false;}return ok;
}
inline void configureTexture(GLuint id,GLint wrap=GL_REPEAT,GLint min=GL_LINEAR_MIPMAP_LINEAR,GLint mag=GL_LINEAR,float aniso=1){
    glBindTexture(GL_TEXTURE_2D,id);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,wrap);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,wrap);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,min);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,mag);
    const float red[]={1,0,0,1};glTexParameterfv(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,red);
    if(glfwExtensionSupported("GL_EXT_texture_filter_anisotropic")||glfwExtensionSupported("GL_ARB_texture_filter_anisotropic"))
        glTexParameterf(GL_TEXTURE_2D,0x84FE,aniso);
}
inline float maxAnisotropy(){
    float m=1;
    if(glfwExtensionSupported("GL_EXT_texture_filter_anisotropic")||glfwExtensionSupported("GL_ARB_texture_filter_anisotropic"))glGetFloatv(0x84FF,&m);
    return m;
}
inline void bindTexture(int unit,GLuint id){glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,id);}

// Each face has its own UVs. Cross(right, up) points outwards, so every triangle is CCW.
inline std::vector<float> cubeVertices(){
    std::vector<float> v;
    const glm::vec3 normals[]={{0,0,1},{0,0,-1},{1,0,0},{-1,0,0},{0,1,0},{0,-1,0}};
    const glm::vec3 rights[]={{1,0,0},{-1,0,0},{0,0,-1},{0,0,1},{1,0,0},{1,0,0}};
    const glm::vec3 ups[]={{0,1,0},{0,1,0},{0,1,0},{0,1,0},{0,0,-1},{0,0,1}};
    const glm::vec2 uv[]={{0,0},{1,0},{1,1},{0,0},{1,1},{0,1}};
    for(int f=0;f<6;++f)for(auto t:uv){
        auto p=normals[f]*.5f+rights[f]*(t.x-.5f)+ups[f]*(t.y-.5f);
        v.insert(v.end(),{p.x,p.y,p.z,t.x,t.y});
    }return v;
}
struct Mesh{
    GLuint vao=0,vbo=0;
    Mesh(){
        auto v=cubeVertices();glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(float),v.data(),GL_STATIC_DRAW);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,5*sizeof(float),nullptr);glEnableVertexAttribArray(0);
        glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,5*sizeof(float),(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);
    }
    ~Mesh(){glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);}
};
inline const char* vertexShader=R"(#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec2 aTexCoord;
uniform mat4 model,view,projection;
out vec2 vTexCoord;
void main(){gl_Position=projection*view*model*vec4(aPos,1.0);vTexCoord=aTexCoord;}
)";
inline glm::mat4 cubeModel(){
    auto m=glm::rotate(glm::mat4(1),glm::radians(-24.f),glm::vec3(1,0,0));
    return glm::rotate(m,glm::radians(32.f),glm::vec3(0,1,0));
}
inline void beginFrame(GLuint p,const Mesh& mesh){
    glViewport(0,0,width,height);glClearColor(.055f,.075f,.11f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
    glUseProgram(p);glBindVertexArray(mesh.vao);
    matrix(p,"view",glm::lookAt(camPos,camPos+front,up));
    matrix(p,"projection",glm::perspective(glm::radians(fov),float(width)/height,.05f,150.f));
}
inline void drawCube(GLuint p,const glm::mat4& m=cubeModel(),bool perFace=false){
    matrix(p,"model",m);
    if(perFace)for(int f=0;f<6;++f){uniform(p,"blend",f/5.f);glDrawArrays(GL_TRIANGLES,f*6,6);}
    else glDrawArrays(GL_TRIANGLES,0,36);
}
inline void drawFarCubes(GLuint p){
    // Original nearby arrangement plus six additional cubes at z approximately -40.
    const glm::vec3 positions[]={{0,0,-4},{2,.5f,-8},{-1.8f,-.3f,-12},{1.2f,-.8f,-18},{-2.2f,1,-24},
        {-12,6,-40},{-7,6,-41},{-2,6,-42},{3,6,-40},{8,6,-41},{13,6,-42}};
    for(auto pos:positions)drawCube(p,glm::translate(glm::mat4(1),pos)*cubeModel());
}
inline void drawFloor(GLuint p){
    auto m=glm::translate(glm::mat4(1),glm::vec3(0,-1,-13));m=glm::scale(m,glm::vec3(16,.1f,32));drawCube(p,m);
}
inline bool saveFrame(const std::filesystem::path& file){
    std::filesystem::create_directories(file.parent_path());
    std::vector<unsigned char> pixels(width*height*3),flipped(pixels.size());
    glFinish();glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);
    glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
    for(int y=0;y<height;++y)std::copy_n(pixels.data()+(height-1-y)*width*3,width*3,flipped.data()+y*width*3);
    bool ok=stbi_write_png(file.string().c_str(),width,height,3,flipped.data(),width*3)!=0;
    std::cout<<(ok?"Saved ":"FAILED ")<<file.string()<<'\n';return ok&&noError("capture");
}
inline void prepareWindow(GLFWwindow* w){
    glfwGetFramebufferSize(w,&width,&height);glfwSetFramebufferSizeCallback(w,resize);
    glfwSetCursorPosCallback(w,mouse);glfwSetScrollCallback(w,scroll);
    glfwSetWindowFocusCallback(w,[](GLFWwindow*,int){firstMouse=true;});
    glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glCullFace(GL_BACK);glFrontFace(GL_CCW);
}
inline bool checkMesh(){
    auto v=cubeVertices();if(v.size()!=36*5)return false;
    for(int i=0;i<36;i+=3){
        glm::vec3 a(v[i*5],v[i*5+1],v[i*5+2]),b(v[(i+1)*5],v[(i+1)*5+1],v[(i+1)*5+2]),c(v[(i+2)*5],v[(i+2)*5+1],v[(i+2)*5+2]);
        if(glm::dot(glm::cross(b-a,c-a),(a+b+c)/3.f)<=0)return false;
    }return true;
}
} // namespace texture_lab
