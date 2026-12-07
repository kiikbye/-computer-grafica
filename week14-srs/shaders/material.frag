#version 330 core
struct Material { sampler2D diffuse; sampler2D specularMap; vec3 specular; float shininess; };
struct Light { vec3 position, direction, ambient, diffuse, specular; float Kc, Kl, Kq, cutOff, outerCutOff; };
uniform Material material;
uniform Light light;
uniform vec3 viewPos;
uniform bool useBlinn, useSpecMap, useAttenuation, useSpotlight;
// The diagnostic branch runs the SAME math on an RGBA32F framebuffer.
uniform int diagnostic;
uniform float diagnosticValue;
uniform vec3 diagnosticL, diagnosticV;
in vec3 worldPos, normal;
in vec2 uv;
out vec4 FragColor;
float specularPower(float cosine,float exponent){return pow(max(cosine,0.0),exponent);}
float attenuationAt(float d){return 1.0/(light.Kc+light.Kl*d+light.Kq*d*d);}
float coneIntensity(float theta){
    float epsilon=light.cutOff-light.outerCutOff;
    if(epsilon<=0.000001)return step(light.cutOff,theta); // defined hard edge for equal cutoffs
    return clamp((theta-light.outerCutOff)/epsilon,0.0,1.0);
}
void main(){
    if(diagnostic!=0){
        float value=0.0;
        if(diagnostic==1)value=specularPower(0.9,diagnosticValue);
        else if(diagnostic==2)value=attenuationAt(diagnosticValue);
        else if(diagnostic==3)value=coneIntensity(cos(radians(diagnosticValue)));
        else {
            vec3 n=vec3(0,1,0),l=normalize(diagnosticL),v=normalize(diagnosticV);
            float rv=max(dot(reflect(-l,n),v),0.0),nh=max(dot(n,normalize(l+v)),0.0);
            FragColor=vec4(rv,nh,specularPower(rv,32.0),specularPower(nh,32.0));return;
        }
        FragColor=vec4(value,value,value,1);return;
    }
    vec3 N=normalize(normal);
    vec3 L=normalize(light.position-worldPos);
    vec3 V=normalize(viewPos-worldPos);
    vec3 H=normalize(L+V);
    float lambert=max(dot(N,L),0.0);
    float spec=useBlinn ? specularPower(dot(N,H),material.shininess)
                       : specularPower(dot(reflect(-L,N),V),material.shininess);
    if(lambert<=0.0)spec=0.0; // no highlights on a surface facing away from the light
    vec3 albedo=texture(material.diffuse,uv).rgb;
    float mask=useSpecMap?texture(material.specularMap,uv).r:1.0;
    vec3 ambient=light.ambient*albedo;
    vec3 diffuse=light.diffuse*lambert*albedo;
    vec3 specular=light.specular*material.specular*mask*spec;
    if(useSpotlight){
        float intensity=coneIntensity(dot(L,normalize(-light.direction)));
        diffuse*=intensity;specular*=intensity; // ambient is not affected by the cone
    }
    float attenuation=useAttenuation?attenuationAt(length(light.position-worldPos)):1.0;
    // Distance attenuation affects ALL THREE components, including ambient.
    FragColor=vec4((ambient+diffuse+specular)*attenuation,1.0);
}
