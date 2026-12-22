// @Raddos copyright
#version 450 core

// Glavni prolaz za osnovnu tehniku: Blinn-Phong osvetljenje + jedno
// citanje mape senki po fragmentu.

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

uniform sampler2D uDiffuseTexture;
uniform float uSpecularStrength;
uniform float uShininess;
uniform int uDebugMode; // 0 = normalno, 1 = samo albedo, 2 = UV kao boja (3 je samo za CSM)

// Dodatna svetla bez senke - mora da se poklapa sa Scene::kMaxFillLights.
const int MAX_FILL_LIGHTS = 8;
uniform vec3 uFillLightDir[MAX_FILL_LIGHTS];
uniform vec3 uFillLightColor[MAX_FILL_LIGHTS];
uniform int uFillLightCount;

// Vraca 1.0 ako je fragment u senci, 0.0 ako je osvetljen.
float ComputeShadow() {
    vec4 posLightSpace = uLightSpaceMatrix * vec4(vWorldPos, 1.0);
    vec3 projCoords = posLightSpace.xyz / posLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5; // iz NDC [-1, 1] u teksturne [0, 1]

    // Iza far ravni svetla - nema podataka, pa tretiram kao osvetljeno.
    if (projCoords.z > 1.0) return 0.0;

    // sampler2DShadow sam radi poredjenje dubine (hardverski), a bias je
    // vec oduzet od dubine sa kojom poredimo. Bez bias-a bi povrsina
    // "zasenila samu sebe" i dobili bismo prugast shadow acne.
    return 1.0 - texture(uShadowMap, vec3(projCoords.xy, projCoords.z - uDepthBias));
}

void main() {
    if (uDebugMode == 2) {
        FragColor = vec4(vUV, 0.0, 1.0);
        return;
    }

    vec3 normal = normalize(vNormal);
    vec3 lightDir = normalize(-uLightDir);
    vec3 viewDir = normalize(uViewPos - vWorldPos);
    vec3 halfwayDir = normalize(lightDir + viewDir); // Blinn: polovina izmedju svetla i pogleda

    // Za kocke i pod ovo je bela 1x1 tekstura, pa se vidi samo nijansa 0.8.
    // Za ucitan model ovde stize prava difuzna tekstura.
    vec3 albedo = texture(uDiffuseTexture, vUV).rgb * vec3(0.8);

    if (uDebugMode == 1) {
        FragColor = vec4(albedo, 1.0);
        return;
    }

    float diff = max(dot(normal, lightDir), 0.0);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), uShininess);

    vec3 ambient = 0.15 * uLightColor * albedo;
    vec3 diffuse = diff * uLightColor * albedo;
    // Odsjaj namerno nije pomnozen albedom - to je "boja svetla" koja se
    // odbija, a ne boja povrsine.
    vec3 specular = uSpecularStrength * spec * uLightColor;

    // Dodatna svetla doprinose difuzno i spekularno, ali dele senku glavnog
    // svetla (vidi ispod). Prava senka po svetlu trazila bi mapu po svetlu.
    for (int i = 0; i < uFillLightCount; ++i) {
        vec3 fillDir = normalize(-uFillLightDir[i]);
        vec3 fillHalfway = normalize(fillDir + viewDir);
        float fillDiff = max(dot(normal, fillDir), 0.0);
        float fillSpec = pow(max(dot(normal, fillHalfway), 0.0), uShininess);
        diffuse += fillDiff * uFillLightColor[i] * albedo;
        specular += uSpecularStrength * fillSpec * uFillLightColor[i];
    }

    // Ambijent se ne gasi u senci - inace bi zasenjeni delovi bili potpuno crni.
    float shadow = ComputeShadow();
    vec3 result = ambient + (1.0 - shadow) * (diffuse + specular);

    FragColor = vec4(result, 1.0);
}
