// @Raddos copyright
#version 450 core

// Glavni prolaz za kaskadne mape senki. Fragment prvo izabere kaskadu
// prema svojoj udaljenosti od kamere, pa cita mapu iz tog sloja niza.

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vUV;

out vec4 FragColor;

uniform vec3 uViewPos;
uniform vec3 uLightDir;
uniform vec3 uLightColor;
uniform mat4 uView; // treba za dubinu u prostoru kamere, po njoj se bira kaskada

const int NUM_CASCADES = 4; // mora da se poklapa sa CascadedShadowMap::kNumCascades

uniform sampler2DArrayShadow uShadowMapArray;
uniform mat4 uLightSpaceMatrices[NUM_CASCADES];
uniform float uCascadeSplits[NUM_CASCADES];
uniform float uDepthBias;
uniform float uCascadeBlendMargin;

uniform sampler2D uDiffuseTexture;
uniform float uSpecularStrength;
uniform float uShininess;
uniform int uDebugMode; // 0 = normalno, 1 = samo albedo, 2 = UV kao boja, 3 = boje kaskada

const int MAX_FILL_LIGHTS = 8;
uniform vec3 uFillLightDir[MAX_FILL_LIGHTS];
uniform vec3 uFillLightColor[MAX_FILL_LIGHTS];
uniform int uFillLightCount;

// Prva kaskada cija je daleka granica iza fragmenta.
int SelectCascade(float viewSpaceDepth) {
    for (int i = 0; i < NUM_CASCADES; ++i) {
        if (viewSpaceDepth < uCascadeSplits[i]) return i;
    }
    return NUM_CASCADES - 1;
}

float ComputeShadowCSM(int cascade) {
    vec4 posLightSpace = uLightSpaceMatrices[cascade] * vec4(vWorldPos, 1.0);
    vec3 projCoords = posLightSpace.xyz / posLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;

    if (projCoords.z > 1.0) return 0.0;

    // Kod niza tekstura cetvrta koordinata je referentna dubina, a treca je sloj.
    return 1.0 - texture(uShadowMapArray, vec4(projCoords.xy, float(cascade), projCoords.z - uDepthBias));
}

void main() {
    if (uDebugMode == 2) {
        FragColor = vec4(vUV, 0.0, 1.0);
        return;
    }

    vec3 normal = normalize(vNormal);
    vec3 lightDir = normalize(-uLightDir);
    vec3 viewDir = normalize(uViewPos - vWorldPos);
    vec3 halfwayDir = normalize(lightDir + viewDir);

    vec3 albedo = texture(uDiffuseTexture, vUV).rgb * vec3(0.8);

    if (uDebugMode == 1) {
        FragColor = vec4(albedo, 1.0);
        return;
    }

    float diff = max(dot(normal, lightDir), 0.0);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), uShininess);

    vec3 ambient = 0.15 * uLightColor * albedo;
    vec3 diffuse = diff * uLightColor * albedo;
    vec3 specular = uSpecularStrength * spec * uLightColor;

    for (int i = 0; i < uFillLightCount; ++i) {
        vec3 fillDir = normalize(-uFillLightDir[i]);
        vec3 fillHalfway = normalize(fillDir + viewDir);
        float fillDiff = max(dot(normal, fillDir), 0.0);
        float fillSpec = pow(max(dot(normal, fillHalfway), 0.0), uShininess);
        diffuse += fillDiff * uFillLightColor[i] * albedo;
        specular += uSpecularStrength * fillSpec * uFillLightColor[i];
    }

    // Kamera gleda niz -Z, pa je dubina ispred kamere negativna - otud minus.
    float viewSpaceDepth = -(uView * vec4(vWorldPos, 1.0)).z;
    int cascade = SelectCascade(viewSpaceDepth);

    // Debug: svaka kaskada svojom bojom. Najbrzi nacin da se vidi kako
    // lambda pomera granice - mnogo jasnije nego gledati brojeve.
    if (uDebugMode == 3) {
        vec3 cascadeColors[4] = vec3[4](vec3(1.0, 0.2, 0.2), vec3(0.2, 1.0, 0.2), vec3(0.2, 0.2, 1.0), vec3(1.0, 1.0, 0.2));
        FragColor = vec4(cascadeColors[cascade], 1.0);
        return;
    }

    float shadow = ComputeShadowCSM(cascade);

    // Pretapanje izmedju kaskada: u poslednjih uCascadeBlendMargin jedinica
    // pre granice postepeno prelazim na senku sledece kaskade. Bez toga se
    // na granici vidi ostar "sav" gde rezolucija senke naglo opadne.
    // Cena: u toj zoni se mapa cita dva puta.
    if (cascade < NUM_CASCADES - 1) {
        float distToSplit = uCascadeSplits[cascade] - viewSpaceDepth;
        if (uCascadeBlendMargin > 0.0 && distToSplit < uCascadeBlendMargin) {
            float shadowNext = ComputeShadowCSM(cascade + 1);
            float t = clamp(distToSplit / uCascadeBlendMargin, 0.0, 1.0);
            shadow = mix(shadowNext, shadow, t);
        }
    }

    vec3 result = ambient + (1.0 - shadow) * (diffuse + specular);

    FragColor = vec4(result, 1.0);
}
