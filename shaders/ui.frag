#version 330 core
in vec2 TexCoords;
out vec4 FragColor;

uniform sampler2D fontTexture;
uniform vec4 color;
uniform bool useTexture;   // true = text (font image), false = plain rectangle

void main()
{
    if (useTexture)
        FragColor = vec4(color.rgb, color.a * texture(fontTexture, TexCoords).a);
    else
        FragColor = color;
}
