#version 410 core

in vec3 fNormal;
in vec4 fPosEye;
in vec2 fTexCoords;
in vec4 fragPosLightSpace;      //lab 9: fragment position in the light's clip space

out vec4 fColor;

//------------------------------------------------------------
// Lights (all positions / directions are given in EYE space)
//------------------------------------------------------------

//directional light (ex. 6)
uniform vec3 lightDir;          //direction TOWARDS the light
uniform vec3 lightColor;
uniform int  dirLightEnabled;

//point lights: 2 lanterns + Navi
#define NR_POINT_LIGHTS 3   //2 lanterns + Navi, must match main.cpp
uniform vec3 pointLightPosEye[NR_POINT_LIGHTS];
uniform vec3 pointLightColor[NR_POINT_LIGHTS];
uniform int  pointLightEnabled[NR_POINT_LIGHTS];

//attenuation coefficients (Table 1 - distance ~ 20 units)
uniform float constant;
uniform float linear;
uniform float quadratic;

//------------------------------------------------------------
// Material
//------------------------------------------------------------

//lighting maps (ex. 5)
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform int hasDiffuseMap;
uniform int hasSpecularMap;

//material from the .mtl file (used when there are no lighting maps)
uniform vec3 materialAmbient;
uniform vec3 materialDiffuse;
uniform vec3 materialSpecular;

//------------------------------------------------------------
// Shadows (lab 9)
//------------------------------------------------------------
uniform sampler2D shadowMap;    //depth texture filled in the first pass
uniform int shadowsEnabled;     //H key
uniform int usePCF;             //P key: 3x3 percentage closer filtering

//1 = flat shading: the normal is the face normal, computed from the derivatives
//of the eye-space position (it is constant over a triangle)
uniform int flatShading;

//1 = Blinn-Phong (half vector), 0 = Phong (reflection vector, as in lab 7)
uniform int useBlinn;

float ambientStrength = 0.2f;
float specularStrength = 0.5f;
float shininess = 32.0f;

vec3 baseAmbient;
vec3 baseDiffuse;
vec3 baseSpecular;

//Blinn-Phong for one light; lightDirN = normalized direction towards the light
//lit = 1 - shadow: as in lab 9 only diffuse and specular are removed in the shadow,
//the ambient term stays, otherwise the shadowed areas would be completely black
vec3 blinnPhong(vec3 lightDirN, vec3 color, float att, vec3 normalEye, vec3 viewDirN, float lit)
{
	//compute ambient light
	vec3 ambient = att * ambientStrength * color;

	//compute diffuse light
	vec3 diffuse = att * max(dot(normalEye, lightDirN), 0.0f) * color;

	//compute specular light
	float specCoeff;
	if (useBlinn == 1) {
		//compute half vector (Blinn)
		vec3 halfVector = normalize(lightDirN + viewDirN);
		specCoeff = pow(max(dot(normalEye, halfVector), 0.0f), shininess);
	} else {
		//classic Phong
		vec3 reflection = reflect(-lightDirN, normalEye);
		specCoeff = pow(max(dot(viewDirN, reflection), 0.0f), shininess);
	}
	vec3 specular = att * specularStrength * specCoeff * color;

	//apply lighting maps / material
	ambient  *= baseAmbient;
	diffuse  *= baseDiffuse;
	specular *= baseSpecular;

	return ambient + lit * (diffuse + specular);
}

