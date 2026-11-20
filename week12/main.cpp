#include "texture_lab.hpp"
using namespace texture_lab;
namespace {
const char* fragmentShader=R"(#version 330 core
in vec2 vTexCoord;out vec4 FragColor;
uniform sampler2D texture1,texture2,texture3;
uniform float blend,time;
uniform int mode;
void main(){
    vec4 a=texture(texture1,vTexCoord),b=texture(texture2,vTexCoord);
    if(mode==1)FragColor=a*b;
    else if(mode==2)FragColor=a+b;
    else if(mode==3)FragColor=clamp(a+b,0.0,1.0);
    else if(mode==4)FragColor=mix(a,b,b.a);
    else if(mode==5)FragColor=mix(a,b,vTexCoord.y);
    else if(mode==6)FragColor=mix(a,b,smoothstep(0.3,0.7,vTexCoord.y));
    else if(mode==7){vec4 decal=texture(texture3,vTexCoord);FragColor=mix(mix(a,b,blend),decal,decal.a);}
    else if(mode==8){
        vec2 c=vTexCoord-0.5;float s=sin(time),co=cos(time);
        vec2 uv=vec2(c.x*co-c.y*s,c.x*s+c.y*co)+0.5;
        vec4 decal=texture(texture2,uv);FragColor=mix(a,decal,decal.a);
    }else FragColor=mix(a,b,blend);
})";
const char* names[]={"mix","multiply","add","clamp add","alpha decal","UV gradient","smoothstep","three textures","rotating decal"};
struct State{int mode=0;bool autoBlend=false,perFace=false,brokenUnits=false,wrongId=false;};
struct Textures{GLuint container,pattern,logo;};
void render(GLuint p,const Mesh& mesh,const Textures& t,const State& s,float time){
    beginFrame(p,mesh);uniform(p,"mode",s.mode);uniform(p,"blend",blend);uniform(p,"time",time);
    uniform(p,"texture1",0);uniform(p,"texture2",s.wrongId?int(t.pattern):1);uniform(p,"texture3",2);
    // Establish clean fault experiments; no stale texture binding can mask the bug.
    for(int unit=0;unit<4;++unit)bindTexture(unit,0);
    GLuint second=(s.mode==4||s.mode==8)?t.logo:t.pattern;
    configureTexture(t.container);configureTexture(t.pattern);configureTexture(t.logo,GL_CLAMP_TO_BORDER);
    glBindTexture(GL_TEXTURE_2D,t.logo);const float transparent[]={0,0,0,0};glTexParameterfv(GL_TEXTURE_2D,GL_TEXTURE_BORDER_COLOR,transparent);
    for(int unit=0;unit<4;++unit)bindTexture(unit,0);
    if(s.brokenUnits){
        glActiveTexture(GL_TEXTURE0); // known starting state for this experiment
        // Both glActiveTexture calls from the normal path are deliberately omitted.
        glBindTexture(GL_TEXTURE_2D,t.container);
        glBindTexture(GL_TEXTURE_2D,second); // overwrites unit 0; unit 1 is empty
    }else{
        glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,t.container);
        glActiveTexture(GL_TEXTURE1);glBindTexture(GL_TEXTURE_2D,second);
        if(s.mode==7){glActiveTexture(GL_TEXTURE2);glBindTexture(GL_TEXTURE_2D,t.logo);}
    }
    drawCube(p,cubeModel(),s.perFace);
}
bool captures(GLFWwindow* w,GLuint p,const Mesh& mesh,const Textures& t,const std::filesystem::path& dir){
    resetCamera();bool ok=checkMesh()&&checkControls();State s;
    auto shot=[&](const char* name,float time=0.f){render(p,mesh,t,s,time);ok&=saveFrame(dir/(std::string(name)+".png"));glfwSwapBuffers(w);glfwPollEvents();};
    blend=0;shot("01-blend-0");blend=.5f;shot("02-blend-05");blend=1;shot("03-blend-1");
    s.brokenUnits=true;blend=0;shot("04-broken-units");blend=1;shot("04b-broken-units-blend-1");
    GLint unit0=0,unit1=0;glActiveTexture(GL_TEXTURE0);glGetIntegerv(GL_TEXTURE_BINDING_2D,&unit0);
    glActiveTexture(GL_TEXTURE1);glGetIntegerv(GL_TEXTURE_BINDING_2D,&unit1);
    std::cout<<"Broken bindings: unit0="<<unit0<<" unit1="<<unit1<<"; blend0=pattern, blend1=black\n";
    ok&=GLuint(unit0)==t.pattern&&unit1==0;
    s={};s.wrongId=true;blend=1;shot("05-wrong-id");
    GLint sampler=0;glGetUniformiv(p,glGetUniformLocation(p,"texture2"),&sampler);
    std::cout<<"Wrong-ID experiment: tex1="<<t.container<<" tex2="<<t.pattern<<" texture2 sampler="<<sampler<<" (correct unit=1)\n";
    ok&=GLuint(sampler)==t.pattern;
    s={};blend=.5f;
    s.mode=1;shot("06-multiply");s.mode=2;shot("07-add");s.mode=3;shot("07b-clamp-add");
    s.mode=4;shot("08-decal");s.mode=5;shot("09-gradient");s.mode=6;shot("10-smoothstep");
    s.mode=7;shot("11-three-textures");
    s={};blend=.5f+.5f*std::sin(0.f);shot("12-auto-time-0",0);
    blend=.5f+.5f*std::sin(1.5707963f);shot("13-auto-time-pi2",1.5707963f);
    s.perFace=true;shot("14-per-face");camPos={0,0,-3.3f};front={0,0,1};shot("14b-per-face-rear");resetCamera();
    s.perFace=false;s.mode=8;shot("15-rotating-logo",.6f);
    // See the other three faces using a deterministic rear view.
    s={};blend=.5f;camPos={0,0,-3.3f};front={0,0,1};shot("16-rear-faces");resetCamera();
    std::cout<<"Mesh CCW, sampler state and all captures: "<<(ok?"PASS":"FAIL")<<'\n';return ok;
}
}
int main(int argc,char** argv){
    auto* window=gl_app::start("Week 12 - Multiple textures",1280,800,true);if(!window)return 1;
    prepareWindow(window);int result=0;
    try{
        Mesh mesh;GLuint p=gl_app::buildProgram(vertexShader,fragmentShader);if(!p)throw std::runtime_error("Shader compilation failed");
        Textures t{loadAsset("container.png"),loadAsset("pattern.png"),loadAsset("logo.png")};
        std::cout<<"tex1 = "<<t.container<<"   tex2 = "<<t.pattern<<"   logo = "<<t.logo<<'\n';
        glUseProgram(p);uniform(p,"texture1",0);uniform(p,"texture2",1);uniform(p,"texture3",2);
        if(argc==3&&std::string(argv[1])=="--capture")result=captures(window,p,mesh,t,argv[2])?0:1;
        else{
            State s;gl_app::Keyboard k(window);glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
            std::cout<<"WASD / Space / Shift / mouse / wheel: camera; Tab: cursor; R: camera reset\n"
                     <<"Up/Down: blend 0..1; 1..9: mixing modes; B: automatic sine blend\n"
                     <<"F: per-face blend; U: broken units; I: wrong sampler ID; F12: screenshot; Esc: exit\n";
            double last=glfwGetTime();
            while(!glfwWindowShouldClose(window)){
                glfwPollEvents();double now=glfwGetTime();float dt=float(now-last);last=now;cameraInput(window,k,dt);
                if(k.pressed(GLFW_KEY_B))s.autoBlend=!s.autoBlend;
                if(s.autoBlend)blend=.5f+.5f*std::sin(float(now));
                else{
                    blend=advanceBlend(blend,float(k.held(GLFW_KEY_UP))-float(k.held(GLFW_KEY_DOWN)),dt);
                }
                for(int i=0;i<9;++i)if(k.pressed(GLFW_KEY_1+i))s.mode=i;
                if(k.pressed(GLFW_KEY_F))s.perFace=!s.perFace;
                if(k.pressed(GLFW_KEY_U))s.brokenUnits=!s.brokenUnits;
                if(k.pressed(GLFW_KEY_I))s.wrongId=!s.wrongId;
                if(width<=0||height<=0){glfwWaitEventsTimeout(.05);continue;}
                render(p,mesh,t,s,float(now));
                if(k.pressed(GLFW_KEY_F12))saveFrame(std::filesystem::path(ASSET_DIR).parent_path()/"screenshots/manual.png");
                std::string title="Week12 | "+std::string(names[s.mode])+" | blend "+std::to_string(blend)+" | auto "+(s.autoBlend?"ON":"OFF")+(s.brokenUnits?" | BROKEN UNITS":"")+(s.wrongId?" | WRONG ID":"");
                glfwSetWindowTitle(window,title.c_str());glfwSwapBuffers(window);
            }
        }
        glDeleteTextures(1,&t.container);glDeleteTextures(1,&t.pattern);glDeleteTextures(1,&t.logo);glDeleteProgram(p);
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';result=1;}
    gl_app::finish(window);return result;
}
