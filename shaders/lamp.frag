#version 330 core
out vec4 FragColor;

uniform vec3 lampColor;   // the small bulb always shows the light's current colour

void main()
{
    FragColor = vec4(lampColor, 1.0);
}
