#version 120

uniform sampler2D texture;
uniform float time;

void main() {
    vec4 color = texture2D(texture, gl_TexCoord[0].xy) * gl_Color;
    float pulse = 0.5 + 0.5 * sin(time * 4.0);
    vec3 glowColor = color.rgb * (1.1 + pulse * 0.3);
    glowColor += vec3(0.12, 0.08, 0.0) * pulse;
    gl_FragColor = vec4(glowColor, color.a);
}
