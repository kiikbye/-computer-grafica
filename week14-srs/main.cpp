// Week 14 SRS: one scene, ten cubes, independently switchable lighting terms.
#include "texture_lab.hpp"
#include <stb_easy_font.h>
#include <iomanip>
#include <sstream>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
using namespace texture_lab;
namespace {
constexpr float pi=3.14159265358979323846f;
struct MatPreset {float shininess;glm::vec3 specular;const char* name;};
const MatPreset materials[]={{4,glm::vec3(.1f),"A  RUBBER  n=4"},{16,glm::vec3(.3f),"B  WOOD  n=16"},
    {32,glm::vec3(.6f),"C  PLASTIC  n=32"},{128,glm::vec3(.9f),"D  METAL  n=128"},{256,glm::vec3(1),"E  CHROME  n=256"}};
constexpr float distanceZ[]={-2,-6,-10,-16,-24};
struct State {bool blinn=true,specmap=true,attenuation=true,spotlight=false,paused=false;float shininessScale=1;};
void toggle(State& s,int key){
    if(key==GLFW_KEY_B)s.blinn=!s.blinn;
    if(key==GLFW_KEY_M)s.specmap=!s.specmap;
    if(key==GLFW_KEY_N)s.attenuation=!s.attenuation;
    if(key==GLFW_KEY_P)s.spotlight=!s.spotlight;
    if(key==GLFW_KEY_L)s.paused=!s.paused;
}
float advanceScale(float x,float axis,float dt){return std::clamp(x+axis*dt,.5f,4.f);}
std::string readFile(const char* name){
    std::ifstream f(std::filesystem::path(LAB_DIR)/"shaders"/name);
    if(!f)throw std::runtime_error(std::string("Cannot open shader: ")+name);
    return {std::istreambuf_iterator<char>(f),{}};
}
void vec(GLuint p,const char* name,glm::vec3 x){glUniform3fv(glGetUniformLocation(p,name),1,glm::value_ptr(x));}
glm::vec3 lightPosition(float time){return {4.f*std::sin(2*pi*time/24.f),3.f,3.f};}
void overview(){
    camPos={13,13,19};auto direction=glm::normalize(glm::vec3(0,0,-8)-camPos);front=direction;
    yaw=glm::degrees(std::atan2(direction.z,direction.x));pitch=glm::degrees(std::asin(direction.y));fov=30;firstMouse=true;
}
void closeup(){
    camPos={5.0f,2.4f,3.5f};front=glm::normalize(glm::vec3(4,1,0)-camPos);
    yaw=glm::degrees(std::atan2(front.z,front.x));pitch=glm::degrees(std::asin(front.y));fov=30;firstMouse=true;
}
struct Cube {
    GLuint vao=0,vbo=0;
    Cube(){
        auto old=cubeVertices();std::vector<float> v;
        for(int i=0;i<36;i+=3){
            auto pos=[&](int j){return glm::vec3(old[j*5],old[j*5+1],old[j*5+2]);};
            auto n=glm::normalize(glm::cross(pos(i+1)-pos(i),pos(i+2)-pos(i)));
            for(int j=i;j<i+3;++j)v.insert(v.end(),{old[j*5],old[j*5+1],old[j*5+2],n.x,n.y,n.z,old[j*5+3],old[j*5+4]});
        }
        glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
        glBufferData(GL_ARRAY_BUFFER,v.size()*sizeof(float),v.data(),GL_STATIC_DRAW);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),nullptr);glEnableVertexAttribArray(0);
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);
        glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(6*sizeof(float)));glEnableVertexAttribArray(2);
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
std::string stateText(const State& s){
    std::ostringstream o;o<<(s.blinn?"BLINN-PHONG":"PHONG")<<"  M:MAP "<<(s.specmap?"ON":"OFF")
        <<"  N:ATT "<<(s.attenuation?"ON":"OFF")<<"  P:"<<(s.spotlight?"SPOT":"POINT")<<"  SHININESS x"<<std::fixed<<std::setprecision(2)<<s.shininessScale;return o.str();
}
struct Scene{
    Cube cube;Hud hud;GLuint p=0,lamp=0,diffuse=0,specmap=0;
    glm::mat4 view,projection;
    Scene(){
        auto vs=readFile("material.vert"),fs=readFile("material.frag");p=gl_app::buildProgram(vs.c_str(),fs.c_str());
        lamp=gl_app::buildProgram(flatVertex,flatFragment);if(!p||!lamp)throw std::runtime_error("Scene shader failed");
        diffuse=loadAsset("container.png");specmap=loadAsset("container_specular.png");
        glUseProgram(p);uniform(p,"material.diffuse",0);uniform(p,"material.specularMap",1);
    }
    ~Scene(){glDeleteProgram(p);glDeleteProgram(lamp);glDeleteTextures(1,&diffuse);glDeleteTextures(1,&specmap);}
    void label(glm::vec3 pos,const std::string& text,glm::vec3 color={.66f,.84f,.9f}){
        auto clip=projection*view*glm::vec4(pos,1);if(clip.w<=0)return;
        auto ndc=glm::vec3(clip)/clip.w;if(std::abs(ndc.x)>1||std::abs(ndc.y)>1)return;
        float scale=1.45f;float x=(ndc.x*.5f+.5f)*width-stb_easy_font_width(const_cast<char*>(text.c_str()))*scale*.5f;
        float y=(.5f-ndc.y*.5f)*height;hud.text(x,y,text,scale,color);
    }
    void render(const State& s,float time,bool labels=true){
        glViewport(0,0,width,height);glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);
        glClearColor(.035f,.052f,.078f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
        view=glm::lookAt(camPos,camPos+front,up);projection=glm::perspective(glm::radians(fov),float(width)/height,.05f,140.f);
        glUseProgram(p);matrix(p,"view",view);matrix(p,"projection",projection);
        vec(p,"viewPos",camPos); // updated EVERY render, including after camera movement
        glm::vec3 lightPos=lightPosition(time);
        vec(p,"light.position",lightPos);vec(p,"light.direction",glm::normalize(glm::vec3(0,0,-8)-lightPos));
        vec(p,"light.ambient",glm::vec3(.22f));vec(p,"light.diffuse",glm::vec3(1.2f));vec(p,"light.specular",glm::vec3(2.6f));
        uniform(p,"light.Kc",1.f);uniform(p,"light.Kl",.09f);uniform(p,"light.Kq",.032f);
        uniform(p,"light.cutOff",std::cos(glm::radians(12.5f)));uniform(p,"light.outerCutOff",std::cos(glm::radians(17.5f)));
        uniform(p,"useBlinn",int(s.blinn));uniform(p,"useSpecMap",int(s.specmap));uniform(p,"useAttenuation",int(s.attenuation));uniform(p,"useSpotlight",int(s.spotlight));uniform(p,"diagnostic",0);
        bindTexture(0,diffuse);bindTexture(1,specmap);glBindVertexArray(cube.vao);
        auto draw=[&](glm::vec3 pos,const MatPreset& mat){
            auto model=glm::translate(glm::mat4(1),pos);
            model=glm::rotate(model,glm::radians(-28.f),glm::vec3(1,0,0));
            model=glm::rotate(model,glm::radians(10.f),glm::vec3(0,1,0));
            matrix(p,"model",model);uniform(p,"material.shininess",mat.shininess*s.shininessScale);vec(p,"material.specular",mat.specular);glDrawArrays(GL_TRIANGLES,0,36);
        };
        for(int i=0;i<5;++i)draw({float(-4+2*i),1,0},materials[i]);
        for(float z:distanceZ)draw({6,-1,z},materials[2]);
        // Same cube VAO, independent unlit white shader for the moving lamp.
        glUseProgram(lamp);matrix(lamp,"view",view);matrix(lamp,"projection",projection);vec(lamp,"color",glm::vec3(1));
        matrix(lamp,"model",glm::scale(glm::translate(glm::mat4(1),lightPos),glm::vec3(.17f)));glDrawArrays(GL_TRIANGLES,0,36);
        if(labels){
            glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);
            hud.text(24,20,"MATERIAL STAND / WEEK 14 SRS",2.5f,{.97f,.72f,.34f});
            hud.text(24,54,stateText(s),1.8f);
            hud.text(24,80,"B: model    M: specular map    N: attenuation    P: spotlight",1.65f);
            hud.text(24,float(height-42),"WASD + mouse: camera   []: scale   1: overview   2: chrome   L: pause   TAB: cursor",1.55f);
            char timeText[80];std::snprintf(timeText,sizeof(timeText),"LIGHT PERIOD 24s / t = %.2fs",time);hud.text(24,float(height-67),timeText,1.5f,{.54f,.65f,.74f});
            for(int i=0;i<5;++i)hud.text(24.f+i*248.f,112,materials[i].name,1.5f,{.96f,.77f,.46f});
            bool closeView=glm::length(camPos-glm::vec3(4,1,0))<6;
            if(!closeView){
                for(int i=0;i<5;++i)label({float(-4+2*i),1.9f,0},std::string(1,char('A'+i)),{.96f,.77f,.46f});
                for(int i=0;i<5;++i){char t[50];std::snprintf(t,sizeof(t),"%d / z=%g",i+1,distanceZ[i]);label({7,-.65f,distanceZ[i]},t);}
                label(lightPos+glm::vec3(0,.4f,0),"LIGHT",{1,1,1});
            }
        }
    }
};
bool verifyMath(Scene& scene,const std::filesystem::path& folder){
    std::filesystem::create_directories(folder);std::ofstream out(folder/"gpu-math.csv");out<<"experiment,input,expected,gpu,error\n"<<std::setprecision(12);
    GLuint framebuffer,target;glGenFramebuffers(1,&framebuffer);glBindFramebuffer(GL_FRAMEBUFFER,framebuffer);glGenTextures(1,&target);glBindTexture(GL_TEXTURE_2D,target);
    glTexImage2D(GL_TEXTURE_2D,0,GL_RGBA32F,64,64,0,GL_RGBA,GL_FLOAT,nullptr);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_NEAREST);glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,target,0);
    if(glCheckFramebufferStatus(GL_FRAMEBUFFER)!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error("Diagnostic framebuffer incomplete");
    glViewport(0,0,64,64);glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glUseProgram(scene.p);glBindVertexArray(scene.cube.vao);
    matrix(scene.p,"model",glm::mat4(1));matrix(scene.p,"view",glm::mat4(1));matrix(scene.p,"projection",glm::mat4(1));
    uniform(scene.p,"light.Kc",1.f);uniform(scene.p,"light.Kl",.09f);uniform(scene.p,"light.Kq",.032f);
    const double exactPi=std::acos(-1.0);
    double inner=std::cos(12.5*exactPi/180),outer=std::cos(17.5*exactPi/180);
    uniform(scene.p,"light.cutOff",float(inner));uniform(scene.p,"light.outerCutOff",float(outer));
    vec(scene.p,"diagnosticL",{-.707f,.707f,0});vec(scene.p,"diagnosticV",{.966f,.259f,0});
    bool ok=checkMesh();
    auto sample=[&](int diagnostic,float input){uniform(scene.p,"diagnostic",diagnostic);uniform(scene.p,"diagnosticValue",input);glClear(GL_COLOR_BUFFER_BIT);glDrawArrays(GL_TRIANGLES,0,36);std::array<float,4> v{};glReadPixels(32,32,1,1,GL_RGBA,GL_FLOAT,v.data());return v;};
    auto compare=[&](const char* name,double input,double expected,float actual){double error=std::abs(expected-actual);bool match=error<std::max(1e-6,std::abs(expected)*.0001);ok&=match;out<<name<<','<<input<<','<<expected<<','<<actual<<','<<error<<'\n';};
    for(auto mat:materials)compare("shininess",mat.shininess,std::pow(.9,mat.shininess),sample(1,mat.shininess)[0]);
    for(float d:{2.f,6.f,10.f,16.f,24.f})compare("attenuation",d,1./(1+.09*d+.032*d*d),sample(2,d)[0]);
    for(float a:{10.f,15.f,20.f})compare("spotlight",a,std::clamp((std::cos(a*exactPi/180)-outer)/(inner-outer),0.,1.),sample(3,a)[0]);
    auto values=sample(4,0);glm::dvec3 N(0,1,0),L=glm::normalize(glm::dvec3(-.707,.707,0)),V=glm::normalize(glm::dvec3(.966,.259,0));
    double rv=glm::dot(glm::reflect(-L,N),V),nh=glm::dot(N,glm::normalize(L+V));
    compare("RdotV",0,rv,values[0]);compare("NdotH",0,nh,values[1]);compare("Phong32",32,std::pow(rv,32),values[2]);compare("Blinn32",32,std::pow(nh,32),values[3]);
    // Zero-width cone is a defined hard cutoff, not division by zero.
    uniform(scene.p,"light.outerCutOff",float(inner));auto hard=sample(3,15);compare("equal_cutoffs",15,0,hard[0]);
    State s;for(int key:{GLFW_KEY_B,GLFW_KEY_M,GLFW_KEY_N,GLFW_KEY_P}){toggle(s,key);toggle(s,key);}
    ok&=s.blinn&&s.specmap&&s.attenuation&&!s.spotlight;
    ok&=advanceScale(1,1,100)==4&&advanceScale(1,-1,100)==.5f;
    float scale30=1,scale144=1;for(int i=0;i<30;++i)scale30=advanceScale(scale30,1,1.f/30);for(int i=0;i<144;++i)scale144=advanceScale(scale144,1,1.f/144);
    ok&=std::abs(scale30-scale144)<.0001;
    glBindFramebuffer(GL_FRAMEBUFFER,0);glDeleteFramebuffers(1,&framebuffer);glDeleteTextures(1,&target);
    ok&=noError("GPU math validation");std::cout<<"GPU math (18 cases), mesh, toggles, FPS-independent scale: "<<(ok?"PASS":"FAIL")<<'\n';return ok;
}
bool capture(Scene& scene,GLFWwindow* window,const std::filesystem::path& folder){
    State s;overview();bool ok=verifyMath(scene,folder.parent_path()/"verification");
    auto shot=[&](const char* name,float time=0){scene.render(s,time);ok&=saveFrame(folder/name);glfwSwapBuffers(window);glfwPollEvents();};
    shot("01-stand.png");s.blinn=false;shot("02-phong.png");s.blinn=true;shot("03-blinn.png");
    s.specmap=false;shot("04-no-specmap.png");s.specmap=true;s.attenuation=false;shot("05-no-attenuation.png");
    s.attenuation=true;s.spotlight=true;shot("06-spotlight.png");s.spotlight=false;
    closeup();shot("07-closeup-E.png",6);overview();return ok;
}
void rawVideo(Scene& scene,GLFWwindow* window){
#ifdef _WIN32
    _setmode(_fileno(stdout),_O_BINARY);
#endif
    overview();State s;std::vector<unsigned char> pixels(width*height*3),flipped(pixels.size());
    constexpr int fps=24,seconds=36;
    for(int frame=0;frame<fps*seconds;++frame){
        if(frame==24*fps)toggle(s,GLFW_KEY_P); // SAME P handler used by the interactive controls
        scene.render(s,float(frame)/fps);glFinish();glPixelStorei(GL_PACK_ALIGNMENT,1);glReadBuffer(GL_BACK);
        glReadPixels(0,0,width,height,GL_RGB,GL_UNSIGNED_BYTE,pixels.data());
        for(int y=0;y<height;++y)std::copy_n(pixels.data()+(height-1-y)*width*3,width*3,flipped.data()+y*width*3);
        if(std::fwrite(flipped.data(),1,flipped.size(),stdout)!=flipped.size())throw std::runtime_error("Video pipe closed");
        glfwSwapBuffers(window);glfwPollEvents();
    }
    if(!noError("video"))throw std::runtime_error("Video render GL error");
    std::cerr<<"Video: 864 genuine OpenGL frames, 36 seconds, 24 fps, P switch at t=24s\n";
}
}
int main(int argc,char** argv){
    bool video=argc>1&&std::string(argv[1])=="--video-raw";
    if(video)std::cout.rdbuf(std::cerr.rdbuf());
    auto* window=gl_app::start("Week14 SRS - Material stand",1280,800,!video);if(!window)return 1;
    prepareWindow(window);overview();int result=0;
    try{
        Scene scene;
        if(argc==3&&std::string(argv[1])=="--capture")result=capture(scene,window,argv[2])?0:1;
        else if(video)rawVideo(scene,window);
        else{
            State s;gl_app::Keyboard keys(window);glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);
            std::cout<<"B: Phong/Blinn | M: specular map | N: attenuation | P: spotlight\n"
                     <<"[]: shininess x0.5..4 | WASD/mouse: camera | 1: overview | 2: E closeup\n"
                     <<"L: pause light | F12: screenshot | Tab: cursor | Esc: exit\n";
            double last=glfwGetTime();float animationTime=0;double titleTime=-1;
            while(!glfwWindowShouldClose(window)){
                glfwPollEvents();double now=glfwGetTime();float dt=float(now-last);last=now;cameraInput(window,keys,dt);
                if(keys.pressed(GLFW_KEY_R)||keys.pressed(GLFW_KEY_1))overview();
                if(keys.pressed(GLFW_KEY_2))closeup();
                for(int key:{GLFW_KEY_B,GLFW_KEY_M,GLFW_KEY_N,GLFW_KEY_P,GLFW_KEY_L})if(keys.pressed(key))toggle(s,key);
                s.shininessScale=advanceScale(s.shininessScale,float(keys.held(GLFW_KEY_RIGHT_BRACKET))-float(keys.held(GLFW_KEY_LEFT_BRACKET)),dt);
                if(!s.paused)animationTime+=dt;
                if(width<=0||height<=0){glfwWaitEventsTimeout(.05);continue;}
                scene.render(s,animationTime);
                if(keys.pressed(GLFW_KEY_F12))saveFrame(std::filesystem::path(LAB_DIR)/"manual.png");
                if(now-titleTime>.1){glfwSetWindowTitle(window,("Week14 SRS | "+stateText(s)).c_str());titleTime=now;}
                glfwSwapBuffers(window);
            }
        }
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';result=1;}
    gl_app::finish(window);return result;
}
