#version 300 es

precision mediump float;

uniform vec4 colDiffuse;
uniform float metallic;
uniform float roughness;
const float normal_scale = 1.0;
const float texture_scale = 1.0;

uniform vec3 ambient;

uniform sampler2D texture0;
uniform sampler2D norm_tex;
uniform sampler2D shadow_tex;
uniform samplerCube ibl_tex;

uniform vec3 viewPos;

#define     MAX_LIGHTS              4
#define     LIGHT_DIRECTIONAL       0
#define     LIGHT_POINT             1

struct Light {
    int enabled;
    int type;
    vec3 position;
    vec3 target;
    vec4 color;
};

// Input lighting values
uniform Light lights[MAX_LIGHTS];

in vec2 tex_cords;
in mat3 TBN;
in vec3 frag_pos;
in vec4 frag_pos_ls;

out vec4 outputColor;

const float PI = 3.14159265359;

// stolen from learn-opengl
float DistributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness*roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH*NdotH;

    float nom   = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return nom / denom;
}

float GeometrySchlickGGX(float NdotV, float roughness) {
    float r = (roughness + 1.0);
    float k = (r * r) / 8.0;

    float nom   = NdotV;
    float denom = NdotV * (1.0 - k) + k;

    return nom / denom;
}

float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness) {
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);

    return ggx1 * ggx2;
}

vec3 fresnelSchlick(float cosTheta, vec3 F0, float roughness) {
    return F0 + (max(vec3(1.0 - roughness), F0) - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

// stolen from a different learn-opengl
float shadow_calc(vec3 normal, vec3 light_dir) {
    vec3 ls_coords = frag_pos_ls.xyz / frag_pos_ls.w;
    ls_coords = ls_coords * 0.5 + 0.5;
    float currentDepth = ls_coords.z;

    float bias = max(0.01 * (1.0 - dot(normal, light_dir)), 0.0025);
    float accum_shadow = 0.0;
    vec2 texelSize = 1.0 / vec2(textureSize(shadow_tex, 0).xy);
    for(int x = -2; x <= 2; ++x) {
        for(int y = -2; y <= 2; ++y)
        {
            float pcfDepth = texture(shadow_tex, ls_coords.xy + (vec2(x, y) * texelSize)).r; 
            accum_shadow += (currentDepth - bias) > pcfDepth ? (1.0 / 25.0) : 0.0;        
        }
    }

    if(ls_coords.z > 1.0)
        accum_shadow = 0.0;

    return accum_shadow;
}

// i have no idea who jodie is but her tonemapping is bangin
vec3 jodieTonemap(vec3 c){
    float l = dot(c, vec3(0.2126, 0.7152, 0.0722));
    vec3 tc = c / (c + 1.0);
    return mix(c / (l + 1.0), tc, tc);
}

const float exposure = 0.05f;

void main() {
    vec3 tint = colDiffuse.xyz;
    vec3 L = -normalize(lights[0].position - lights[0].target);
    vec3 V = normalize(viewPos - frag_pos);
    vec3 H = normalize(L + V);

    vec3 N = texture(norm_tex, tex_cords * normal_scale).xyz;
    N = N * 2.0 - 1.0;
    N = normalize(TBN * N);

    vec3 albedo = texture(texture0, tex_cords * texture_scale).xyz * tint;

    vec3 F0 = vec3(0.04);
    F0 = mix(F0, albedo, metallic);

    float NDF = DistributionGGX(N, H, roughness);
    float G   = GeometrySmith(N, V, L, roughness);
    vec3  F   = fresnelSchlick(clamp(dot(H, V), 0.0, 1.0), F0, roughness);

    vec3 numerator    = NDF * G * F; 
    float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001;
    vec3 specular = numerator / denominator;
    
    vec3 kS = F;
    vec3 kD = vec3(1.0) - kS;
    kD *= 1.0 - metallic;

    float NdotL = max(dot(N, L), 0.0);
    vec3 sun_color = lights[0].color.xyz * 100.0;

    float shadow_mult = 1.0 - shadow_calc(N, L);
    vec3 Lo = (kD * albedo / PI + specular) * sun_color * NdotL * shadow_mult; 
    vec3 am = ambient; //(texture(ibl_tex, N).rgb + ambient) * albedo;

    if (isnan(am.x) || isnan(am.y) || isnan(am.z)) am = vec3(100.0, 100.0, 100.0);

    vec3 color = Lo + am;

    const float gamma = 2.2;
    vec3 mapped = jodieTonemap(color * exposure);
    // gamma correction 
    mapped = pow(mapped, vec3(1.0 / gamma));

    outputColor = vec4(mapped, 1.0);
}