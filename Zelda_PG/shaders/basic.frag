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

//directional light (ex. 6)
uniform vec3 lightDir;          //direction TOWARDS the light
uniform vec3 lightColor;
uniform int  dirLightEnabled;

//point lights: 12 lanterns + Navi
#define NR_POINT_LIGHTS 13  //12 lanterns + Navi, must match main.cpp
uniform vec3 pointLightPosEye[NR_POINT_LIGHTS];
uniform vec3 pointLightColor[NR_POINT_LIGHTS];
uniform int  pointLightEnabled[NR_POINT_LIGHTS];

//attenuation coefficients (lab 8, Table 1)
uniform float constant;
uniform float linear;
uniform float quadratic;
const float LIGHT_CUTOFF = 35.0f;   //meters, see the point light loop in main()

//flashlight (J): a SPOT light held by the camera. Lighting is computed in eye space, where
//the camera is always in the origin looking along -Z, so the flashlight needs no matrices:
//its position and direction are constants in eye space
uniform int spotEnabled;
uniform vec3 spotColor;
uniform float spotCosInner;     //cos of the angle of the fully lit cone
uniform float spotCosOuter;     //cos of the angle where the light ends (soft edge between)
const vec3 SPOT_POSITION = vec3(0.25f, -0.2f, 0.0f);   //a bit to the right and down: in the hand
const vec3 SPOT_DIRECTION = vec3(0.0f, 0.0f, -1.0f);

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

//fog (F key): exponential squared, depends on the distance from the camera
//the lake: waterMode = 1 -> water color, sharp sun glints, sky reflection at grazing
//angles; everything outside the circle (clipCenter, clipRadius) is cut away (discard)
uniform int waterMode;
uniform vec2 clipCenter;        //x, z of the circle (world space)
uniform float clipRadius;       //0 = no clipping

//clouds: cloudMode = 1 -> semi-transparent. The cloud model is 3 x 225 parallel slices;
//its texture is an atlas of 15 x 15 cross-sections of the cloud, every slice shows one
//of them, and the many blended slices look like a volume. Each slice is almost
//transparent (cloudAlphaScale multiplies the texture alpha)
uniform int cloudMode;
uniform float cloudAlphaScale;
uniform float cloudOpacity;     //fades a cloud in / out at the edge of the sky

uniform int fogEnabled;
uniform float fogDensity;
uniform vec3 fogColor;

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
	//two-sided surfaces (hair, bows, leaves, drawn without culling): when the back of a
	//triangle is seen, its normal points away from the camera; it is turned around, so the
	//back side is lit like the front side instead of staying black
	if (!gl_FrontFacing)
		normalEye = -normalEye;
	if (flatShading == 1) {
		//dFdx / dFdy = how the position changes between neighbouring pixels;
		//both vectors lie in the triangle's plane, so their cross product is the face normal
		normalEye = normalize(cross(dFdx(fPosEye.xyz), dFdy(fPosEye.xyz)));
	}

	//compute view direction
	vec3 viewDirN = normalize(cameraPosEye - fPosEye.xyz);

	//the lake is a square mesh: keep only the pixels inside the circle
	if (clipRadius > 0.0f && distance(fPosWorld.xz, clipCenter) > clipRadius)
		discard;

	float alpha = 1.0f;

	//base colors: from the lighting maps when available, otherwise from the material
	if (hasDiffuseMap == 1) {
		vec4 texColor = texture(diffuseTexture, fTexCoords);
		if (cloudMode == 1) {
			//far away the small mipmap levels mix the neighbouring cross-sections of the
			//atlas, the alpha becomes the same everywhere and the slices add up to a box;
			//so only the first mipmap levels are used (one tile is still ~30 pixels)
			float lod = textureQueryLod(diffuseTexture, fTexCoords).x;
			texColor = textureLod(diffuseTexture, fTexCoords, min(lod, 2.0f));
			alpha = clamp(texColor.a * cloudAlphaScale, 0.0f, 1.0f) * cloudOpacity;
			if (alpha < 0.002f)
				discard;
		}
		//alpha test: 0.5 keeps the leaves crisp; with a low threshold the mipmapped
		//(averaged) alpha of distant leaves would turn them into fuzzy blobs
		else if (texColor.a < 0.5f)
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

	if (waterMode == 1) {
		baseAmbient = vec3(0.04f, 0.12f, 0.15f);    //deep blue-green
		baseDiffuse = vec3(0.04f, 0.12f, 0.15f);
		baseSpecular = vec3(1.0f);
		shininess = 128.0f;                         //small, sharp sun glints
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

		//compute distance to light
		float dist = length(pointLightPosEye[i] - fPosEye.xyz);
		//optimization: beyond LIGHT_CUTOFF the attenuation 1 / (1 + 0.14 d + 0.07 d^2)
		//is about 1% - invisible - so the lighting of that lamp is not computed at all.
		//Most fragments are near 1 - 3 of the 13 lights
		if (dist > LIGHT_CUTOFF)
			continue;

		//light direction is different for every fragment
		vec3 lightDirN = normalize(pointLightPosEye[i] - fPosEye.xyz);

		//compute attenuation
		float att = 1.0f / (constant + linear * dist + quadratic * (dist * dist));

		color += blinnPhong(lightDirN, pointLightColor[i], att, normalEye, viewDirN, 1.0f);
	}

	//flashlight (spot light): a point light that shines only inside a cone. The angle
	//between the cone axis and the direction to the fragment decides how much light the
	//fragment gets: full inside the inner cone, nothing outside the outer cone, and a
	//smooth transition between them (smoothstep on the cosines)
	if (spotEnabled == 1) {
		vec3 toFragment = fPosEye.xyz - SPOT_POSITION;
		float dist = length(toFragment);
		float cosAngle = dot(toFragment / dist, SPOT_DIRECTION);
		float cone = smoothstep(spotCosOuter, spotCosInner, cosAngle);
		if (cone > 0.0f) {
			//attenuation: lab 8, Table 1, distance 100 (a flashlight reaches far)
			float att = 1.0f / (1.0f + 0.045f * dist + 0.0075f * dist * dist);
			color += blinnPhong(-toFragment / dist, spotColor, att * cone, normalEye, viewDirN, 1.0f);
		}
	}

	color = min(color, 1.0f);

	//clouds: the normals of the slices say nothing about the shape of the cloud, so the
	//cloud gets the same light everywhere: the color of the sun / moon plus some sky light
	//(weaker at night: the moonlight is much weaker than the sun)
	if (cloudMode == 1) {
		float skyLight = 0.25f * clamp(length(lightColor), 0.0f, 1.0f);
		color = baseDiffuse * (0.6f * lightColor + vec3(skyLight));
	}

	//water reflects more of the sky when seen at a low angle (Fresnel effect, Schlick-like
	//approximation): 0 when looking straight down, ~1 when looking along the surface
	if (waterMode == 1) {
		float fresnel = pow(1.0f - max(dot(normalEye, viewDirN), 0.0f), 3.0f);
		vec3 skyTint = ((fogEnabled == 1) ? fogColor : lightColor * 0.5f) * 0.7f;
		color = mix(color, skyTint, 0.45f * fresnel);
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
