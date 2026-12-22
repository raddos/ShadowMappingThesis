// @Raddos copyright
#version 450 core

// Zajednicki verteks sejder glavnog prolaza za sve tri tehnike.
// Razlikuju se samo fragment sejderi (phong_basic / phong_pcf / phong_csm).

layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

out vec3 vWorldPos;
out vec3 vNormal;
out vec2 vUV;

void main() {
    vec4 worldPos = uModel * vec4(aPos, 1.0);
    vWorldPos = worldPos.xyz;
    // Normal matrica (inverzna transponovana) - obicna model matrica bi
    // iskrivila normale cim objekat ima nejednako skaliranje po osama.
    // Racunati inverse() po verteksu nije jeftino, ali ovde nije usko grlo.
    vNormal = mat3(transpose(inverse(uModel))) * aNormal;
    vUV = aUV;

    gl_Position = uProjection * uView * worldPos;
}
