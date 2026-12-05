#version 120

uniform sampler2D texture;

void main() {
    vec4 color = texture2D(texture, gl_TexCoord[0].xy) * gl_Color;
    vec3 flashColor = mix(color.rgb, vec3(1.0), 0.8);
    gl_FragColor = vec4(flashColor, color.a);
}