//lab 9: returns 1.0 if the fragment is in shadow, 0.0 if it is lit
//(with PCF, a value in between - soft shadow edges)
float computeShadow(vec3 normalEye, vec3 lightDirN)
{
	//perform perspective divide (an orthographic projection has w = 1, but this keeps it general)
	vec3 normalizedCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;

	//transform from [-1,1] (NDC) to [0,1] (texture coordinates and depth values)
	normalizedCoords = normalizedCoords * 0.5f + 0.5f;

	//oversampling: fragments beyond the far plane of the light frustum are never in shadow
	if (normalizedCoords.z > 1.0f)
		return 0.0f;

	//get depth of current fragment from light's perspective
	float currentDepth = normalizedCoords.z;

	//shadow acne: a small bias, bigger for surfaces at a steep angle to the light.
	//The values are much smaller than in the lab because our light frustum is much deeper
	//(165 m instead of 6 units), so the same depth step covers more distance:
	//0.0002 * 165 m = 3 cm (surfaces facing the light) .. 0.0015 * 165 m = 25 cm (grazing)
	float bias = max(0.0015f * (1.0f - dot(normalEye, lightDirN)), 0.0002f);

	if (usePCF == 0) {
		//get closest depth value from light's perspective
		float closestDepth = texture(shadowMap, normalizedCoords.xy).r;
		//check whether current frag pos is in shadow
		return currentDepth - bias > closestDepth ? 1.0f : 0.0f;
	}

	//PCF: average the result of the depth test over the 3x3 neighbouring texels,
	//so the edge of the shadow is not a staircase of shadow map texels
	float shadow = 0.0f;
	vec2 texelSize = 1.0f / vec2(textureSize(shadowMap, 0));
	for (int x = -1; x <= 1; x++) {
		for (int y = -1; y <= 1; y++) {
			float closestDepth = texture(shadowMap, normalizedCoords.xy + vec2(x, y) * texelSize).r;
			shadow += currentDepth - bias > closestDepth ? 1.0f : 0.0f;
		}
	}
	return shadow / 9.0f;
}

void main() 
{
	//in eye coordinates, the viewer is situated at the origin
	vec3 cameraPosEye = vec3(0.0f);

	//interpolated normal must be renormalized
	vec3 normalEye = normalize(fNormal);
	if (flatShading == 1) {
		//dFdx / dFdy = how the position changes between neighbouring pixels;
		//both vectors lie in the triangle's plane, so their cross product is the face normal
		normalEye = normalize(cross(dFdx(fPosEye.xyz), dFdy(fPosEye.xyz)));
	}

	//compute view direction
	vec3 viewDirN = normalize(cameraPosEye - fPosEye.xyz);

	//base colors: from the lighting maps when available, otherwise from the material
	if (hasDiffuseMap == 1) {
		vec4 texColor = texture(diffuseTexture, fTexCoords);
		if (texColor.a < 0.1f)
			discard;
		baseAmbient = texColor.rgb;
		baseDiffuse = texColor.rgb;
	} else {
		baseAmbient = materialAmbient;
		baseDiffuse = materialDiffuse;
	}

	//specular map when available, otherwise Ks from the .mtl
	if (hasSpecularMap == 1)
		baseSpecular = texture(specularTexture, fTexCoords).rgb;
	else
		baseSpecular = materialSpecular;

	vec3 color = vec3(0.0f);

	//directional light (no attenuation) - the only light that casts shadows
	if (dirLightEnabled == 1) {
		vec3 lightDirN = normalize(lightDir);
		float shadow = (shadowsEnabled == 1) ? computeShadow(normalEye, lightDirN) : 0.0f;
		color += blinnPhong(lightDirN, lightColor, 1.0f, normalEye, viewDirN, 1.0f - shadow);
	}

	//point lights (with attenuation)
	for (int i = 0; i < NR_POINT_LIGHTS; i++) {
		if (pointLightEnabled[i] == 0)
			continue;

		//light direction is different for every fragment
		vec3 lightDirN = normalize(pointLightPosEye[i] - fPosEye.xyz);

		//compute distance to light
		float dist = length(pointLightPosEye[i] - fPosEye.xyz);
		//compute attenuation
		float att = 1.0f / (constant + linear * dist + quadratic * (dist * dist));

		color += blinnPhong(lightDirN, pointLightColor[i], att, normalEye, viewDirN, 1.0f);
	}

	fColor = vec4(min(color, 1.0f), 1.0f);
}
