#version 330 core

in vec3 vFragPos;
in vec3 vNormal;
in vec2 vTex;

out vec4 outCol;

uniform vec4 uColor;
uniform bool uUseTexture;
uniform sampler2D uTexture0;

uniform bool uLightOn;
uniform vec3 uLightPos;
uniform vec3 uLightColor;
uniform vec3 uViewPos;
uniform bool uIsLightSource;

void main()
{
    vec4 baseColor;
    if (uUseTexture)
        baseColor = texture(uTexture0, vTex) * uColor;
    else
        baseColor = uColor;

    if (uIsLightSource) {
        outCol = baseColor;
        return;
    }

    if (!uLightOn) {
        // ambient only when light is off
        outCol = vec4(baseColor.rgb * 0.3, baseColor.a);
        return;
    }

    vec3 norm = normalize(vNormal);

    // ambient
    float ambientStrength = 0.2;
    vec3 ambient = ambientStrength * uLightColor;

    // diffuse
    vec3 lightDir = normalize(uLightPos - vFragPos);
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * uLightColor;

    // specular
    float specularStrength = 0.5;
    vec3 viewDir = normalize(uViewPos - vFragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 32);
    vec3 specular = specularStrength * spec * uLightColor;

    vec3 result = (ambient + diffuse + specular) * baseColor.rgb;
    outCol = vec4(result, baseColor.a);
}
