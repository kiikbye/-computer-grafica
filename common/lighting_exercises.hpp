#pragma once
#include "lighting_support.hpp"
namespace exercises {
struct Material {glm::vec3 specular{1};float shininess=32;const char* name="custom";};
struct State {
    bool orbit=false,noMax=false,wrongNormal=false,stretched=false,gouraud=false,directional=false,colored=false,twoLights=false;
    bool blinn=true,spot=false,chain=false,lampVisible=true,slab=false;
    int mapMode=0,attenuation=0;float ambient=.1f;Material material;
};
const char* vertex=R"(#version 330 core
layout(location=0)in vec3 aPos;layout(location=1)in vec2 aUV;layout(location=2)in vec3 aNormal;
uniform mat4 model,view,projection;uniform mat3 normalMatrix;
uniform vec3 lightPos,lightColor,lightDirection;uniform float ambientStrength;
uniform bool directional,noMax;
out vec3 FragPos,Normal,LightResult;out vec2 vTexCoord;
void main(){
 FragPos=vec3(model*vec4(aPos,1));Normal=normalMatrix*aNormal;vTexCoord=aUV;
 vec3 L=directional?normalize(-lightDirection):normalize(lightPos-FragPos);
 float d=dot(normalize(Normal),L);if(!noMax)d=max(d,0.0);
 LightResult=(ambientStrength+d)*lightColor;
 gl_Position=projection*view*vec4(FragPos,1);
})";
const char* fragment=R"(#version 330 core
struct Material {vec3 ambient,diffuse,specular;float shininess;};
struct Light {vec3 position,ambient,diffuse,specular,direction;float Kc,Kl,Kq,cutOff,outerCutOff;};
uniform Material material;uniform Light light;
uniform sampler2D diffuseMap,specularMap;
uniform vec3 viewPos,lightPos,lightColor,lightDirection,secondPos;
uniform bool advanced,useBlinn,gouraud,noMax,directional,twoLights,spot;
uniform int mapMode;uniform float ambientStrength;
in vec3 FragPos,Normal,LightResult;in vec2 vTexCoord;out vec4 FragColor;
vec3 contribution(vec3 pos,vec3 color){
 vec3 N=normalize(Normal),L=normalize(pos-FragPos),V=normalize(viewPos-FragPos);
 float lambert=max(dot(N,L),0.0);
 vec3 H=normalize(L+V);vec3 R=reflect(-L,N);
 float spec=pow(max(useBlinn?dot(N,H):dot(R,V),0.0),material.shininess);
 if(lambert<=0.0)spec=0.0;
 vec3 mask=texture(specularMap,vTexCoord).rgb;
 if(mapMode==1)mask=vec3(1);if(mapMode==2)mask=vec3(1)-mask;
 vec3 a=light.ambient*material.ambient*texture(diffuseMap,vTexCoord).rgb;
 vec3 d=light.diffuse*material.diffuse*lambert*texture(diffuseMap,vTexCoord).rgb;
 vec3 s=light.specular*material.specular*spec*mask;
 if(spot){float t=dot(L,normalize(-light.direction));float intensity=clamp((t-light.outerCutOff)/(light.cutOff-light.outerCutOff),0.0,1.0);d*=intensity;s*=intensity;}
 float distance=length(pos-FragPos);float att=1.0/(light.Kc+light.Kl*distance+light.Kq*distance*distance);
 return (a+d+s)*att*color;
}
void main(){
 if(advanced){vec3 c=contribution(light.position,twoLights?vec3(1,.12,.08):lightColor);
  if(twoLights)c+=contribution(secondPos,vec3(.08,.2,1));FragColor=vec4(c,1);return;}
 vec3 N=normalize(Normal),L=directional?normalize(-lightDirection):normalize(lightPos-FragPos);
 float d=dot(N,L);if(!noMax)d=max(d,0.0);
 vec3 c=gouraud?LightResult:(ambientStrength+d)*lightColor;
 if(twoLights){vec3 L2=normalize(secondPos-FragPos);c=vec3(ambientStrength)+max(dot(N,L),0.0)*vec3(1,.1,.1)+max(dot(N,L2),0.0)*vec3(.1,.2,1);}
 FragColor=vec4(c,1)*texture(diffuseMap,vTexCoord);
})";
inline void defaultCamera(){camPos={2.2f,1.4f,4.5f};front=glm::normalize(-camPos);yaw=glm::degrees(std::atan2(front.z,front.x));pitch=glm::degrees(std::asin(front.y));fov=40;firstMouse=true;}
inline void setCamera(glm::vec3 pos,glm::vec3 target,float angle=40){camPos=pos;front=glm::normalize(target-pos);yaw=glm::degrees(std::atan2(front.z,front.x));pitch=glm::degrees(std::asin(front.y));fov=angle;firstMouse=true;}
inline float advanceAmbient(float x,float axis,float dt){return std::clamp(x+.3f*axis*dt,0.f,.5f);}
inline float advanceShininess(float x,float axis,float dt){return std::clamp(x*std::exp(1.5f*axis*dt),2.f,256.f);}
struct Lab {
 Cube cube;Hud hud;GLuint p,lamp,diffuse,specular=0;glm::vec3 fixedLight{1.2f,1,2};
 Lab(){
  // Rebind the packed cube to the required shader locations: position 0, UV 1, normal 2.
  glBindVertexArray(cube.vao);glBindBuffer(GL_ARRAY_BUFFER,cube.vbo);
  glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*sizeof(float),nullptr);glEnableVertexAttribArray(0);
  glVertexAttribPointer(1,2,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(3*sizeof(float)));glEnableVertexAttribArray(1);
  glVertexAttribPointer(2,3,GL_FLOAT,GL_FALSE,8*sizeof(float),(void*)(5*sizeof(float)));glEnableVertexAttribArray(2);
  p=gl_app::buildProgram(vertex,fragment);lamp=gl_app::buildProgram(flatVertex,flatFragment);
  if(!p||!lamp)throw std::runtime_error("Lighting shader failed");
  diffuse=loadAsset("container.png");if(LAB_WEEK==14){specular=loadAsset("container_specular.png");fixedLight={-1.2f,-1,2};}
 }
 ~Lab(){glDeleteProgram(p);glDeleteProgram(lamp);glDeleteTextures(1,&diffuse);if(specular)glDeleteTextures(1,&specular);}
 std::string title(const State& s){std::ostringstream o;o<<"WEEK "<<LAB_WEEK<<" | "<<(LAB_WEEK==13?(s.gouraud?"GOURAUD":"PER FRAGMENT"):(s.blinn?"BLINN":"PHONG"))
 <<" | ambient "<<std::fixed<<std::setprecision(2)<<s.ambient<<" | n "<<s.material.shininess<<" | map "<<s.mapMode<<" | att "<<s.attenuation<<" | "<<s.material.name;return o.str();}
 void render(const State& s,float time,bool hudOn=true){
  glViewport(0,0,width,height);glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glClearColor(.035f,.052f,.078f,1);glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);
  auto view=glm::lookAt(camPos,camPos+front,up),projection=glm::perspective(glm::radians(fov),float(width)/height,.05f,150.f);
  glm::vec3 lp=fixedLight;
  if(s.orbit)lp=LAB_WEEK==13?glm::vec3(1.5f*std::sin(time),1,1.5f*std::cos(time)):glm::vec3(2*std::sin(time*.7f),1+.5f*std::sin(time*.4f),2*std::cos(time*.7f));
  glm::vec3 lc=s.colored?glm::vec3(.5f+.5f*std::sin(time*2),.5f+.5f*std::sin(time*.7f),.5f+.5f*std::sin(time*1.3f)):glm::vec3(1);
  glUseProgram(p);matrix(p,"view",view);matrix(p,"projection",projection);vec(p,"viewPos",camPos);
  vec(p,"lightPos",lp);vec(p,"light.position",lp);vec(p,"lightColor",lc);vec(p,"lightDirection",{-.2f,-1,-.3f});vec(p,"secondPos",{-1.5f,.5f,2});
  uniform(p,"advanced",LAB_WEEK==14?1:0);uniform(p,"useBlinn",int(s.blinn));uniform(p,"gouraud",int(s.gouraud));uniform(p,"noMax",int(s.noMax));uniform(p,"directional",int(s.directional));uniform(p,"twoLights",int(s.twoLights));uniform(p,"spot",int(s.spot));uniform(p,"mapMode",s.mapMode);uniform(p,"ambientStrength",s.ambient);
  vec(p,"material.ambient",glm::vec3(1));vec(p,"material.diffuse",glm::vec3(1));vec(p,"material.specular",s.material.specular);uniform(p,"material.shininess",s.material.shininess);
  vec(p,"light.ambient",glm::vec3(.2f));vec(p,"light.diffuse",glm::vec3(.8f));vec(p,"light.specular",glm::vec3(1));
  const glm::vec3 att[]={{1,.09f,.032f},{1,.7f,1.8f},{1,.22f,.20f},{1,.045f,.0075f}};auto k=att[s.attenuation];
  uniform(p,"light.Kc",k.x);uniform(p,"light.Kl",k.y);uniform(p,"light.Kq",k.z);vec(p,"light.direction",glm::normalize(glm::vec3(0,0,-4)-lp));
  uniform(p,"light.cutOff",std::cos(glm::radians(12.5f)));uniform(p,"light.outerCutOff",std::cos(glm::radians(17.5f)));
  bindTexture(0,diffuse);bindTexture(1,specular);uniform(p,"diffuseMap",0);uniform(p,"specularMap",1);glBindVertexArray(cube.vao);
  int count=s.chain?9:s.directional?3:1;
  for(int i=0;i<count;++i){
   glm::mat4 model=glm::translate(glm::mat4(1),s.chain?glm::vec3(0,0,-5.f*i):s.directional?glm::vec3((i-1)*1.7f,0,-3.f*i):glm::vec3(0));
   if(s.slab)model=glm::scale(model,{3,.15f,3});
   if(s.stretched){model=glm::scale(model,{1,2.5f,1});model=glm::rotate(model,glm::radians(45.f),{0,0,1});}
   auto nm=s.wrongNormal?glm::mat3(model):glm::transpose(glm::inverse(glm::mat3(model)));
   matrix(p,"model",model);glUniformMatrix3fv(glGetUniformLocation(p,"normalMatrix"),1,GL_FALSE,glm::value_ptr(nm));glDrawArrays(GL_TRIANGLES,0,36);
  }
  glUseProgram(lamp);matrix(lamp,"view",view);matrix(lamp,"projection",projection);vec(lamp,"color",glm::vec3(1));matrix(lamp,"model",glm::scale(glm::translate(glm::mat4(1),lp),glm::vec3(.12f)));if(s.lampVisible)glDrawArrays(GL_TRIANGLES,0,36);
  if(s.twoLights){vec(lamp,"color",{.15f,.3f,1});matrix(lamp,"model",glm::scale(glm::translate(glm::mat4(1),glm::vec3(-1.5f,.5f,2)),glm::vec3(.12f)));glDrawArrays(GL_TRIANGLES,0,36);}
  if(hudOn){glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);hud.text(22,22,"COMPUTER GRAPHICS / LIGHTING LAB",2.5f,{.97f,.72f,.34f});hud.text(22,60,title(s),1.7f);
   hud.text(22,90,s.stretched?(s.wrongNormal?"NORMAL: mat3(model) [WRONG]":"NORMAL: transpose(inverse(model)) [CORRECT]"):"NORMAL: inverse-transpose / normalized per fragment",1.6f);
   hud.text(22,float(height-30),LAB_WEEK==13?"WASD mouse | O/L ambient | G Gouraud | X clamp | T stretch | N normal | J orbit | D directional | C color | V two lights":"WASD mouse | B model | [] shininess | 1/2/3 attenuation | M map | J orbit | F1/F2/F3 materials | P spot | C color | V two",1.3f);
  }
 }
};
inline bool capture(Lab& lab,GLFWwindow* w,const std::filesystem::path& dir){
 bool ok=checkMesh();State s;defaultCamera();
 auto shot=[&](const char* name,float time=0){lab.render(s,time);ok&=saveFrame(dir/(std::string(name)+".png"));glfwSwapBuffers(w);glfwPollEvents();};
 if(LAB_WEEK==13){
  shot("01-basic");s.orbit=true;shot("02-light-moving",1.8f);shot("02b-light-moving",3.6f);s.orbit=false;
  s.ambient=.4f;lab.fixedLight={0,0,-2};setCamera({2,1,4},{0,0,0});shot("03a-with-max");s.noMax=true;shot("03-no-max");s={};lab.fixedLight={1.2f,1,2};
  defaultCamera();camPos*=1.5f;s.stretched=true;s.wrongNormal=true;shot("04-wrong-normal");s.wrongNormal=false;shot("05-right-normal");
  s={};defaultCamera();s.ambient=0;shot("06-ambient-0");s.ambient=.1f;shot("06b-ambient-01");s.ambient=.5f;shot("07-ambient-05");
  s={};s.lampVisible=false;lab.fixedLight={0,0,1.2f};setCamera({0,0,3.3f},{0,0,0},35);s.gouraud=true;shot("08-gouraud");s.gouraud=false;shot("09-phong");
  defaultCamera();s.directional=true;shot("10-directional");s={};s.colored=true;shot("11-colored",2);s={};s.twoLights=true;shot("12-two-lights");
 }else{
  shot("01-basic");s.material.shininess=8;s.slab=true;s.mapMode=1;lab.fixedLight={-.5f,.8f,-.5f};setCamera({3,.35f,3},{0,0,0},48);s.blinn=false;shot("02-phong");s.blinn=true;shot("03-blinn");
  s={};defaultCamera();lab.fixedLight={-1.2f,-1,2};
  for(auto item:std::array<std::pair<float,const char*>,3>{{{2,"04-shin-2"},{32,"05-shin-32"},{256,"06-shin-256"}}}){s.material.shininess=item.first;shot(item.second);}
  s={};s.orbit=true;shot("07-light-moving",0);shot("07b-light-moving",2);shot("07c-light-moving",4);s={};s.chain=true;
  setCamera({12,9,13},{0,0,-18},38);s.attenuation=1;shot("08-att-7");s.attenuation=2;shot("08b-att-20");s.attenuation=3;shot("09-att-100");
  defaultCamera();s={};s.material.shininess=8;shot("09b-with-specmap");s.mapMode=1;shot("10-no-specmap");s.mapMode=2;shot("11-inverted-specmap");
  s={};s.material={glm::vec3(.1f),4,"rubber"};shot("12-rubber");s.material={glm::vec3(.6f),32,"plastic"};shot("13-plastic");s.material={glm::vec3(1),128,"chrome"};shot("14-chrome");
  s={};s.colored=true;shot("15-colored",2);s={};s.twoLights=true;shot("16-two-lights");s={};s.spot=true;shot("17-spotlight");
 }
 // Rates and limits are tested using the same update functions as the live controls.
 float a30=.1f,a144=.1f,n30=2,n144=2;for(int i=0;i<30;++i){a30=advanceAmbient(a30,1,1.f/30);n30=advanceShininess(n30,1,1.f/30);}for(int i=0;i<144;++i){a144=advanceAmbient(a144,1,1.f/144);n144=advanceShininess(n144,1,1.f/144);}
 ok&=std::abs(a30-a144)<1e-4&&std::abs(n30-n144)<1e-3&&advanceAmbient(.1f,1,10)==.5f&&advanceAmbient(.1f,-1,10)==0&&advanceShininess(32,1,10)==256&&advanceShininess(32,-1,10)==2;
 auto model=glm::scale(glm::mat4(1),glm::vec3(1,2.5f,1));model=glm::rotate(model,glm::radians(45.f),glm::vec3(0,0,1));
 auto wrong=glm::normalize(glm::mat3(model)*glm::vec3(1,0,0)),right=glm::normalize(glm::transpose(glm::inverse(glm::mat3(model)))*glm::vec3(1,0,0));
 std::cout<<"Normal calculation: wrong="<<wrong.x<<","<<wrong.y<<" correct="<<right.x<<","<<right.y<<" angle="<<glm::degrees(std::acos(glm::dot(wrong,right)))<<" degrees\n";
 ok&=noError("lab validation");std::cout<<"Mesh, capture, parameter rates and clamps: "<<(ok?"PASS":"FAIL")<<'\n';return ok;
}
inline int run(int argc,char** argv){
 auto* window=gl_app::start(LAB_WEEK==13?"Week13 - Normals and Lambert":"Week14 - Blinn-Phong",1280,800,true);if(!window)return 1;prepareWindow(window);defaultCamera();int result=0;
 try{Lab lab;if(argc==3&&std::string(argv[1])=="--capture")result=capture(lab,window,argv[2])?0:1;
 else{State s;gl_app::Keyboard keys(window);glfwSetInputMode(window,GLFW_CURSOR,GLFW_CURSOR_DISABLED);double previous=glfwGetTime(),titleTime=-1;
 while(!glfwWindowShouldClose(window)){glfwPollEvents();double now=glfwGetTime();float dt=float(now-previous);previous=now;cameraInput(window,keys,dt);if(keys.pressed(GLFW_KEY_R))defaultCamera();
 if(keys.pressed(GLFW_KEY_J))s.orbit=!s.orbit;if(keys.pressed(GLFW_KEY_C))s.colored=!s.colored;if(keys.pressed(GLFW_KEY_V))s.twoLights=!s.twoLights;
 if(LAB_WEEK==13){s.ambient=advanceAmbient(s.ambient,float(keys.held(GLFW_KEY_O))-float(keys.held(GLFW_KEY_L)),dt);if(keys.pressed(GLFW_KEY_G))s.gouraud=!s.gouraud;if(keys.pressed(GLFW_KEY_X))s.noMax=!s.noMax;if(keys.pressed(GLFW_KEY_T))s.stretched=!s.stretched;if(keys.pressed(GLFW_KEY_N))s.wrongNormal=!s.wrongNormal;if(keys.pressed(GLFW_KEY_D))s.directional=!s.directional;}
 else{s.material.shininess=advanceShininess(s.material.shininess,float(keys.held(GLFW_KEY_RIGHT_BRACKET))-float(keys.held(GLFW_KEY_LEFT_BRACKET)),dt);if(keys.pressed(GLFW_KEY_B))s.blinn=!s.blinn;if(keys.pressed(GLFW_KEY_M))s.mapMode=(s.mapMode+1)%3;if(keys.pressed(GLFW_KEY_P))s.spot=!s.spot;if(keys.pressed(GLFW_KEY_F))s.chain=!s.chain;
 for(int i=0;i<3;++i){if(keys.pressed(GLFW_KEY_1+i))s.attenuation=i+1;if(keys.pressed(GLFW_KEY_F1+i))s.material=i==0?Material{glm::vec3(.1f),4,"rubber"}:i==1?Material{glm::vec3(.6f),32,"plastic"}:Material{glm::vec3(1),128,"chrome"};}}
 if(width<=0||height<=0){glfwWaitEventsTimeout(.05);continue;}lab.render(s,float(now));if(keys.pressed(GLFW_KEY_F12))saveFrame(std::filesystem::path(ASSET_DIR).parent_path()/"manual.png");if(now-titleTime>.1){glfwSetWindowTitle(window,lab.title(s).c_str());titleTime=now;}glfwSwapBuffers(window);
 }}
 }catch(const std::exception& e){std::cerr<<e.what()<<'\n';result=1;}gl_app::finish(window);return result;
}
} // namespace exercises
