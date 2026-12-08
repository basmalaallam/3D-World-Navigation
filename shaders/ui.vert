#version 330 core
layout (location = 0) in vec2 aPos;   // pixels
layout (location = 1) in vec2 aTex;

out vec2 TexCoords;
uniform mat4 projection;   // orthographic, (0,0) = top-left of the window

void main()
{
    TexCoords = aTex;
    gl_Position = projection * vec4(aPos, 0.0, 1.0);
}
