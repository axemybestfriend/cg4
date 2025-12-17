#version 330 core
out vec4 FragColor;

in VS_OUT {
    vec3 FragPos;
    vec3 Normal;
    vec2 TexCoords;
    vec4 FragPosLightSpace;
} fs_in;

in float ao;

// ===== textures =====
uniform sampler2D grassTex;
uniform sampler2D trackTex;
uniform sampler2D asphaltTex;
uniform sampler2D shadowMap;

// ===== stadium params =====
uniform float fieldLength;
uniform float fieldWidth;
uniform float fieldToTrackGap;
uniform float trackWidth;
uniform float laneWidth;
uniform float lineWidth;

uniform float spotIntensityMul;


// toggles
uniform bool spotEnabled;
uniform bool sunShadowsEnabled;

// ===== camera =====
uniform vec3 viewPos;

// ===== lights =====
struct DirLight {
    vec3 direction;
    vec3 color;
};
uniform DirLight dirLight;

struct SpotLight {
    vec3 position;
    vec3 direction;
    vec3 color;
    float cutOff;
    float outerCutOff;
    float constant;
    float linear;
    float quadratic;
};
#define NR_SPOT_LIGHTS 4
uniform SpotLight spotLights[NR_SPOT_LIGHTS];

// ===================================================
float lineMask(float d)
{
    return 1.0 - smoothstep(0.0, lineWidth, d);
}

// ===================================================
float ShadowPCF(vec4 fragPosLightSpace, vec3 N, vec3 L)
{
    vec3 proj = fragPosLightSpace.xyz / fragPosLightSpace.w;
    proj = proj * 0.5 + 0.5;

    if (proj.z > 1.0) return 0.0;

    float bias = max(0.0015 * (1.0 - dot(N, L)), 0.0006);
    vec2 texel = 1.0 / vec2(textureSize(shadowMap, 0));

    float shadow = 0.0;
    for (int x = -1; x <= 1; x++)
        for (int y = -1; y <= 1; y++)
        {
            float d = texture(shadowMap, proj.xy + vec2(x,y)*texel).r;
            shadow += (proj.z - bias > d) ? 1.0 : 0.0;
        }

    return shadow / 9.0;
}

// ===================================================
vec3 CalcSpotLight(SpotLight light, vec3 N)
{
    vec3 toL = light.position - fs_in.FragPos;
    float dist = length(toL);
    vec3 L = normalize(toL);

    float theta = dot(L, normalize(-light.direction));
    float eps = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / eps, 0.0, 1.0);

    float diff = max(dot(N, L), 0.0);
    float atten = 1.0 / (light.constant +
                         light.linear * dist +
                         light.quadratic * dist * dist);

    return diff * light.color * intensity * atten * spotIntensityMul;
}

