#pragma once
#include "texture_lab.hpp"
#include <stb_easy_font.h>
#include <sstream>
#include <iomanip>
namespace exercises {
using namespace texture_lab;
inline void vec(GLuint p,const char* name,glm::vec3 x){glUniform3fv(glGetUniformLocation(p,name),1,glm::value_ptr(x));}
struct Cube {
    GLuint vao=0,vbo=0;
    Cube(){
        auto old=cubeVertices();std::vector<float> v;
        for(int i=0;i<36;i+=3){
            auto pos=[&](int j){return glm::vec3(old[j*5],old[j*5+1],old[j*5+2]);};
            auto n=glm::normalize(glm::cross(pos(i+1)-pos(i),pos(i+2)-pos(i)));
            for(int j=i;j<i+3;++j)v.insert(v.end(),{old[j*5],old[j*5+1],old[j*5+2],old[j*5+3],old[j*5+4],n.x,n.y,n.z});
        }
        glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(float),v.data(),GL_STATIC_DRAW);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),nullptr);glEnableVertexAttribArray(0);
        glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);
        glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(5*sizeof(float)));glEnableVertexAttribArray(2);
    }
    ~Cube(){glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);}
};
const char* flatVertex=R"(#version 330 core
layout(location=0)in vec3 aPos;uniform mat4 model,view,projection;
void main(){gl_Position=projection*view*model*vec4(aPos,1);})";
const char* flatFragment=R"(#version 330 core
uniform vec3 color;out vec4 FragColor;void main(){FragColor=vec4(color,1);})";
const char* textVertex=R"(#version 330 core
layout(location=0)in vec2 aPos;uniform vec2 viewport;
void main(){gl_Position=vec4(2*aPos.x/viewport.x-1,1-2*aPos.y/viewport.y,0,1);})";
struct Hud{
    GLuint p=0,vao=0,vbo=0;
    Hud(){p=gl_app::buildProgram(textVertex,flatFragment);if(!p)throw std::runtime_error("HUD shader failed");glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);}
    ~Hud(){glDeleteBuffers(1,&vbo);glDeleteVertexArrays(1,&vao);glDeleteProgram(p);}
    void text(float x,float y,const std::string& value,float scale=1.8f,glm::vec3 color={.82f,.88f,.94f}){
        std::vector<float> quads(120000);int count=stb_easy_font_print(0,0,const_cast<char*>(value.c_str()),nullptr,quads.data(),int(quads.size()*sizeof(float)));
        std::vector<glm::vec2> vertices;vertices.reserve(count*6);
        for(int q=0;q<count;++q)for(int k:{0,1,2,0,2,3}){auto base=(q*4+k)*4;vertices.emplace_back(x+quads[base]*scale,y+quads[base+1]*scale);}
        glUseProgram(p);vec(p,"color",color);glUniform2f(glGetUniformLocation(p,"viewport"),float(width),float(height));
        glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);glBufferData(GL_ARRAY_BUFFER,vertices.size()*sizeof(glm::vec2),vertices.data(),GL_STREAM_DRAW);
        glVertexAttribPointer(0,2,GL_FLOAT,GL_FALSE,sizeof(glm::vec2),nullptr);glEnableVertexAttribArray(0);glDrawArrays(GL_TRIANGLES,0,int(vertices.size()));
    }
};

} // namespace exercises
