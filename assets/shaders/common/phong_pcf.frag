// @Raddos copyright
#version 450 core

// Glavni prolaz za PCF: isto osvetljenje kao phong_basic.frag, ali se
// senka racuna kao prosek vise citanja oko fragmenta, pa ivice postanu meke.

in vec3 vWorldPos;
in vec3 vNormal;
in vec2 vUV;

out vec4 FragColor;

uniform vec3 uViewPos;
uniform vec3 uLightDir;
uniform vec3 uLightColor;

uniform sampler2DShadow uShadowMap;
uniform mat4 uLightSpaceMatrix;
uniform float uDepthBias;
uniform int uKernelRadius; // npr. 1 -> 3x3 citanja, 2 -> 5x5 citanja

uniform sampler2D uDiffuseTexture;
uniform float uSpecularStrength;
uniform float uShininess;
uniform int uDebugMode; // 0 = normalno, 1 = samo albedo, 2 = UV kao boja (3 je samo za CSM)

const int MAX_FILL_LIGHTS = 8;
uniform vec3 uFillLightDir[MAX_FILL_LIGHTS];
uniform vec3 uFillLightColor[MAX_FILL_LIGHTS];
uniform int uFillLightCount;

float ComputeShadowPCF() {
    vec4 posLightSpace = uLightSpaceMatrix * vec4(vWorldPos, 1.0);
    vec3 projCoords = posLightSpace.xyz / posLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;

    if (projCoords.z > 1.0) return 0.0;

    // Pomeraj od tacno jednog teksela, da susedna citanja padnu u susedne
    // teksele mape, a ne u isti.
    vec2 texelSize = 1.0 / textureSize(uShadowMap, 0);
    float shadowSum = 0.0;
    int sampleCount = 0;

    // Bitno za rad: cena raste kvadratno sa radijusom - (2r+1)^2 citanja po
    // pikselu. Bas to bi trebalo da se vidi u kolonama gpu_main_pass_ms.
    for (int x = -uKernelRadius; x <= uKernelRadius; ++x) {
        for (int y = -uKernelRadius; y <= uKernelRadius; ++y) {
            vec2 offset = vec2(x, y) * texelSize;
            shadowSum += 1.0 - texture(uShadowMap, vec3(projCoords.xy + offset, projCoords.z - uDepthBias));
            sampleCount++;
        }
    }

    return shadowSum / float(sampleCount);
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

    float shadow = ComputeShadowPCF();
    vec3 result = ambient + (1.0 - shadow) * (diffuse + specular);

    FragColor = vec4(result, 1.0);
}
