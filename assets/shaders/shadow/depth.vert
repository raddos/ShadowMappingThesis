// @Raddos copyright
#version 450 core

// Prolaz dubine za Basic i PCF: verteks se prebacuje pravo u prostor
// svetla. Treba nam samo pozicija - normale i UV ovde nikoga ne zanimaju.

layout(location = 0) in vec3 aPos;

uniform mat4 uModel;
uniform mat4 uLightSpaceMatrix;

void main() {
    gl_Position = uLightSpaceMatrix * uModel * vec4(aPos, 1.0);
}
