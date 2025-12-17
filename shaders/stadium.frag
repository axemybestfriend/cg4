#version 330 core
out vec4 FragColor;

in VS_OUT{
  vec3 FragPos;
  vec3 Normal;
  vec2 TexCoords;
  vec4 FragPosLightSpace;
} fs_in;

uniform sampler2D grassTex;
uniform sampler2D asphaltTex;
uniform sampler2D trackTex;
uniform sampler2D shadowMap;

uniform vec3 viewPos;

struct DirLight { vec3 direction; vec3 color; };
uniform DirLight dirLight;

struct SpotLight{
  vec3 position; vec3 direction; vec3 color;
  float cutOff; float outerCutOff;
  float constant; float linear; float quadratic;
};
#define NR_SPOT_LIGHTS 4
uniform SpotLight spotLights[NR_SPOT_LIGHTS];

uniform float fieldLength;
uniform float fieldWidth;
uniform float trackWidth;
uniform float laneWidth;
uniform float lineWidth;
uniform float fieldToTrackGap;

float lineMask(float d){ return 1.0 - smoothstep(0.0, lineWidth, d); }

float ShadowPCF(vec4 fragPosLightSpace, vec3 N, vec3 L){
  vec3 proj = fragPosLightSpace.xyz / fragPosLightSpace.w;
  proj = proj * 0.5 + 0.5;
  if(proj.z > 1.0) return 0.0;

  float bias = max(0.0015 * (1.0 - dot(N,L)), 0.0006);
  vec2 texel = 1.0 / vec2(textureSize(shadowMap,0));
  float s = 0.0;
  for(int x=-1;x<=1;x++)
    for(int y=-1;y<=1;y++){
      float closest = texture(shadowMap, proj.xy + vec2(x,y)*texel).r;
      s += (proj.z - bias > closest) ? 1.0 : 0.0;
    }
  return s/9.0;
}

vec3 CalcSpot(SpotLight light, vec3 N, vec3 fragPos){
  vec3 toL = light.position - fragPos;
  float dist = length(toL);
  vec3 L = normalize(toL);

  float theta = dot(L, normalize(-light.direction));
  float eps = light.cutOff - light.outerCutOff;
  float inten = clamp((theta - light.outerCutOff)/eps, 0.0, 1.0);

  float diff = max(dot(N,L),0.0);
  float att = 1.0 / (light.constant + light.linear*dist + light.quadratic*dist*dist);
  return diff * light.color * inten * att;
}

void main(){
  float x = fs_in.FragPos.x;
  float z = fs_in.FragPos.z;

  float halfX = fieldLength*0.5;
  float halfZ = fieldWidth*0.5;

  bool inField = abs(x)<=halfX && abs(z)<=halfZ;

  // oval track axis
  float straightLen = fieldLength - fieldWidth;
  float halfStraight = straightLen*0.5;
  float R = halfZ + fieldToTrackGap + trackWidth*0.5;

  float distToCenterLine;
  if(abs(x)<=halfStraight) distToCenterLine = abs(abs(z) - R);
  else{
    float cx = sign(x)*halfStraight;
    distToCenterLine = abs(length(vec2(x-cx,z)) - R);
  }
  bool inTrack = (distToCenterLine < trackWidth*0.5) && !inField;

  vec3 grass   = texture(grassTex,   fs_in.TexCoords*8.0).rgb;
  vec3 asphalt = texture(asphaltTex, fs_in.TexCoords*4.0).rgb;
  vec3 track   = texture(trackTex,   fs_in.TexCoords*6.0).rgb;

  vec3 baseColor = asphalt;
  float line = 0.0;

  // football markings
  if(inField){
    baseColor = grass;

    line = max(line, lineMask(abs(abs(x) - halfX)));
    line = max(line, lineMask(abs(abs(z) - halfZ)));
    line = max(line, lineMask(abs(x))); // center line
    line = max(line, lineMask(abs(length(vec2(x,z)) - 9.15))); // center circle

    float penaltyX = halfX - 16.5;
    float goalX = halfX - 5.5;
    float penaltyHalfW = 40.3*0.5;
    float goalHalfW = 18.3*0.5;

    if(x > penaltyX && abs(z) < penaltyHalfW) line = max(line, lineMask(abs(x - penaltyX)));
    if(x > goalX    && abs(z) < goalHalfW)   line = max(line, lineMask(abs(x - goalX)));
    if(x > penaltyX) line = max(line, lineMask(abs(abs(z) - penaltyHalfW)));
    if(x > goalX)    line = max(line, lineMask(abs(abs(z) - goalHalfW)));

    if(x < -penaltyX && abs(z) < penaltyHalfW) line = max(line, lineMask(abs(x + penaltyX)));
    if(x < -goalX    && abs(z) < goalHalfW)    line = max(line, lineMask(abs(x + goalX)));
    if(x < -penaltyX) line = max(line, lineMask(abs(abs(z) - penaltyHalfW)));
    if(x < -goalX)    line = max(line, lineMask(abs(abs(z) - goalHalfW)));

    vec2 corners[4] = vec2[](
      vec2( halfX, halfZ), vec2(-halfX, halfZ),
      vec2( halfX,-halfZ), vec2(-halfX,-halfZ)
    );
    for(int i=0;i<4;i++){
      float d = length(vec2(x,z) - corners[i]);
      if(abs(d - 1.0) < lineWidth) line = 1.0;
    }
  }

  // track lanes
  if(inTrack){
    baseColor = track;
    float laneIndex = distToCenterLine / laneWidth;
    float edge = abs(fract(laneIndex) - 0.5);
    float laneLine = 1.0 - smoothstep(0.45, 0.5, edge);
    baseColor = mix(baseColor, vec3(1.0), laneLine);
  }

  baseColor = mix(baseColor, vec3(1.0), clamp(line,0.0,1.0));

  vec3 N = normalize(fs_in.Normal);
  vec3 V = normalize(viewPos - fs_in.FragPos);
  vec3 Ld = normalize(-dirLight.direction);

  vec3 ambient = 0.18 * baseColor;
  float diff = max(dot(N,Ld),0.0);
  vec3 diffuse = diff * baseColor;

  vec3 Rr = reflect(-Ld, N);
  float spec = pow(max(dot(V,Rr),0.0), 32.0);
  vec3 specular = vec3(0.08) * spec;

  float shadow = ShadowPCF(fs_in.FragPosLightSpace, N, Ld);

  vec3 lighting = ambient + (1.0-shadow) * (diffuse + specular);

  for(int i=0;i<NR_SPOT_LIGHTS;i++)
    lighting += CalcSpot(spotLights[i], N, fs_in.FragPos) * baseColor;

  lighting *= dirLight.color;

  float gamma = 2.2;
  vec3 outColor = pow(max(lighting, vec3(0.0)), vec3(1.0/gamma));
  FragColor = vec4(outColor,1.0);
}