// ===================================================
void main()
{
    float x = fs_in.FragPos.x;
    float z = fs_in.FragPos.z;

    float halfFieldX = fieldLength * 0.5;
    float halfFieldZ = fieldWidth  * 0.5;

    // ===== oval geometry =====
    float straightLen  = fieldLength - fieldWidth;
    float halfStraight = straightLen * 0.5;

    float innerRadius = halfFieldZ + fieldToTrackGap;

    float signedDist;

    if (abs(x) <= halfStraight)
        signedDist = abs(z) - innerRadius;
    else
    {
        float cx = sign(x) * halfStraight;
        signedDist = length(vec2(x - cx, z)) - innerRadius;
    }

    // ===== ZONES =====
    bool inField = abs(x) <= halfFieldX && abs(z) <= halfFieldZ;
    bool inGrass = signedDist >= -fieldToTrackGap && signedDist < 0.0;
    bool inTrack = signedDist >= 0.0 && signedDist <= trackWidth;
    bool inAsph  = signedDist > trackWidth;

    // ===== textures =====
    vec3 grass   = texture(grassTex,   fs_in.TexCoords * 8.0).rgb;
    vec3 track   = texture(trackTex,   fs_in.TexCoords * 6.0).rgb;
    vec3 asphalt = texture(asphaltTex, fs_in.TexCoords * 4.0).rgb;

    vec3 baseColor;

    if (inField || inGrass)
        baseColor = grass;
    else if (inTrack)
        baseColor = track;
    else
        baseColor = asphalt;

    // ================= FOOTBALL FIELD MARKINGS =================
    float line = 0.0;

    if (inField)
    {
        // ---------- outer border ----------
        line = max(line, lineMask(abs(abs(x) - halfFieldX)));
        line = max(line, lineMask(abs(abs(z) - halfFieldZ)));

        // ---------- center line ----------
        line = max(line, lineMask(abs(x)));

        // ---------- center circle (r = 9.15) ----------
        line = max(line, lineMask(abs(length(vec2(x, z)) - 9.15)));

        // ---------- penalty & goal areas ----------
        float penaltyX = halfFieldX - 16.5;
        float goalX    = halfFieldX - 5.5;

        float penaltyHalfW = 40.3 * 0.5;
        float goalHalfW    = 18.3 * 0.5;

        // RIGHT side boxes
        if (x >= penaltyX && x <= halfFieldX && abs(z) <= penaltyHalfW)
            line = max(line, lineMask(abs(x - penaltyX)));

        if (x >= goalX && x <= halfFieldX && abs(z) <= goalHalfW)
            line = max(line, lineMask(abs(x - goalX)));

        if (x >= penaltyX && x <= halfFieldX)
            line = max(line, lineMask(abs(abs(z) - penaltyHalfW)));

        if (x >= goalX && x <= halfFieldX)
            line = max(line, lineMask(abs(abs(z) - goalHalfW)));

        // LEFT side boxes
        if (x <= -penaltyX && x >= -halfFieldX && abs(z) <= penaltyHalfW)
            line = max(line, lineMask(abs(x + penaltyX)));

        if (x <= -goalX && x >= -halfFieldX && abs(z) <= goalHalfW)
            line = max(line, lineMask(abs(x + goalX)));

        if (x <= -penaltyX && x >= -halfFieldX)
            line = max(line, lineMask(abs(abs(z) - penaltyHalfW)));

        if (x <= -goalX && x >= -halfFieldX)
            line = max(line, lineMask(abs(abs(z) - goalHalfW)));

        // ---------- corner arcs (r = 1.0) ----------
        vec2 corners[4] = vec2[](
            vec2( halfFieldX,  halfFieldZ),
            vec2(-halfFieldX,  halfFieldZ),
            vec2( halfFieldX, -halfFieldZ),
            vec2(-halfFieldX, -halfFieldZ)
        );

        for (int i = 0; i < 4; i++)
        {
            float d = length(vec2(x, z) - corners[i]);

            // ограничиваем дугу ТОЛЬКО внутри поля
            if (abs(x) >= halfFieldX - 1.5 && abs(z) >= halfFieldZ - 1.5)
                line = max(line, lineMask(abs(d - 1.0)));
        }
    }

    if (inField)
        baseColor = mix(baseColor, vec3(1.0), clamp(line, 0.0, 1.0));

    // ===== track lines =====
    if (inTrack)
    {
        float local = mod(signedDist + 0.0001, laneWidth);
        if (local < lineWidth)
            baseColor = vec3(1.0);
    }

    // ===== lighting =====
    vec3 N = normalize(fs_in.Normal);
    vec3 V = normalize(viewPos - fs_in.FragPos);

    // ---- SUN (directional) ----
    vec3 Ld = normalize(-dirLight.direction);
    float diff = max(dot(N, Ld), 0.0);

    vec3 R = reflect(-Ld, N);
    float spec = pow(max(dot(V, R), 0.0), 32.0);

    float shadow = sunShadowsEnabled ? ShadowPCF(fs_in.FragPosLightSpace, N, Ld) : 0.0;

    vec3 sunAmbient  = 0.18 * baseColor * dirLight.color;
    vec3 sunDiffuse  = diff * baseColor * dirLight.color;
    vec3 sunSpecular = vec3(0.08) * spec * dirLight.color;

    vec3 lighting = sunAmbient + (1.0 - shadow) * (sunDiffuse + sunSpecular);

    // ---- AO ----
    float aoSafe = max(ao, 0.35);
    lighting *= aoSafe;

    // ---- SPOTLIGHTS ----
    if (spotEnabled) {
        for (int i = 0; i < NR_SPOT_LIGHTS; i++)
            lighting += CalcSpotLight(spotLights[i], N) * baseColor;
    }

    vec3 outColor = pow(max(lighting, vec3(0.0)), vec3(1.0 / 2.2));
    FragColor = vec4(outColor, 1.0);
}
