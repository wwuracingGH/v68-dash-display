#version 300 es

precision mediump float;

// Input vertex attributes (from vertex shader)
in vec3 fragPosition;
in vec2 fragTexCoord;
in vec4 fragColor;
in vec3 fragNormal;
in vec4 frag_pos_ls;

// Input uniform values
uniform sampler2D texture0;
uniform sampler2D shadow_tex;
uniform vec4 colDiffuse;

// NOTE: Add your custom variables here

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
uniform vec4 ambient;
uniform vec3 viewPos;

out vec4 outcol;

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

const float exposure = 2.0f;

void main()
{
    // Texel color fetching from texture sampler
    vec4 texelColor = texture2D(texture0, fragTexCoord);
    vec3 lightDot = vec3(0.0);
    vec3 normal = normalize(fragNormal);
    vec3 viewD = normalize(viewPos - fragPosition);
    vec3 specular = vec3(0.0);

    vec4 tint = colDiffuse*fragColor;

    // NOTE: Implement here your fragment shader code

    vec3 light = vec3(0.0);
    
    for (int i = 0; i < MAX_LIGHTS; i++)
    {
        if (lights[i].enabled == 1)
        {

            if (lights[i].type == LIGHT_DIRECTIONAL)
            {
                light = -normalize(lights[i].target - lights[i].position);
            }

            if (lights[i].type == LIGHT_POINT)
            {
                light = normalize(lights[i].position - fragPosition);
            }

            // Valve style half lambert
            float NdotL = max(dot(normal, light) / 2.0 + 0.5, 0.0);
            lightDot += lights[i].color.rgb * NdotL * (1.0 - shadow_calc(normal, light));

            //float specCo = 0.0;
            //if (NdotL > 0.0) specCo = pow(max(0.0, dot(viewD, reflect(-(light), normal))), 0.0); // 16 refers to shine
            //specular += specCo;
        }
    }

    vec4 finalColor = (texelColor * ((tint + vec4(specular, 1.0)) * vec4(lightDot, 1.0)));
    finalColor += tint*(ambient/10.0);


    const float gamma = 1.2;
    vec3 mapped = jodieTonemap(vec3(finalColor) * exposure);
    // gamma correction 
    mapped = pow(mapped, vec3(1.0 / gamma));

    outcol = vec4(mapped, 1.0);
}
