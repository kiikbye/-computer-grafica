#include "texture_lab.hpp"
using namespace texture_lab;
namespace {
const char* fragmentShader=R"(#version 330 core
in vec2 vTexCoord;out vec4 FragColor;
uniform sampler2D ourTexture;
uniform float uvScale,time;
uniform int effect;
void main(){
    vec2 uv=vTexCoord*uvScale;
    if(effect==2)uv+=vec2(0.0,time*0.1);
    if(effect==3)uv+=vec2(0.35); // identical close-up region for NEAREST/LINEAR
    vec4 color=texture(ourTexture,uv);
    if(effect==1)color*=vec4(0.65+0.35*sin(time+vec3(0.0,2.1,4.2)),1.0);
    FragColor=color;
})";
struct State {int wrap=0;bool nearest=false,mipmaps=true,far=false,floor=false,aniso=false,custom=false,black=false;int effect=0;};
const GLint wraps[]={GL_REPEAT,GL_MIRRORED_REPEAT,GL_CLAMP_TO_EDGE,GL_CLAMP_TO_BORDER};
const char* wrapNames[]={"REPEAT","MIRRORED_REPEAT","CLAMP_TO_EDGE","CLAMP_TO_BORDER"};
void render(GLuint p,const Mesh& mesh,GLuint tex,GLuint custom,GLuint incomplete,const State& s,float time){
    beginFrame(p,mesh);uniform(p,"ourTexture",0);uniform(p,"uvScale",uvScale);uniform(p,"time",time);uniform(p,"effect",s.effect);
    glActiveTexture(GL_TEXTURE0);
    GLuint id=s.black?incomplete:s.custom?custom:tex;
    configureTexture(id,wraps[s.wrap],s.mipmaps?GL_LINEAR_MIPMAP_LINEAR:GL_LINEAR,s.nearest?GL_NEAREST:GL_LINEAR,s.aniso?maxAnisotropy():1);
    bindTexture(0,id);
    if(s.floor)drawFloor(p);else if(s.far)drawFarCubes(p);else drawCube(p);
}
bool captures(GLFWwindow* w,GLuint p,const Mesh& mesh,GLuint tex,GLuint custom,GLuint incomplete,const std::filesystem::path& dir){
    bool ok=checkMesh()&&checkControls();State s;resetCamera();
    auto shot=[&](const char* name,float t=2.f){render(p,mesh,tex,custom,incomplete,s,t);ok&=saveFrame(dir/(std::string(name)+".png"));glfwSwapBuffers(w);glfwPollEvents();};
    uvScale=1;shot("01-basic");uvScale=2;
    for(int i=0;i<4;++i){s.wrap=i;shot((std::string("0")+char('2'+i)+std::array<const char*,4>{"-repeat","-mirrored","-clamp-edge","-clamp-border"}[i]).c_str());}
    s={};s.effect=3;uvScale=.1f;camPos={0,0,9};fov=8;
    s.nearest=true;shot("06-nearest");s.nearest=false;shot("07-linear");
    resetCamera();uvScale=8;s={};s.far=true;s.mipmaps=false;shot("08-no-mipmap");s.mipmaps=true;shot("09-mipmap");
    resetCamera();uvScale=1;s={};
    render(p,mesh,tex,custom,incomplete,s,0);glActiveTexture(GL_TEXTURE0);glBindTexture(GL_TEXTURE_2D,tex);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR_MIPMAP_LINEAR); // deliberate invalid enum
    GLenum error=glGetError();GLint mag=0;glGetTexParameteriv(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,&mag);
    std::cout<<"INVALID MAG experiment: glGetError=0x"<<std::hex<<error<<", MAG remains=0x"<<mag<<std::dec<<" (GL_LINEAR)\n";
    ok&=error==GL_INVALID_ENUM&&mag==GL_LINEAR;
    ok&=saveFrame(dir/"10a-invalid-mag-actual.png"); // actual result remains textured
    s.black=true;shot("10-black-cube"); // separate real incomplete-mipmap fault
    s.black=false;shot("10b-fixed");
    uvScale=4;shot("11-uv-scale-4");uvScale=1;
    s.custom=true;shot("12-custom-rgba");s.custom=false;s.effect=1;shot("13-tint",2.f);
    s.effect=2;shot("14-flow-time-0",0);shot("15-flow-time-5",5);
    s={};s.floor=true;uvScale=24;camPos={0,.3f,3};
    shot("16-floor-no-aniso");s.aniso=true;shot("17-floor-aniso");
    s={};uvScale=1;camPos={0,0,-3.3f};front={0,0,1};shot("18-rear-faces");resetCamera();
    std::cout<<"Anisotropy maximum: "<<maxAnisotropy()<<"\nMesh CCW + all captures: "<<(ok?"PASS":"FAIL")<<'\n';return ok;
}
}
int main(int argc,char** argv){
    GLFWwindow* window=gl_app::start("Week 11 - Texture laboratory",1280,800,true);if(!window)return 1;
    prepareWindow(window);int result=0;
    try{
        Mesh mesh;GLuint p=gl_app::buildProgram(vertexShader,fragmentShader);if(!p)throw std::runtime_error("Shader compilation failed");
        GLuint tex=loadAsset("container.png"),custom=loadAsset("custom.png"),incomplete=loadAsset("container.png",false);
        // Missing mip levels + mipmapped MIN make this texture genuinely incomplete.
        configureTexture(incomplete);
        if(argc==3&&std::string(argv[1])=="--capture")result=captures(window,p,mesh,tex,custom,incomplete,argv[2])?0:1;
        else{
            State s;gl_app::Keyboard k(window);glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
            std::cout<<"WASD / Space / Shift: camera; mouse: look; wheel: FOV 5..90; Tab: cursor; R: reset\n"
                     <<"[ / ]: UV 0.5..8; 1..4: wrap; N: NEAREST/LINEAR; M: mipmap; F: far cubes\n"
                     <<"T: animated tint; V: flowing UV; C: RGBA image; G: floor; X: anisotropy\n"
                     <<"K: incomplete black cube; E: invalid MAG diagnostic; F12: screenshot; Esc: exit\n";
            double last=glfwGetTime();
            while(!glfwWindowShouldClose(window)){
                glfwPollEvents();double now=glfwGetTime();float dt=float(now-last);last=now;cameraInput(window,k,dt);
                uvScale=advanceUV(uvScale,float(k.held(GLFW_KEY_RIGHT_BRACKET))-float(k.held(GLFW_KEY_LEFT_BRACKET)),dt);
                for(int i=0;i<4;++i)if(k.pressed(GLFW_KEY_1+i))s.wrap=i;
                if(k.pressed(GLFW_KEY_N))s.nearest=!s.nearest;
                if(k.pressed(GLFW_KEY_M))s.mipmaps=!s.mipmaps;
                if(k.pressed(GLFW_KEY_F))s.far=!s.far;
                if(k.pressed(GLFW_KEY_G))s.floor=!s.floor;
                if(k.pressed(GLFW_KEY_X))s.aniso=!s.aniso;
                if(k.pressed(GLFW_KEY_C))s.custom=!s.custom;
                if(k.pressed(GLFW_KEY_K))s.black=!s.black;
                if(k.pressed(GLFW_KEY_T))s.effect=s.effect==1?0:1;
                if(k.pressed(GLFW_KEY_V))s.effect=s.effect==2?0:2;
                if(width<=0||height<=0){glfwWaitEventsTimeout(.05);continue;}
                render(p,mesh,tex,custom,incomplete,s,float(now));
                if(k.pressed(GLFW_KEY_E)){
                    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_LINEAR_MIPMAP_LINEAR);
                    std::cout<<"Deliberate MAG error: 0x"<<std::hex<<glGetError()<<std::dec<<"; valid filter restored next frame\n";
                }
                if(k.pressed(GLFW_KEY_F12))saveFrame(std::filesystem::path(ASSET_DIR).parent_path()/"screenshots/manual.png");
                std::string title="Week11 | "+std::string(wrapNames[s.wrap])+" | UV "+std::to_string(uvScale)+" | "+(s.nearest?"NEAREST":"LINEAR")+" | mip "+(s.mipmaps?"ON":"OFF");
                glfwSetWindowTitle(window,title.c_str());glfwSwapBuffers(window);
            }
        }
        glDeleteTextures(1,&tex);glDeleteTextures(1,&custom);glDeleteTextures(1,&incomplete);glDeleteProgram(p);
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';result=1;}
    gl_app::finish(window);return result;
}
