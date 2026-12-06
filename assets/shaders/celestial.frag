#version 330

in vec2 fragTexCoord;
in vec3 fragNormal;
in vec4 fragColor;

uniform sampler2D texture0;
uniform vec4 colDiffuse;

uniform vec3 lightDirection;
uniform float ambientStrength;
uniform int emissive;

out vec4 finalColor;

void main()
{
    vec4 surface =
        texture(texture0, fragTexCoord)
        * colDiffuse
        * fragColor;

    if (emissive == 1)
    {
        finalColor = surface;
        return;
    }

    vec3 normal = normalize(fragNormal);
    vec3 light = normalize(lightDirection);

    float diffuse = max(
        dot(normal, light),
        0.0
    );

    float illumination =
        ambientStrength +
        (1.0 - ambientStrength) * diffuse;

    // Approximate conversion to linear color space.

    vec3 linearColor = pow(
        surface.rgb,
        vec3(2.2)
    );

    linearColor *= illumination;

    // Convert back to display color space.

    vec3 displayColor = pow(
        linearColor,
        vec3(1.0 / 2.2)
    );

    finalColor = vec4(
        displayColor,
        surface.a
    );
}