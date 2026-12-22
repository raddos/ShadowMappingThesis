// @Raddos copyright
#version 450 core

layout(location = 0) in vec3 aPos;

uniform mat4 uModel;

// Za razliku od depth.vert, ovde verteks ostaje u prostoru sveta.
// Matricu svetla primenjuje tek geometry sejder, posebno za svaku kaskadu,
// pa se sve kaskade crtaju jednim draw pozivom.
void main() {
    gl_Position = uModel * vec4(aPos, 1.0);
}
