// @Raddos copyright
#version 450 core

// invocations mora da bude jednako CascadedShadowMap::kNumCascades.
layout(triangles, invocations = 4) in;
layout(triangle_strip, max_vertices = 3) out;

uniform mat4 uLightSpaceMatrices[4];

// Po jedno pokretanje sejdera za svaku kaskadu (preko "invocations").
// Svako pokretanje emituje isti trougao, transformisan matricom svoje
// kaskade, u svoj sloj niza tekstura. Alternativa bi bila 4 draw poziva
// sa CPU strane po objektu - ovako je posao ostao na GPU-u.
void main() {
    for (int i = 0; i < 3; ++i) {
        gl_Position = uLightSpaceMatrices[gl_InvocationID] * gl_in[i].gl_Position;
        gl_Layer = gl_InvocationID;
        EmitVertex();
    }
    EndPrimitive();
}
