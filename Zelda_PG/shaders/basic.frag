#version 410 core

in vec3 fNormal;
in vec4 fPosEye;
in vec2 fTexCoords;
in vec4 fragPosLightSpace;      //lab 9: fragment position in the light's clip space
in vec3 fPosWorld;

out vec4 fColor;

//------------------------------------------------------------
// Lights (all positions / directions are given in EYE space)
//------------------------------------------------------------

uniform vec3 lightDir;          
uniform vec3 lightColor;
uniform int  dirLightEnabled;

#define NR_POINT_LIGHTS 13  // 12 felinare + navi
uniform vec3 pointLightPosEye[NR_POINT_LIGHTS];
uniform vec3 pointLightColor[NR_POINT_LIGHTS];
uniform int  pointLightEnabled[NR_POINT_LIGHTS];

uniform float constant;
uniform float linear;
uniform float quadratic;
const float LIGHT_CUTOFF = 35.0f;   

//flashlight (J): a SPOT light held by the camera. Lighting is computed in eye space, where
uniform int spotEnabled;
uniform vec3 spotColor;
uniform float spotCosInner;     
uniform float spotCosOuter;     
const vec3 SPOT_POSITION = vec3(0.25f, -0.2f, 0.0f);   
const vec3 SPOT_DIRECTION = vec3(0.0f, 0.0f, -1.0f);

//------------------------------------------------------------
// Material
//------------------------------------------------------------

//lighting maps 
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform int hasDiffuseMap;
uniform int hasSpecularMap;

//material from the .mtl file (used when there are no lighting maps)
uniform vec3 materialAmbient;
uniform vec3 materialDiffuse;
uniform vec3 materialSpecular;

//------------------------------------------------------------
// Shadows 
//------------------------------------------------------------
uniform sampler2D shadowMap;    //depth texture filled in the first pass
uniform int shadowsEnabled;     //H key
uniform int usePCF;             //P key: 3x3 percentage closer filtering

//fog (F key): exponential squared, depends on the distance from the camera
//the lake: waterMode = 1 -> a blue material with a strong, sharp specular (the sun
//glints on the water); everything outside the circle (clipCenter, clipRadius) is cut away (discard)
uniform int waterMode;
uniform vec2 clipCenter;        //x, z of the circle (world space)
uniform float clipRadius;       //0 = no clipping

uniform int cloudMode;
uniform float cloudAlphaScale;
uniform float cloudOpacity;     

uniform int fogEnabled;
uniform float fogDensity;
uniform vec3 fogColor;

//1 = flat shading: the normal is the face normal, computed from the derivatives
//of the eye-space position (it is constant over a triangle)
uniform int flatShading;

//1 = Blinn-Phong (half vector), 0 = Phong (reflection vector)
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
		//compute half vector (BlinnPhong)
		vec3 halfVector = normalize(lightDirN + viewDirN);
		specCoeff = pow(max(dot(normalEye, halfVector), 0.0f), shininess);
	} else {
		// Phong normal
		vec3 reflection = reflect(-lightDirN, normalEye);
		specCoeff = pow(max(dot(viewDirN, reflection), 0.0f), shininess);
	}
	vec3 specular = att * specularStrength * specCoeff * color;

	ambient  *= baseAmbient;
	diffuse  *= baseDiffuse;
	specular *= baseSpecular;

	return ambient + lit * (diffuse + specular);
}

float computeShadow(vec3 normalEye, vec3 lightDirN)
{
	vec3 normalizedCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;

	normalizedCoords = normalizedCoords * 0.5f + 0.5f;

	if (normalizedCoords.z > 1.0f)
		return 0.0f;

	float currentDepth = normalizedCoords.z;

	//shadow acne = bias pentru unghiuri dubioase
	float bias = max(0.0015f * (1.0f - dot(normalEye, lightDirN)), 0.0002f);

	if (usePCF == 0) {
		float closestDepth = texture(shadowMap, normalizedCoords.xy).r;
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
	vec3 cameraPosEye = vec3(0.0f);

	vec3 normalEye = normalize(fNormal);
	if (!gl_FrontFacing)
		normalEye = -normalEye;
	if (flatShading == 1) {
		normalEye = normalize(cross(dFdx(fPosEye.xyz), dFdy(fPosEye.xyz)));
	}

	vec3 viewDirN = normalize(cameraPosEye - fPosEye.xyz);

	if (clipRadius > 0.0f && distance(fPosWorld.xz, clipCenter) > clipRadius)
		discard;

	float alpha = 1.0f;

	if (hasDiffuseMap == 1) {
		vec4 texColor = texture(diffuseTexture, fTexCoords);
		if (cloudMode == 1) {
			float lod = textureQueryLod(diffuseTexture, fTexCoords).x;
			texColor = textureLod(diffuseTexture, fTexCoords, min(lod, 2.0f));
			alpha = clamp(texColor.a * cloudAlphaScale, 0.0f, 1.0f) * cloudOpacity;
			if (alpha < 0.002f)
				discard;
		}
		else if (texColor.a < 0.5f)
			discard;
		baseAmbient = texColor.rgb;
		baseDiffuse = texColor.rgb;
	} else {
		baseAmbient = materialAmbient;
		baseDiffuse = materialDiffuse;
	}

	if (hasSpecularMap == 1)
		baseSpecular = texture(specularTexture, fTexCoords).rgb;
	else
		baseSpecular = materialSpecular;

	if (waterMode == 1) {
		baseAmbient = vec3(0.08f, 0.22f, 0.35f);    
		baseDiffuse = vec3(0.08f, 0.22f, 0.35f);
		baseSpecular = vec3(1.0f);
		shininess = 128.0f;                         
	}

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

		float dist = length(pointLightPosEye[i] - fPosEye.xyz);
		if (dist > LIGHT_CUTOFF)
			continue;

		vec3 lightDirN = normalize(pointLightPosEye[i] - fPosEye.xyz);

		float att = 1.0f / (constant + linear * dist + quadratic * (dist * dist));

		color += blinnPhong(lightDirN, pointLightColor[i], att, normalEye, viewDirN, 1.0f);
	}

	//flashlight (spot light): a point light that shines only inside a cone. The angle
	if (spotEnabled == 1) {
		vec3 toFragment = fPosEye.xyz - SPOT_POSITION;
		float dist = length(toFragment);
		float cosAngle = dot(toFragment / dist, SPOT_DIRECTION);
		float cone = smoothstep(spotCosOuter, spotCosInner, cosAngle);
		if (cone > 0.0f) {
			float att = 1.0f / (1.0f + 0.045f * dist + 0.0075f * dist * dist);
			color += blinnPhong(-toFragment / dist, spotColor, att * cone, normalEye, viewDirN, 1.0f);
		}
	}

	color = min(color, 1.0f);

	//clouds: the normals of the slices say nothing about the shape of the cloud, so the
	if (cloudMode == 1) {
		float skyLight = 0.25f * clamp(length(lightColor), 0.0f, 1.0f);
		color = baseDiffuse * (0.6f * lightColor + vec3(skyLight));
	}

	//fog: fogFactor = e^(-(d * density)^2) is 1 near the camera and goes to 0 far away;
	//the final color moves from the lit color towards the fog color
	if (fogEnabled == 1) {
		float dist = length(fPosEye.xyz);
		float fogFactor = clamp(exp(-pow(dist * fogDensity, 2.0f)), 0.0f, 1.0f);
		color = mix(fogColor, color, fogFactor);
	}

	fColor = vec4(color, alpha);
}
