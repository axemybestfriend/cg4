#version 330 core
layout(location=0) in vec3 aPos;
layout(location=1) in vec3 aNormal;
layout(location=2) in vec2 aTex;
layout(location=3) in mat4 instanceModel;

out VS_OUT{
  vec3 FragPos;
  vec3 Normal;
  vec2 TexCoords;
  vec4 FragPosLightSpace;
} vs_out;

uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightSpaceMatrix;

void main(){
  vec4 wPos = instanceModel * vec4(aPos,1.0);
  vs_out.FragPos = wPos.xyz;
  vs_out.Normal = mat3(transpose(inverse(instanceModel))) * aNormal;
  vs_out.TexCoords = aTex;
  vs_out.FragPosLightSpace = lightSpaceMatrix * wPos;
  gl_Position = projection * view * wPos;
}