#version 330

in vec2 fragTexCoord;
in vec3 fragNormal;
in vec3 fragPosition;
in vec4 fragColor;

uniform sampler2D texture0;
uniform sampler2D nightMap;

uniform vec4 colDiffuse;

uniform vec3 lightDirection;
uniform vec3 viewPos;

uniform float ambientStrength;

uniform int emissive;
uniform int nightEnabled;
uniform int renderLayer;

out vec4 finalColor;

vec3 toLinear(vec3 color)
{
    return pow(
        max(color, vec3(0.0)),
        vec3(2.2)
    );
}

vec3 toDisplay(vec3 color)
{
    return pow(
        max(color, vec3(0.0)),
        vec3(1.0 / 2.2)
    );
}

void main()
{
    vec4 surface =
        texture(texture0, fragTexCoord)
        * colDiffuse
        * fragColor;

    // Self-illuminated Sun.

    if (emissive == 1)
    {
        finalColor = surface;
        return;
    }

    vec3 N = normalize(fragNormal);
    vec3 L = normalize(lightDirection);

    float cosine = dot(N, L);
    float diffuse = max(cosine, 0.0);

    float illumination =
        ambientStrength +
        (1.0 - ambientStrength) * diffuse;

    // Layer 1: clouds.

    if (renderLayer == 1)
    {
        float coverage = dot(
            surface.rgb,
            vec3(0.299, 0.587, 0.114)
        );

        float opacity =
            smoothstep(0.05, 0.95, coverage)
            * 0.85;

        vec3 cloudColor = toDisplay(
            vec3(illumination)
        );

        finalColor = vec4(
            cloudColor,
            opacity
        );

        return;
    }

    // Layer 2: atmosphere.

    if (renderLayer == 2)
    {
        vec3 V = normalize(
            viewPos - fragPosition
        );

        float facing = clamp(
            dot(N, V),
            0.0,
            1.0
        );

        float rim = pow(
            1.0 - facing,
            3.0
        );

        // Fade at the outermost silhouette.

        float edgeFade = smoothstep(
            0.0,
            0.12,
            facing
        );

        // Atmospheric glow is stronger
        // on the sunlit side.

        float sunlight =
            0.06 + 0.94 *
            smoothstep(
                -0.25,
                0.35,
                cosine
            );

        vec3 atmosphereColor = vec3(
            0.22,
            0.58,
            1.0
        );

        float opacity = clamp(
            rim * edgeFade * sunlight * 1.4,
            0.0,
            0.85
        );

        finalColor = vec4(
            atmosphereColor,
            opacity
        );

        return;
    }

    // Layer 0: ordinary planetary surface.

    vec3 linearColor =
        toLinear(surface.rgb)
        * illumination;

    // Earth night-side city lights.

    if (nightEnabled == 1)
    {
        float nightFactor =
            1.0 - smoothstep(
                -0.12,
                0.05,
                cosine
            );

        vec3 cities = toLinear(
            texture(
                nightMap,
                fragTexCoord
            ).rgb
        );

        linearColor +=
            cities * nightFactor * 1.5;
    }

    finalColor = vec4(
        clamp(
            toDisplay(linearColor),
            0.0,
            1.0
        ),
        surface.a
    );
}