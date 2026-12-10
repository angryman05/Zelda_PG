#if defined (__APPLE__)
	#define GLFW_INCLUDE_GLCOREARB
	#define GL_SILENCE_DEPRECATION
#else
	#define GLEW_STATIC
	#include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Shader.hpp"
#include "Model3D.hpp"
#include "Camera.hpp"
#include "SkyBox.hpp"
#include "Forest.hpp"
#include "CameraTour.hpp"
#include "TextRenderer.hpp"
#include "Rain.hpp"
#include "Collision.hpp"

#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <algorithm>

int glWindowWidth = 1280;
int glWindowHeight = 720;
int retina_width, retina_height;
GLFWwindow* glWindow = NULL;

glm::mat4 view;
glm::mat4 projection;
glm::mat3 normalMatrix;

// ---------------- shadow map----------------
// cu rezolutia de 4096 x 4096 shadow mapu acoopera tot satul
const unsigned int SHADOW_WIDTH = 4096;
const unsigned int SHADOW_HEIGHT = 4096;
GLuint shadowMapFBO;
GLuint depthMapTexture;
// texture unit for the shadow map: Mesh::Draw uses units 0..2
// unitate de textura pt shadow map: Mesh::draw foloseste unitati 0,1,2 etc.
// (ambient, diffuse, specular), si atunci nu se scrie peste unitatea 3
const int SHADOW_TEXTURE_UNIT = 3;
bool shadowsEnabled = true;    // toggle pe umbra : H
bool usePCF = true;            // toggle intre modul pcf si normal : P
//la pcf umbrele sunt mai mai ca se face media de 3x3 = 9 ori si se aplica maparea

// ---------------- lumini ----------------
// lumina directionala: soarele la apus / luna pe timp de noapte (L toggle)
glm::vec3 lightDir;            // directia catre lumina (world space)
glm::vec3 lightColor;
bool dirLightEnabled = true;
bool isNight = false;
glm::vec3 clearColor;

// lumini punctiforme : 12 felinare sunt alea de pe strada si a 13a  lumina punctiforma e navi
// NR_POINT_LIGHTS trebuie sa se potriveasca cu #define in shaders/basic.frag
const int NR_LANTERNS = 12;
const int NR_POINT_LIGHTS = NR_LANTERNS + 1;
const int NAVI_LIGHT = NR_LANTERNS;
glm::vec3 pointLightPos[NR_POINT_LIGHTS];      // world space
glm::vec3 pointLightColor[NR_POINT_LIGHTS];    //flickerul se recalculeaza de fiecare data
bool pointLightEnabled[NR_POINT_LIGHTS];       // all true, set in initUniforms()
const glm::vec3 LANTERN_COLOR(1.0f, 0.6f, 0.2f);   // flama calda fix inainte de flicker
const glm::vec3 NAVI_COLOR(0.35f, 0.65f, 1.0f);    // blue
//const glm::vec3 NAVI_COLOR(0.65f, 0.0f, 0.85f);    // mov?

bool useBlinn = true;          // B toggles Blinn-Phong / Phong

// ---------------- moduri de display ----------------
GLenum polygonMode = GL_FILL;  // 1 / 2 / 3: solid / wireframe / points
bool flatShading = false;      // 4: flat / smooth

// ---------------- camera ----------------
// (CAMERA_SPAWN from models/kakariko/kakariko_info.txt)
gps::Camera myCamera(
				glm::vec3(0.0f, 1.7f, 46.0f),
				glm::vec3(0.0f, 1.7f, 0.0f),
				glm::vec3(0.0f, 1.0f, 0.0f));
// speeds in meters / second, multiplied with deltaTime so the movement
// does not depend on the frame rate
/*
* viteza e in m/s , inmultit cu deltaTime (dt) ca movementu
* sa nu depinda de fps-uri
*/
float cameraSpeed = 4.0f;
float cameraFastSpeed = 12.0f;

// mouse control of the camera
// initial angles match the initial camera direction: (0,1.7,46) -> (0,1.7,0)
float yaw = -90.0f;            // looking towards -Z
float pitch = 0.0f;            // horizontal
float mouseSensitivity = 0.1f;
double lastX = 0.0, lastY = 0.0;
bool firstMouse = true;
bool mouseCaptured = true; // M ii da toggle

bool pressedKeys[1024];

// timing
double lastFrameTime = 0.0;
float deltaTime = 0.0f;
double fpsTimer = 0.0;
int fpsFrames = 0;

// ---------------- obiecte ----------------
gps::Model3D linkModel;
bool linkLoaded = false;
// scripts/export_model.py already exports Link at real scale (1.75 m),
// with the feet on y = 0 and centered on X/Z, so no scaling is needed here

// Link stands next to the fountain (the fountain is in the origin, radius 1.6 m)
const glm::vec3 LINK_POSITION(2.6f, 0.0f, 2.5f);

// ---------------- the village (scripts/generate_kakariko.py) ----------------
// kakariko.obj       - everything static: terrain, terrace, houses, fountain, fences...
// kakariko_glow.obj  - the glass of all the lanterns, drawn emissive
// pinwheel_blades.obj- the blades of one small pinwheel, pivot in the origin,
//                      drawn 8 times at PINWHEEL_POSITIONS
// All positions below are copied from models/kakariko/kakariko_info.txt
gps::Model3D kakarikoModel;
gps::Model3D kakarikoGlow;
gps::Model3D pinwheelBlades;
// position of the glass of every lantern = position of its point light
const glm::vec3 LANTERN_POSITIONS[NR_LANTERNS] = {
	glm::vec3(-1.750f, 2.840f, 9.000f),     // entrance road
	glm::vec3( 2.350f, 2.840f, -8.600f),    // foot of the stairs
	glm::vec3( 1.750f, 2.840f, 16.000f),    // entrance road, alternating sides
	glm::vec3(-1.750f, 2.840f, 23.000f),
	glm::vec3( 1.750f, 2.840f, 30.000f),
	glm::vec3(-1.750f, 2.840f, 35.000f),
	glm::vec3(20.000f, 2.840f, 6.950f),     // road to the graveyard
	glm::vec3(29.000f, 2.840f, 5.050f),
	glm::vec3(-11.750f, 2.840f, 1.000f),    // edge of the square
	glm::vec3(11.250f, 2.840f, -3.000f),
	glm::vec3(-8.000f, 5.840f, -23.350f),   // on the terrace (3 m higher)
	glm::vec3( 6.000f, 5.840f, -23.850f),
};

// mountains around the valley (scripts/gen_mountains.py)
gps::Model3D mountainsModel;

// ---------------- forest (low-poly trees from Sketchfab + Forest.cpp) ----------------
// every tree type is drawn with ONE instanced draw call (all the copies at once)
const int NR_TREE_TYPES = 5;
const char* TREE_NAMES[NR_TREE_TYPES] = { "tree_a", "tree_b", "tree_c", "tree_d", "tree_e" };
// the trees exported from the same Sketchfab file share a folder (and their textures)
const char* TREE_FOLDERS[NR_TREE_TYPES] = { "trees_free", "trees_free", "trees_free", "trees_lowpoly", "trees_lowpoly" };
gps::Model3D treeModels[NR_TREE_TYPES];
gps::Forest forest;
// copacul fantasy
gps::Model3D fantasyTreeModel;
const glm::vec3 FANTASY_TREE_POSITION(0.0f, 3.0f, -27.0f);
const float FANTASY_TREE_SCALE = 0.9f;

// ---------------- ceata ----------------
bool fogEnabled = true;        // toggle pe F
glm::vec3 fogColor;            // setat in setTimeOfDay(), se potriveste cu ceru de pe orizont
// e^(-(d * density)^2): with the default ~93% visibility at 50 m, ~60% at the
// mountains (~130 m); 5 (-) / 6 (+) change it between FOG_MIN and FOG_MAX
const float FOG_DEFAULT = 0.0055f;
const float FOG_MIN = 0.001f;
const float FOG_MAX = 0.04f;           // la 40m nu se mai vede nimic
float fogDensity = FOG_DEFAULT;
const int NR_PINWHEELS = 8;
const glm::vec3 PINWHEEL_POSITIONS[NR_PINWHEELS] = {
	glm::vec3(-8.300f, 1.200f, 26.840f),
	glm::vec3(-7.400f, 1.375f, 26.840f),
	glm::vec3(-6.500f, 1.550f, 26.840f),
	glm::vec3(-5.600f, 1.200f, 26.840f),
	glm::vec3(-4.700f, 1.375f, 26.840f),
	glm::vec3(-5.400f, 1.200f, 18.840f),
	glm::vec3(-4.500f, 1.375f, 18.840f),
	glm::vec3(-3.600f, 1.550f, 18.840f),
};
float pinwheelAngle = 0.0f;    // exprimat in radiani, rotatii pe axa z


// ---------------- moara, componenta animata ----------------
gps::Model3D windmillBody;
gps::Model3D windmillBlades;
// pivot and rotation axis of the blades, in the model's coordinates, computed by
// scripts/export_windmill.py (see models/windmill/windmill_info.txt)
const glm::vec3 WINDMILL_BLADES_PIVOT(1.2286f, 7.7964f, 0.5430f);
const glm::vec3 WINDMILL_BLADES_AXIS(0.9137f, 0.0f, 0.4065f);
// on the north-east terrace (3 m high), the blades face the village square
const glm::vec3 WINDMILL_POSITION(18.0f, 3.0f, -28.0f);
const glm::vec3 WINDMILL_FACE_DIR(-0.5408f, 0.0f, 0.8412f);
float bladesAngle = 0.0f;      // radians
float windSpeed = 1.0f;        // + / - ; 0 = no wind, blades stopped

// ---------------- obiecte care pot fi transformate ----------------
// O selects the next object; arrows / PageUp / PageDown move it, Q / E turn it,
// Z / X scale it, Backspace puts it back. Its model matrix is
//   T(position) * Ry(rotationY) * S(scale)
struct SceneObject {
	std::string name;              // shown on the screen
	gps::Model3D* model;           // for the bounding box of the selection
	glm::vec3 position;
	float rotationY;               // degrees, around the Y axis
	float scale;                   // uniform
	glm::vec3 startPosition;       // for Backspace (reset)
	float startRotationY;
	float startScale;
};
std::vector<SceneObject> sceneObjects;   // filled in initModels()
const int LINK_OBJECT = 0;
const int WINDMILL_OBJECT = 1;
const int SANAE_OBJECT = 2;
const int UTSUHO_OBJECT = 3;
const int MAKAR_OBJECT = 4;
int selectedObject = -1;                 // -1 = nothing selected
GLuint boundsVAO = 0, boundsVBO = 0;     // the 12 edges of the unit cube (GL_LINES)

// ---------------- characters from Sketchfab (scripts/export_model.py) ----------------
gps::Model3D sanaeModel;
gps::Model3D utsuhoModel;
gps::Model3D makarModel;

// ---------------- the market in the village square ----------------
gps::Model3D stall1Model, stall3Model, potionStallModel;
gps::Model3D krisModel, malonModel, sabrinaModel;
struct MarketStall {
	const char* stallName;
	gps::Model3D* stall;
	glm::vec3 modelFront;      
	const char* sellerName;
	gps::Model3D* seller;
	glm::vec3 position;        
	float sellerBack;          
	float sellerSide;          
};
const MarketStall MARKET[] = {
	{ "Taraba cu potiuni", &potionStallModel, glm::vec3(0.0f, 0.0f, 1.0f),
	  "Kris", &krisModel, glm::vec3(-8.5f, 0.0f, 1.5f), 1.1f, 0.0f },
	{ "Taraba 1", &stall1Model, glm::vec3(1.0f, 0.0f, 0.0f),
	  "Malon", &malonModel, glm::vec3(8.5f, 0.0f, 1.0f), 0.5f, 0.0f },
	{ "Taraba 3", &stall3Model, glm::vec3(1.0f, 0.0f, 0.0f),
	  "Sabrina", &sabrinaModel, glm::vec3(7.0f, 0.0f, -7.0f), -0.3f, 3.4f },
};
const int NR_STALLS = sizeof(MARKET) / sizeof(MARKET[0]);
const glm::vec3 DUO_CENTER(13.7f, 3.0f, -21.3f);
const glm::vec3 DUO_AXIS(0.8412f, 0.0f, 0.5408f);   

const glm::vec3 LAKE_CENTER(28.0f, 0.0f, 18.0f);
const float LAKE_RADIUS = 6.0f;                     
gps::Model3D waterModel;
gps::Model3D lakeRimModel;

// ---------------- norii ----------------
gps::Model3D cloudModel;
struct Cloud {
	glm::vec3 position;        
	float scale;
	float yaw;
};
std::vector<Cloud> clouds;
float cloudDrift = 0.0f;       // metrii pe care ii parcurg norii pe axa +X
const float CLOUD_RANGE = 160.0f;   // norii to merg pe intervalul -RANGE si +RANGE

// ---------------- Navi ----------------
gps::Model3D naviBody;
gps::Model3D naviWingLeft;
gps::Model3D naviWingRight;

// center of Navi's sphere in the model's coordinates (models/navi/navi_info.txt):
// the wings rotate around it and the light is placed there

const glm::vec3 NAVI_CENTER(-0.079f, -0.059f, 0.0f);
const float NAVI_SCALE = 1.5f; 
bool naviEnabled = true;       
glm::vec3 naviPos;             
float naviYaw = 0.0f;          
float naviFlap = 0.0f;         

gps::SkyBox mySkyBox;              // procedural sky (gradient, sun / moon)

gps::Shader myCustomShader;        // basic.vert/.frag  - lighting + shadows
gps::Shader lightShader;           // light.vert/.frag  - light sources, emissive
gps::Shader depthMapShader;        // depthMap.vert/.frag - shadow map pass
gps::Shader skyboxShader;          // skybox.vert/.frag   - procedural sky
gps::Shader textShader;            // text.vert/.frag     - 2D text and panels

// ---------------- turul de prezentare (T) ----------------
gps::CameraTour naviTour;
const std::vector<glm::vec3> TOUR_POINTS = {
	glm::vec3(  0.0f, 30.0f, 62.0f),   // 0 sus pe cer
	glm::vec3(  0.0f, 3.5f, 50.0f),    // 1 pe drum
	glm::vec3(  0.0f, 2.5f, 38.0f),    // 2 sub poarta
	glm::vec3( -0.5f, 2.6f, 28.0f),    // 3 intre felinare
	glm::vec3(  0.0f, 3.0f, 16.0f),    // 4 catre piateta
	glm::vec3( -4.0f, 4.5f, 6.0f),     // 5 pe langa fantana
	glm::vec3( -6.0f, 4.5f, 0.0f),     // 6 deasupra la tarabe
	glm::vec3( -4.0f, 5.5f, -8.0f),    // 7 peste zidul terasei
	glm::vec3(  3.0f, 5.5f, -12.0f),   // 8 pe terasa
	glm::vec3( 10.0f, 7.0f, -20.0f),   // 9 in fata morii de vant
};

enum TourPhase { TOUR_OFF, TOUR_FLY, TOUR_END };
TourPhase tourPhase = TOUR_OFF;
const float TOUR_SPEED = 5.0f;         
const float END_DURATION = 5.0f;       
float tourTime = 0.0f;                 
float phaseTime = 0.0f;                
float tourDistance = 0.0f;             
glm::vec3 tourCamPos, tourCamTarget;   
glm::vec3 naviForward(0.0f, 0.0f, -1.0f);   

// ---------------- on-screen text ----------------
gps::TextRenderer textRenderer;
bool helpVisible = false;              // Tab

// ---------------- ploaie (R) ----------------
// computed on the GPU (Rain.hpp, rain.vert): one instanced draw call for all the drops
gps::Rain rain;
gps::Shader rainShader;
bool rainEnabled = false;
float rainAmount = 0.0f;       // 0 .. 1, follows rainEnabled slowly (the rain fades in / out)
const int RAIN_DROPS = 20000;
const float RAIN_BOX_SIZE = 50.0f;     // the drops fill a 50 x 30 x 50 m box around the camera
const float RAIN_BOX_HEIGHT = 30.0f;
const float RAIN_FALL_SPEED = 9.0f;    // m/s

// ---------------- fulger (K) ----------------
// doar cand e ploaie intensa apare pe intervale random gen 5 - 12 secunde
bool lightningEnabled = true;
float lightningFlash = 0.0f;   // luminozitate
double lightningStart = -100.0;
double nextLightning = 0.0;

// ---------------- lanterna (J) ----------------
// a spot light held by the camera (see basic.frag)
bool flashlightEnabled = false;
const glm::vec3 FLASHLIGHT_COLOR(2.6f, 2.45f, 2.15f);      // alb, trebuie sa fie mai mari decat 1 valorile ca sa castige la atenuare
const float FLASHLIGHT_INNER = 12.0f;  // degrees: fully lit cone
const float FLASHLIGHT_OUTER = 24.0f;  // degrees: the light ends here

// ---------------- camera position (I) ----------------
bool cameraInfoVisible = false;

// ---------------- coliziuni (C) ----------------
gps::Collision collision;
bool collisionsEnabled = true;
bool showColliders = false;    // F2: draw all the boxes (to show how it works)

// ---------------- borderless fullscreen (F11) ----------------
bool fullscreen = false;
int windowedX, windowedY, windowedWidth, windowedHeight;   // to restore the window

GLenum glCheckError_(const char *file, int line) {
	GLenum errorCode;
	while ((errorCode = glGetError()) != GL_NO_ERROR)
	{
		std::string error;
		switch (errorCode)
		{
		case GL_INVALID_ENUM:                  error = "INVALID_ENUM"; break;
		case GL_INVALID_VALUE:                 error = "INVALID_VALUE"; break;
		case GL_INVALID_OPERATION:             error = "INVALID_OPERATION"; break;
		case GL_OUT_OF_MEMORY:                 error = "OUT_OF_MEMORY"; break;
		case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break;
		}
		std::cout << error << " | " << file << " (" << line << ")" << std::endl;
	}
	return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

void updateProjection() {
	if (retina_width <= 0 || retina_height <= 0)
		return;   

	projection = glm::perspective(glm::radians(80.0f), (float)retina_width / (float)retina_height, 0.1f, 1000.0f);

	myCustomShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(myCustomShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
	lightShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
}

// registered as the FRAMEBUFFER size callback: width and height are already in pixels
// (on HiDPI displays the framebuffer can be bigger than the window, and the viewport is
// measured in framebuffer pixels). It is also called when F11 changes the window
void windowResizeCallback(GLFWwindow* window, int width, int height) {
	fprintf(stdout, "window resized to width: %d , and height: %d\n", width, height);
	retina_width = width;
	retina_height = height;
	glViewport(0, 0, retina_width, retina_height);
	updateProjection();
}

void setTimeOfDay() {
	if (!isNight) {
		lightDir = glm::normalize(glm::vec3(-0.7f, 0.45f, -0.55f));
		lightColor = glm::vec3(1.0f, 0.6f, 0.35f);
		clearColor = glm::vec3(0.55f, 0.28f, 0.32f);   
		fogColor = glm::vec3(0.62f, 0.34f, 0.24f);     
	}
	else {
		lightDir = glm::normalize(glm::vec3(0.4f, 0.8f, 0.3f));
		lightColor = glm::vec3(0.2f, 0.25f, 0.45f);
		clearColor = glm::vec3(0.01f, 0.01f, 0.03f);
		fogColor = glm::vec3(0.02f, 0.03f, 0.06f);     
	}
	glClearColor(clearColor.r, clearColor.g, clearColor.b, 1.0f);

	myCustomShader.useShaderProgram();
	glUniform3fv(glGetUniformLocation(myCustomShader.shaderProgram, "lightColor"), 1, glm::value_ptr(lightColor));
}

void startTour() {
	tourPhase = TOUR_FLY;
	tourTime = phaseTime = tourDistance = 0.0f;
	naviEnabled = true;
	pointLightEnabled[NAVI_LIGHT] = true;
	// the camera starts already next to Navi, so it does not fly in from the old position
	naviForward = glm::vec3(0.0f, 0.0f, -1.0f);       // the road goes towards -Z
	// (the same formula as in updateTour, with forward = -Z and side = +X)
	tourCamPos = naviTour.PositionAt(0.0f) + glm::vec3(0.5f, 1.2f, 3.5f);
	tourCamTarget = naviTour.PositionAt(0.0f) + glm::vec3(0.0f, 0.0f, -2.0f);
	std::cout << "Tour started (" << (int)naviTour.Length() << " m)" << std::endl;
}

void stopTour() {
	tourPhase = TOUR_OFF;
	myCamera = gps::Camera(tourCamPos, tourCamTarget, glm::vec3(0.0f, 1.0f, 0.0f));
	glm::vec3 dir = glm::normalize(tourCamTarget - tourCamPos);
	yaw = glm::degrees(atan2(dir.z, dir.x));      // inverse of Camera::rotate()
	pitch = glm::degrees(asin(dir.y));
	firstMouse = true;
	std::cout << "Tour stopped" << std::endl;
}

// F11: borderless fullscreen - a window without title bar and borders, exactly as big as
// the monitor it is on (not the exclusive fullscreen mode: switching is instant and other
// windows can still be shown on top). The resize callback updates the viewport and the
// projection, like for any resize
void toggleFullscreen() {
	if (!fullscreen) {
		glfwGetWindowPos(glWindow, &windowedX, &windowedY);
		glfwGetWindowSize(glWindow, &windowedWidth, &windowedHeight);

		// the monitor that contains the center of the window (there can be several)
		int count;
		GLFWmonitor** monitors = glfwGetMonitors(&count);
		GLFWmonitor* target = glfwGetPrimaryMonitor();
		int cx = windowedX + windowedWidth / 2, cy = windowedY + windowedHeight / 2;
		for (int i = 0; i < count; i++) {
			int mx, my;
			glfwGetMonitorPos(monitors[i], &mx, &my);
			const GLFWvidmode* m = glfwGetVideoMode(monitors[i]);
			if (cx >= mx && cx < mx + m->width && cy >= my && cy < my + m->height)
				target = monitors[i];
		}

		int mx, my;
		glfwGetMonitorPos(target, &mx, &my);
		const GLFWvidmode* mode = glfwGetVideoMode(target);
		glfwSetWindowAttrib(glWindow, GLFW_DECORATED, GLFW_FALSE);
		glfwSetWindowMonitor(glWindow, NULL, mx, my, mode->width, mode->height, GLFW_DONT_CARE);
	}
	else {
		glfwSetWindowAttrib(glWindow, GLFW_DECORATED, GLFW_TRUE);
		glfwSetWindowMonitor(glWindow, NULL, windowedX, windowedY, windowedWidth, windowedHeight, GLFW_DONT_CARE);
	}
	fullscreen = !fullscreen;
	firstMouse = true;           // the cursor jumps: avoid a sudden turn of the camera
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);

	if (action == GLFW_PRESS) {
		switch (key) {
		case GLFW_KEY_1:
			polygonMode = GL_FILL;
			std::cout << "Solid" << std::endl;
			break;
		case GLFW_KEY_2:
			polygonMode = GL_LINE;
			std::cout << "Wireframe" << std::endl;
			break;
		case GLFW_KEY_3:
			polygonMode = GL_POINT;
			std::cout << "Points" << std::endl;
			break;
		case GLFW_KEY_4:
			flatShading = !flatShading;
			std::cout << (flatShading ? "Flat shading" : "Smooth shading") << std::endl;
			break;
		case GLFW_KEY_B:
			useBlinn = !useBlinn;
			std::cout << (useBlinn ? "Blinn-Phong" : "Phong") << std::endl;
			break;
		case GLFW_KEY_L:
			isNight = !isNight;
			setTimeOfDay();
			std::cout << (isNight ? "Night" : "Dusk") << std::endl;
			break;
		case GLFW_KEY_H:
			shadowsEnabled = !shadowsEnabled;
			std::cout << "Shadows " << (shadowsEnabled ? "ON" : "OFF") << std::endl;
			break;
		case GLFW_KEY_P:
			usePCF = !usePCF;
			std::cout << "PCF " << (usePCF ? "ON" : "OFF") << std::endl;
			break;
		case GLFW_KEY_F:
			fogEnabled = !fogEnabled;
			std::cout << "Fog " << (fogEnabled ? "ON" : "OFF") << std::endl;
			break;
		case GLFW_KEY_5:
			fogDensity = glm::max(fogDensity / 1.25f, FOG_MIN);   // multiplicative steps:
			std::cout << "Fog density " << fogDensity << std::endl; // the same visual change
			break;                                                  // at any density
		case GLFW_KEY_6:
			fogDensity = glm::min(fogDensity * 1.25f, FOG_MAX);
			std::cout << "Fog density " << fogDensity << std::endl;
			break;
		case GLFW_KEY_T:
			if (tourPhase == TOUR_OFF)
				startTour();
			else
				stopTour();
			break;
		case GLFW_KEY_J:
			flashlightEnabled = !flashlightEnabled;
			std::cout << "Flashlight " << (flashlightEnabled ? "ON" : "OFF") << std::endl;
			break;
		case GLFW_KEY_K:
			lightningEnabled = !lightningEnabled;
			// for the demo: when switched on while it rains, the first flash comes at once
			nextLightning = glfwGetTime();
			std::cout << "Lightning " << (lightningEnabled ? "ON" : "OFF") << std::endl;
			break;
		case GLFW_KEY_I: {
			cameraInfoVisible = !cameraInfoVisible;
			// also printed in the console, ready to be copied into TOUR_POINTS
			glm::vec3 c = glm::vec3(glm::inverse(view)[3]);
			printf("camera: glm::vec3(%.1ff, %.1ff, %.1ff)\n", c.x, c.y, c.z);
			break;
		}
		case GLFW_KEY_C:
			collisionsEnabled = !collisionsEnabled;
			std::cout << "Collisions " << (collisionsEnabled ? "ON" : "OFF") << std::endl;
			break;
		case GLFW_KEY_F2:
			showColliders = !showColliders;
			break;
		case GLFW_KEY_R:
			rainEnabled = !rainEnabled;
			std::cout << "Rain " << (rainEnabled ? "ON" : "OFF") << std::endl;
			break;
		case GLFW_KEY_F11:
			toggleFullscreen();
			break;
		case GLFW_KEY_TAB:
			helpVisible = !helpVisible;
			break;
		case GLFW_KEY_O:            // next object: nothing -> Link -> Moara -> ... -> nothing
			selectedObject++;
			if (selectedObject >= (int)sceneObjects.size())
				selectedObject = -1;
			std::cout << "Selected: " << (selectedObject >= 0 ? sceneObjects[selectedObject].name : "nothing") << std::endl;
			break;
		case GLFW_KEY_BACKSPACE:    // reset the selected object
			if (selectedObject >= 0) {
				SceneObject& o = sceneObjects[selectedObject];
				o.position = o.startPosition;
				o.rotationY = o.startRotationY;
				o.scale = o.startScale;
			}
			break;
		case GLFW_KEY_N:
			naviEnabled = !naviEnabled;
			pointLightEnabled[NAVI_LIGHT] = naviEnabled;
			std::cout << "Navi " << (naviEnabled ? "ON" : "OFF") << std::endl;
			break;
		case GLFW_KEY_EQUAL:        // the '+' key (same key as '=')
		case GLFW_KEY_KP_ADD:
			windSpeed = glm::min(windSpeed + 0.5f, 4.0f);
			std::cout << "Wind speed " << windSpeed << std::endl;
			break;
		case GLFW_KEY_MINUS:
		case GLFW_KEY_KP_SUBTRACT:
			windSpeed = glm::max(windSpeed - 0.5f, 0.0f);
			std::cout << "Wind speed " << windSpeed << std::endl;
			break;
		case GLFW_KEY_M:
			mouseCaptured = !mouseCaptured;
			glfwSetInputMode(window, GLFW_CURSOR, mouseCaptured ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
			firstMouse = true;   // avoid a jump when the cursor is captured again
			break;
		}
	}

	if (key >= 0 && key < 1024)
	{
		if (action == GLFW_PRESS)
			pressedKeys[key] = true;
		else if (action == GLFW_RELEASE)
			pressedKeys[key] = false;
	}
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
	if (!mouseCaptured)
		return;
	if (tourPhase != TOUR_OFF) {     // the tour controls the camera
		firstMouse = true;
		return;
	}

	if (firstMouse) {
		lastX = xpos;
		lastY = ypos;
		firstMouse = false;
	}

	float xoffset = (float)(xpos - lastX) * mouseSensitivity;
	float yoffset = (float)(lastY - ypos) * mouseSensitivity;   // y goes from top to bottom
	lastX = xpos;
	lastY = ypos;

	yaw += xoffset;
	pitch += yoffset;

	// avoid flipping the camera when looking straight up / down
	if (pitch > 89.0f)  pitch = 89.0f;
	if (pitch < -89.0f) pitch = -89.0f;

	myCamera.rotate(pitch, yaw);
}

glm::mat4 getObjectMatrix(const SceneObject& o);   // defined below, with the animations

// boxes of the objects that can be moved with the transformation keys (characters,
// windmill, stalls): recomputed from their current model matrix
void updateDynamicColliders() {
	std::vector<gps::AABB> boxes;
	for (const SceneObject& o : sceneObjects) {
		if (!o.model->IsLoaded())
			continue;
		boxes.push_back(gps::Collision::Transform(o.model->getMinBounds(), o.model->getMaxBounds(), getObjectMatrix(o)));
	}
	collision.SetDynamic(boxes);
}

void processMovement()
{
	// the tour controls the camera and nothing can be transformed meanwhile
	if (tourPhase != TOUR_OFF)
		return;

	// transformations of the selected object (held keys, per second -> deltaTime)
	if (selectedObject >= 0) {
		SceneObject& o = sceneObjects[selectedObject];
		// translation on the ground, relative to the camera: "up" moves the object
		// in the direction we look at. Forward = the yaw part of Camera::rotate(),
		// right = forward x up
		glm::vec3 forward(cos(glm::radians(yaw)), 0.0f, sin(glm::radians(yaw)));
		glm::vec3 right(-forward.z, 0.0f, forward.x);
		float move = (pressedKeys[GLFW_KEY_LEFT_SHIFT] ? 9.0f : 3.0f) * deltaTime;
		if (pressedKeys[GLFW_KEY_UP])        o.position += forward * move;
		if (pressedKeys[GLFW_KEY_DOWN])      o.position -= forward * move;
		if (pressedKeys[GLFW_KEY_RIGHT])     o.position += right * move;
		if (pressedKeys[GLFW_KEY_LEFT])      o.position -= right * move;
		if (pressedKeys[GLFW_KEY_PAGE_UP])   o.position.y += move;
		if (pressedKeys[GLFW_KEY_PAGE_DOWN]) o.position.y -= move;
		// rotation around Y, 90 degrees / second
		if (pressedKeys[GLFW_KEY_Q]) o.rotationY += 90.0f * deltaTime;
		if (pressedKeys[GLFW_KEY_E]) o.rotationY -= 90.0f * deltaTime;
		// scaling: multiplied by 1.5 per second (the same feeling at any size)
		if (pressedKeys[GLFW_KEY_X]) o.scale *= pow(1.5f, deltaTime);
		if (pressedKeys[GLFW_KEY_Z]) o.scale /= pow(1.5f, deltaTime);
		o.scale = glm::clamp(o.scale, 0.2f, 5.0f);
	}

	glm::vec3 before = myCamera.getPosition();
	float speed = (pressedKeys[GLFW_KEY_LEFT_SHIFT] ? cameraFastSpeed : cameraSpeed) * deltaTime;
	if (pressedKeys[GLFW_KEY_W]) myCamera.move(gps::MOVE_FORWARD, speed);
	if (pressedKeys[GLFW_KEY_S]) myCamera.move(gps::MOVE_BACKWARD, speed);
	if (pressedKeys[GLFW_KEY_A]) myCamera.move(gps::MOVE_LEFT, speed);
	if (pressedKeys[GLFW_KEY_D]) myCamera.move(gps::MOVE_RIGHT, speed);
	if (pressedKeys[GLFW_KEY_SPACE]) myCamera.move(gps::MOVE_UP, speed);
	if (pressedKeys[GLFW_KEY_LEFT_CONTROL]) myCamera.move(gps::MOVE_DOWN, speed);

	// collisions: the camera moved freely above; if the new position is inside an
	// obstacle, it is replaced by the closest allowed one (sliding along the wall)
	if (collisionsEnabled) {
		updateDynamicColliders();
		myCamera.setPosition(collision.Resolve(before, myCamera.getPosition()));
	}
}

bool initOpenGLWindow()
{
	if (!glfwInit()) {
		fprintf(stderr, "ERROR: could not start GLFW3\n");
		return false;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	//window scaling for HiDPI displays
	glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);

	//for sRBG framebuffer
	glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);

	//for antialising
	glfwWindowHint(GLFW_SAMPLES, 4);

	glWindow = glfwCreateWindow(glWindowWidth, glWindowHeight, "Zelda_PG", NULL, NULL);
	if (!glWindow) {
		fprintf(stderr, "ERROR: could not open window with GLFW3\n");
		glfwTerminate();
		return false;
	}

	glfwSetFramebufferSizeCallback(glWindow, windowResizeCallback);
	glfwSetKeyCallback(glWindow, keyboardCallback);
	glfwSetCursorPosCallback(glWindow, mouseCallback);
	glfwSetInputMode(glWindow, GLFW_CURSOR, GLFW_CURSOR_DISABLED);   // mouse controls the camera

	glfwMakeContextCurrent(glWindow);

	glfwSwapInterval(1);

#if not defined (__APPLE__)
	// start GLEW extension handler
	glewExperimental = GL_TRUE;
	glewInit();
#endif

	// get version info
	const GLubyte* renderer = glGetString(GL_RENDERER); // get renderer string
	const GLubyte* version = glGetString(GL_VERSION); // version as a string
	printf("Renderer: %s\n", renderer);
	printf("OpenGL version supported %s\n", version);

	//for RETINA display
	glfwGetFramebufferSize(glWindow, &retina_width, &retina_height);

	return true;
}

void initOpenGLState()
{
	glViewport(0, 0, retina_width, retina_height);

	glEnable(GL_DEPTH_TEST); // enable depth-testing
	glDepthFunc(GL_LESS); // depth-testing interprets a smaller value as "closer"
	glEnable(GL_CULL_FACE); // cull face
	glCullFace(GL_BACK); // cull back face
	glFrontFace(GL_CCW); // GL_CCW for counter clock-wise

	glEnable(GL_FRAMEBUFFER_SRGB);
	glPointSize(2.0f);   // so the "points" display mode is easier to see
}

void initModels() {
	// link_courage.obj (transparent in the original model) is intentionally not loaded
	const char* linkPath = "models/link/link.obj";
	std::ifstream test(linkPath);
	if (test.good()) {
		test.close();
		linkModel.LoadModel(linkPath, "models/link/");
		linkLoaded = true;
	}
	else {
		std::cerr << "WARNING: " << linkPath << " not found (check the working directory)" << std::endl;
	}

	windmillBody.LoadModel("models/windmill/windmill_body.obj", "models/windmill/");
	windmillBlades.LoadModel("models/windmill/windmill_blades.obj", "models/windmill/");

	naviBody.LoadModel("models/navi/navi.obj", "models/navi/");
	naviWingLeft.LoadModel("models/navi/navi_wing_left.obj", "models/navi/");
	naviWingRight.LoadModel("models/navi/navi_wing_right.obj", "models/navi/");

	// the village, with its own terrain (240 x 240 m)
	kakarikoModel.LoadModel("models/kakariko/kakariko.obj", "models/kakariko/");
	kakarikoGlow.LoadModel("models/kakariko/kakariko_glow.obj", "models/kakariko/");
	pinwheelBlades.LoadModel("models/kakariko/pinwheel_blades.obj", "models/kakariko/");
	mountainsModel.LoadModel("models/mountains/mountains.obj", "models/mountains/");

	sanaeModel.LoadModel("models/sanae/sanae.obj", "models/sanae/");
	utsuhoModel.LoadModel("models/utsuho/utsuho.obj", "models/utsuho/");
	makarModel.LoadModel("models/makar/makar.obj", "models/makar/");
	stall1Model.LoadModel("models/stall_1/stall_1.obj", "models/stall_1/");
	stall3Model.LoadModel("models/stall_3/stall_3.obj", "models/stall_3/");
	potionStallModel.LoadModel("models/potion_stall/potion_stall.obj", "models/potion_stall/");
	krisModel.LoadModel("models/kris/kris.obj", "models/kris/");
	malonModel.LoadModel("models/malon/malon.obj", "models/malon/");
	sabrinaModel.LoadModel("models/sabrina/sabrina.obj", "models/sabrina/");
	waterModel.LoadModel("models/water/water_main.obj", "models/water/");
	lakeRimModel.LoadModel("models/lake/lake_rim.obj", "models/lake/");
	cloudModel.LoadModel("models/cloud/cloud.obj", "models/cloud/");

	for (int t = 0; t < NR_TREE_TYPES; t++) {
		std::string dir = std::string("models/") + TREE_FOLDERS[t] + "/";
		treeModels[t].LoadModel(dir + TREE_NAMES[t] + ".obj", dir);
	}
	fantasyTreeModel.LoadModel("models/fantasy_tree/fantasy_tree.obj", "models/fantasy_tree/");
	// the tour path is built first, so the forest can leave a corridor for it
	naviTour.Init(TOUR_POINTS);
	forest.Generate(42, NR_TREE_TYPES, naviTour.Samples(1.0f), 3.5f);
	// the matrices are sent to the GPU only once: the trees never move
	// (the wind is only a vertex shader deformation)
	for (int t = 0; t < NR_TREE_TYPES; t++)
		treeModels[t].SetupInstancing(forest.matrices[t]);
	// one single instance: drawn the same way as the forest, so it sways in the wind too
	// collisions: the boxes of the village (houses, fountain, tower, gate, lanterns,
	// boulders, terrace) and one thin box around the trunk of every tree
	int villageBoxes = collision.LoadFromFile("models/kakariko/kakariko_colliders.txt");
	for (int t = 0; t < NR_TREE_TYPES; t++) {
		for (const glm::mat4& m : forest.matrices[t]) {
			glm::vec3 base = glm::vec3(m[3]);             // translation = where the tree stands
			float s = glm::length(glm::vec3(m[0]));      // uniform scale of the tree
			collision.AddStatic({ base - glm::vec3(0.35f * s, 0.0f, 0.35f * s),
			                      base + glm::vec3(0.35f * s, 3.0f * s, 0.35f * s) });
		}
	}
	collision.AddStatic({ FANTASY_TREE_POSITION - glm::vec3(1.5f, 0.0f, 1.5f),
	                      FANTASY_TREE_POSITION + glm::vec3(1.5f, 5.0f, 1.5f) });
	std::cout << "Collisions: " << villageBoxes << " village boxes + " << forest.Count() + 1 << " tree trunks" << std::endl;

	glm::mat4 fantasyMatrix = glm::translate(glm::mat4(1.0f), FANTASY_TREE_POSITION);
	fantasyMatrix = glm::rotate(fantasyMatrix, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
	fantasyMatrix = glm::scale(fantasyMatrix, glm::vec3(FANTASY_TREE_SCALE));
	fantasyTreeModel.SetupInstancing(std::vector<glm::mat4>{ fantasyMatrix });
	std::cout << "Forest: " << forest.Count() << " trees of " << NR_TREE_TYPES << " types + the fantasy tree" << std::endl;

	mySkyBox.Load();
	textRenderer.Init();
	rain.Init();

	float windmillYaw = glm::degrees(atan2(WINDMILL_FACE_DIR.x, WINDMILL_FACE_DIR.z)
	                               - atan2(WINDMILL_BLADES_AXIS.x, WINDMILL_BLADES_AXIS.z));
	sceneObjects.push_back({ "Link", &linkModel, LINK_POSITION, 0.0f, 1.0f, LINK_POSITION, 0.0f, 1.0f });
	sceneObjects.push_back({ "Moara", &windmillBody, WINDMILL_POSITION, windmillYaw, 1.0f, WINDMILL_POSITION, windmillYaw, 1.0f });

	glm::vec3 sanaePos = DUO_CENTER - DUO_AXIS * 1.2f;
	glm::vec3 utsuhoPos = DUO_CENTER + DUO_AXIS * 1.2f;
	float sanaeYaw = glm::degrees(atan2(DUO_AXIS.x, DUO_AXIS.z));      
	float utsuhoYaw = sanaeYaw - 180.0f;                               
	sceneObjects.push_back({ "Sanae", &sanaeModel, sanaePos, sanaeYaw, 1.0f, sanaePos, sanaeYaw, 1.0f });
	sceneObjects.push_back({ "Utsuho", &utsuhoModel, utsuhoPos, utsuhoYaw, 1.0f, utsuhoPos, utsuhoYaw, 1.0f });
	const float makarScale = 1.8f;
	glm::vec3 makarPos = LAKE_CENTER + glm::vec3(0.0f, 0.16f - 0.39f * makarScale, 0.0f);
	sceneObjects.push_back({ "Makar", &makarModel, makarPos, 200.0f, makarScale, makarPos, 200.0f, makarScale });

	for (int i = 0; i < NR_STALLS; i++) {
		const MarketStall& m = MARKET[i];
		glm::vec3 facing = glm::normalize(glm::vec3(-m.position.x, 0.0f, -m.position.z));
		float facingAngle = glm::degrees(atan2(facing.x, facing.z));
		float stallYaw = facingAngle - glm::degrees(atan2(m.modelFront.x, m.modelFront.z));
		glm::vec3 along(facing.z, 0.0f, -facing.x);           // along the stall (perpendicular)
		glm::vec3 sellerPos = m.position - facing * m.sellerBack + along * m.sellerSide;
		sceneObjects.push_back({ m.stallName, m.stall, m.position, stallYaw, 1.0f, m.position, stallYaw, 1.0f });
		sceneObjects.push_back({ m.sellerName, m.seller, sellerPos, facingAngle, 1.0f, sellerPos, facingAngle, 1.0f });
	}

	// clouds: random but always the same (fixed seed), 38 - 55 m high and 70 - 140 m
	// away, so from the village they are seen above the mountains (10 - 30 degrees
	// above the horizon, inside the field of view)
	srand(7);
	for (int i = 0; i < 9; i++) {
		float a = 6.2831853f * i / 9.0f + (rand() % 100) / 100.0f;
		float r = 70.0f + (rand() % 70);
		clouds.push_back({ glm::vec3(r * cos(a), 38.0f + (rand() % 17), r * sin(a)),
		                   0.6f + (rand() % 70) / 100.0f, (float)(rand() % 360) });
	}

	// bounding box of the selected object: the 12 edges of the cube [0,1]^3, as lines.
	// It is scaled to the object's min / max corners when drawn
	float e[24][3];
	int n = 0;
	for (int a = 0; a < 3; a++) {              // edges parallel to axis a
		int b = (a + 1) % 3, c = (a + 2) % 3;
		for (int k = 0; k < 4; k++) {          // the 4 combinations of the other two axes
			float p0[3], p1[3];
			p0[a] = 0.0f; p1[a] = 1.0f;
			p0[b] = p1[b] = (float)(k & 1);
			p0[c] = p1[c] = (float)(k >> 1);
			for (int i = 0; i < 3; i++) { e[n][i] = p0[i]; e[n + 1][i] = p1[i]; }
			n += 2;
		}
	}
	glGenVertexArrays(1, &boundsVAO);
	glGenBuffers(1, &boundsVBO);
	glBindVertexArray(boundsVAO);
	glBindBuffer(GL_ARRAY_BUFFER, boundsVBO);
	glBufferData(GL_ARRAY_BUFFER, sizeof(e), e, GL_STATIC_DRAW);
	glEnableVertexAttribArray(0);
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (GLvoid*)0);
	glBindVertexArray(0);
}

void initShaders() {
	myCustomShader.loadShader("shaders/basic.vert", "shaders/basic.frag");
	lightShader.loadShader("shaders/light.vert", "shaders/light.frag");
	depthMapShader.loadShader("shaders/depthMap.vert", "shaders/depthMap.frag");
	skyboxShader.loadShader("shaders/skybox.vert", "shaders/skybox.frag");
	textShader.loadShader("shaders/text.vert", "shaders/text.frag");
	rainShader.loadShader("shaders/rain.vert", "shaders/rain.frag");
}

void initFBO() {
	glGenFramebuffers(1, &shadowMapFBO);

	glGenTextures(1, &depthMapTexture);
	glBindTexture(GL_TEXTURE_2D, depthMapTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT,
		SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMapTexture, 0);

	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);

	if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
		std::cerr << "ERROR: shadow map framebuffer is not complete" << std::endl;

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

glm::mat4 computeLightSpaceTrMatrix() {
	const float sceneRadius = 55.0f;
	glm::vec3 sceneCenter(0.0f, 0.0f, -2.0f);
	glm::mat4 lightView = glm::lookAt(sceneCenter + lightDir * sceneRadius * 1.5f, sceneCenter, glm::vec3(0.0f, 1.0f, 0.0f));
	const GLfloat near_plane = 0.1f, far_plane = sceneRadius * 3.0f;
	glm::mat4 lightProjection = glm::ortho(-sceneRadius, sceneRadius, -sceneRadius, sceneRadius, near_plane, far_plane);
	return lightProjection * lightView;
}

void initUniforms() {
	updateProjection();

	myCustomShader.useShaderProgram();
	GLuint prog = myCustomShader.shaderProgram;

	setTimeOfDay();

	for (int i = 0; i < NR_LANTERNS; i++)
		pointLightPos[i] = LANTERN_POSITIONS[i];
	for (int i = 0; i < NR_POINT_LIGHTS; i++)
		pointLightEnabled[i] = true;

	// attenuation coefficients (lab 8, Table 1, distance 32): the lanterns stand
	// ~10 m apart, so each one must light a circle of a few meters around it
	glUniform1f(glGetUniformLocation(prog, "constant"), 1.0f);
	glUniform1f(glGetUniformLocation(prog, "linear"), 0.14f);
	glUniform1f(glGetUniformLocation(prog, "quadratic"), 0.07f);

	// the shadow map is always read from the same texture unit
	glUniform1i(glGetUniformLocation(prog, "shadowMap"), SHADOW_TEXTURE_UNIT);
}

glm::mat4 getObjectMatrix(const SceneObject& o) {
	glm::mat4 m = glm::translate(glm::mat4(1.0f), o.position);
	m = glm::rotate(m, glm::radians(o.rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
	return glm::scale(m, glm::vec3(o.scale));
}

void updateTour() {
	tourTime += deltaTime;
	phaseTime += deltaTime;
	const glm::vec3 up(0.0f, 1.0f, 0.0f);
	glm::vec3 desiredPos, desiredTarget;

	if (tourPhase == TOUR_FLY) {
		// constant speed: distance = speed * time
		tourDistance = glm::min(tourDistance + TOUR_SPEED * deltaTime, naviTour.Length());
		naviPos = naviTour.PositionAt(tourDistance);

		glm::vec3 ahead = naviTour.PositionAt(tourDistance + 1.0f);
		glm::vec3 flat(ahead.x - naviPos.x, 0.0f, ahead.z - naviPos.z);
		if (glm::length(flat) > 0.01f)
			naviForward = glm::normalize(glm::mix(naviForward, glm::normalize(flat), 1.0f - exp(-4.0f * deltaTime)));
		naviYaw = atan2(naviForward.x, naviForward.z);

		glm::vec3 side = glm::normalize(glm::cross(naviForward, up));
		desiredPos = naviPos - naviForward * 3.5f + up * 1.2f + side * 0.5f;
		desiredTarget = naviPos + naviForward * 2.0f;

		if (tourDistance >= naviTour.Length()) {
			tourPhase = TOUR_END;
			phaseTime = 0.0f;
		}
	} else {                          
		naviPos = TOUR_POINTS.back() + glm::vec3(0.0f, 0.1f * sin(3.0f * tourTime), 0.0f);
		desiredPos = TOUR_POINTS.back() - naviForward * 3.0f + up * 1.5f;
		desiredTarget = WINDMILL_POSITION + glm::vec3(0.0f, 6.0f, 0.0f);   // the middle of the windmill
		if (phaseTime >= END_DURATION) {
			stopTour();
			return;
		}
	}

	// smoothing: every frame the camera covers the same fraction of the remaining
	// distance, so it never jumps (corners of the path, the switch to the end phase).
	// exp(...) makes the fraction independent of the FPS
	float k = 1.0f - exp(-3.0f * deltaTime);
	tourCamPos += (desiredPos - tourCamPos) * k;
	tourCamTarget += (desiredTarget - tourCamTarget) * k;
}

//animatii apelate per frame
void updateAnimations() {
	float t = (float)glfwGetTime();

	bladesAngle += windSpeed * 0.8f * deltaTime;
	pinwheelAngle += windSpeed * 5.0f * deltaTime;
	cloudDrift += windSpeed * 1.2f * deltaTime;
	float rainTarget = rainEnabled ? 1.0f : 0.0f;
	float rainStep = 0.5f * deltaTime;
	rainAmount += glm::clamp(rainTarget - rainAmount, -rainStep, rainStep);

	double now = glfwGetTime();
	if (lightningEnabled && rainAmount > 0.8f) {
		if (now >= nextLightning) {
			lightningStart = now;
			nextLightning = now + 5.0 + (rand() % 700) / 100.0;    
		}
	}
	else if (now > nextLightning) {
		nextLightning = now + 2.0;   
	}
	float age = (float)(now - lightningStart);
	lightningFlash = (age < 0.6f) ? glm::clamp(exp(-6.0f * age) * (0.75f + 0.25f * cos(50.0f * age)), 0.0f, 1.0f) : 0.0f;

	for (int i = 0; i < NR_LANTERNS; i++) {
		float flicker = 0.85f + 0.10f * sin(13.0f * t + i * 1.7f) + 0.05f * sin(31.0f * t + i * 4.1f);
		pointLightColor[i] = LANTERN_COLOR * flicker;
	}

	// Navi: Lissajous curve (different frequencies on X, Y, Z) above the village
	// square, so the path never looks like a simple circle. The height (4.1 - 5.1 m)
	// keeps her above the fountain (3.6 m), the market stalls (3.2 m) and Link; the square is free of houses
	// for |x| < 7 and -5 < z < 7
	glm::vec3 pathPos(7.0f * sin(0.5f * t),
	                  4.6f + 0.5f * sin(1.3f * t),
	                  1.0f + 6.0f * sin(0.8f * t));
	// velocity = derivative of the position; Navi turns to face where she goes
	glm::vec3 vel(3.5f * cos(0.5f * t), 0.0f, 4.8f * cos(0.8f * t));

	if (tourPhase != TOUR_OFF) {
		updateTour();                 // the tour decides where Navi is
	} else {
		naviYaw = atan2(vel.x, vel.z);
		naviPos = pathPos;
	}

	// wings: fast oscillation, +-35 degrees
	naviFlap = glm::radians(35.0f) * sin(25.0f * t);

	pointLightPos[NAVI_LIGHT] = naviPos;
	pointLightColor[NAVI_LIGHT] = NAVI_COLOR * 2.0f;
}

void setModel(const glm::mat4& m) {
	GLuint prog = myCustomShader.shaderProgram;
	glUniformMatrix4fv(glGetUniformLocation(prog, "model"), 1, GL_FALSE, glm::value_ptr(m));
	normalMatrix = glm::mat3(glm::inverseTranspose(view * m));
	glUniformMatrix3fv(glGetUniformLocation(prog, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMatrix));
}

void drawObjects(gps::Shader shader, bool depthPass) {
	shader.useShaderProgram();
	GLint modelLoc = glGetUniformLocation(shader.shaderProgram, "model");

	GLint instLoc = glGetUniformLocation(shader.shaderProgram, "useInstancing");
	glUniform1i(instLoc, 0);
	glUniform1f(glGetUniformLocation(shader.shaderProgram, "time"), (float)glfwGetTime());
	glUniform1f(glGetUniformLocation(shader.shaderProgram, "windStrength"), windSpeed);

	auto sendModel = [&](const glm::mat4& m) {
		if (depthPass)
			glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(m));
		else
			setModel(m);   // also needs the normal matrix
	};

	// the village (already in world coordinates)
	sendModel(glm::mat4(1.0f));
	kakarikoModel.Draw(shader);

	for (int i = 0; i < NR_PINWHEELS; i++) {
		glm::mat4 m = glm::translate(glm::mat4(1.0f), PINWHEEL_POSITIONS[i]);
		m = glm::rotate(m, pinwheelAngle + i * 0.7f, glm::vec3(0.0f, 0.0f, 1.0f));
		sendModel(m);
		pinwheelBlades.Draw(shader);
	}

	//disable temporar la back culling din cauza anumitor modele de pe sketchfab unde back culling face ca parul din spate spre ex sa nu se randeze si arata dubios
	glDisable(GL_CULL_FACE);

	glm::mat4 windmillModel = getObjectMatrix(sceneObjects[WINDMILL_OBJECT]);
	sendModel(windmillModel);
	windmillBody.Draw(shader);

	glm::mat4 bladesModel = windmillModel
		* glm::translate(glm::mat4(1.0f), WINDMILL_BLADES_PIVOT)
		* glm::rotate(glm::mat4(1.0f), bladesAngle, WINDMILL_BLADES_AXIS)
		* glm::translate(glm::mat4(1.0f), -WINDMILL_BLADES_PIVOT);
	sendModel(bladesModel);
	windmillBlades.Draw(shader);

	if (linkLoaded) {
		sendModel(getObjectMatrix(sceneObjects[LINK_OBJECT]));
		linkModel.Draw(shader);
	}

	for (int i = SANAE_OBJECT; i < (int)sceneObjects.size(); i++) {
		glm::mat4 m = getObjectMatrix(sceneObjects[i]);
		if (i == MAKAR_OBJECT) {
			float t = (float)glfwGetTime();
			m = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.03f * sin(1.6f * t), 0.0f)) * m
			  * glm::rotate(glm::mat4(1.0f), glm::radians(6.0f * sin(0.7f * t)), glm::vec3(0.0f, 1.0f, 0.0f));
		}
		sendModel(m);
		sceneObjects[i].model->Draw(shader);
	}
	glEnable(GL_CULL_FACE);

	sendModel(glm::translate(glm::mat4(1.0f), LAKE_CENTER));
	lakeRimModel.Draw(shader);

	glUniform1i(instLoc, 1);
	glDisable(GL_CULL_FACE);
	for (int t = 0; t < NR_TREE_TYPES; t++)
		treeModels[t].DrawInstanced(shader);
	fantasyTreeModel.DrawInstanced(shader);
	glEnable(GL_CULL_FACE);
	glUniform1i(instLoc, 0);
}

void renderScene() {
	glm::mat4 lightSpaceTrMatrix = computeLightSpaceTrMatrix();

	depthMapShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceTrMatrix"),
		1, GL_FALSE, glm::value_ptr(lightSpaceTrMatrix));

	glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glClear(GL_DEPTH_BUFFER_BIT);
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

	drawObjects(depthMapShader, true);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	glViewport(0, 0, retina_width, retina_height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glPolygonMode(GL_FRONT_AND_BACK, polygonMode);

	if (tourPhase != TOUR_OFF)
		view = glm::lookAt(tourCamPos, tourCamTarget, glm::vec3(0.0f, 1.0f, 0.0f));
	else
		view = myCamera.getViewMatrix();

	// the weather: while it rains the sun (or moon) is covered by clouds - its light is
	// weaker - and the air is full of water: the fog is thicker and grey (the same
	// brightness, without the color of the sunset)
	glm::vec3 sceneLightColor = lightColor * (1.0f - 0.45f * rainAmount);
	float sceneFogDensity = fogDensity * (1.0f + 0.8f * rainAmount);
	float fogGrey = (fogColor.r + fogColor.g + fogColor.b) / 3.0f;
	glm::vec3 sceneFogColor = glm::mix(fogColor, glm::vec3(fogGrey), 0.6f * rainAmount);
	// lightning: for a moment a strong bluish-white light comes from the sky (it uses the
	// direction of the directional light, so it also casts shadows) and lights the fog
	sceneLightColor += lightningFlash * glm::vec3(1.6f, 1.7f, 2.0f);
	sceneFogColor = glm::mix(sceneFogColor, glm::vec3(0.6f, 0.62f, 0.7f), 0.5f * lightningFlash);

	myCustomShader.useShaderProgram();
	GLuint prog = myCustomShader.shaderProgram;
	glUniformMatrix4fv(glGetUniformLocation(prog, "view"), 1, GL_FALSE, glm::value_ptr(view));
	glUniform3fv(glGetUniformLocation(prog, "lightColor"), 1, glm::value_ptr(sceneLightColor));
	glUniformMatrix4fv(glGetUniformLocation(prog, "lightSpaceTrMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceTrMatrix));

	glm::vec3 lightDirEye = glm::inverseTranspose(glm::mat3(view)) * lightDir;
	glUniform3fv(glGetUniformLocation(prog, "lightDir"), 1, glm::value_ptr(lightDirEye));
	glUniform1i(glGetUniformLocation(prog, "dirLightEnabled"), dirLightEnabled ? 1 : 0);

	glm::vec3 lightPosEye[NR_POINT_LIGHTS];
	int enabled[NR_POINT_LIGHTS];
	for (int i = 0; i < NR_POINT_LIGHTS; i++) {
		lightPosEye[i] = glm::vec3(view * glm::vec4(pointLightPos[i], 1.0f));
		enabled[i] = pointLightEnabled[i] ? 1 : 0;
	}
	glUniform3fv(glGetUniformLocation(prog, "pointLightPosEye"), NR_POINT_LIGHTS, glm::value_ptr(lightPosEye[0]));
	glUniform3fv(glGetUniformLocation(prog, "pointLightColor"), NR_POINT_LIGHTS, glm::value_ptr(pointLightColor[0]));
	glUniform1iv(glGetUniformLocation(prog, "pointLightEnabled"), NR_POINT_LIGHTS, enabled);
	glUniform1i(glGetUniformLocation(prog, "useBlinn"), useBlinn ? 1 : 0);
	glUniform1i(glGetUniformLocation(prog, "flatShading"), flatShading ? 1 : 0);
	glUniform1i(glGetUniformLocation(prog, "shadowsEnabled"), shadowsEnabled ? 1 : 0);
	glUniform1i(glGetUniformLocation(prog, "usePCF"), usePCF ? 1 : 0);
	glUniform1i(glGetUniformLocation(prog, "spotEnabled"), flashlightEnabled ? 1 : 0);
	glUniform3fv(glGetUniformLocation(prog, "spotColor"), 1, glm::value_ptr(FLASHLIGHT_COLOR));
	glUniform1f(glGetUniformLocation(prog, "spotCosInner"), cos(glm::radians(FLASHLIGHT_INNER)));
	glUniform1f(glGetUniformLocation(prog, "spotCosOuter"), cos(glm::radians(FLASHLIGHT_OUTER)));
	glUniform1i(glGetUniformLocation(prog, "fogEnabled"), fogEnabled ? 1 : 0);
	glUniform1f(glGetUniformLocation(prog, "fogDensity"), sceneFogDensity);
	glUniform3fv(glGetUniformLocation(prog, "fogColor"), 1, glm::value_ptr(sceneFogColor));

	glActiveTexture(GL_TEXTURE0 + SHADOW_TEXTURE_UNIT);
	glBindTexture(GL_TEXTURE_2D, depthMapTexture);
	glActiveTexture(GL_TEXTURE0);

	drawObjects(myCustomShader, false);

	setModel(glm::mat4(1.0f));
	mountainsModel.Draw(myCustomShader);

	glm::mat4 waterMatrix = glm::translate(glm::mat4(1.0f), LAKE_CENTER + glm::vec3(0.0f, 0.10f, 0.0f));
	waterMatrix = glm::scale(waterMatrix, glm::vec3(1.0f, 0.12f, 1.0f));
	setModel(waterMatrix);   // non-uniform scale: the normal matrix (inverse transpose) handles it
	glUniform1i(glGetUniformLocation(prog, "waterMode"), 1);
	glUniform2f(glGetUniformLocation(prog, "clipCenter"), LAKE_CENTER.x, LAKE_CENTER.z);
	glUniform1f(glGetUniformLocation(prog, "clipRadius"), LAKE_RADIUS);
	glDisable(GL_CULL_FACE);
	waterModel.Draw(myCustomShader);
	glEnable(GL_CULL_FACE);
	glUniform1i(glGetUniformLocation(prog, "waterMode"), 0);
	glUniform1f(glGetUniformLocation(prog, "clipRadius"), 0.0f);

	// ---------- sky ----------
	// drawn after the opaque objects: thanks to the depth test (sky at depth 1.0)
	// its fragments are computed only for the pixels that are still empty.
	// Always filled, the wireframe / points modes are only for the objects.
	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	skyboxShader.useShaderProgram();
	glUniform3fv(glGetUniformLocation(skyboxShader.shaderProgram, "sunDir"), 1, glm::value_ptr(lightDir));
	glUniform3fv(glGetUniformLocation(skyboxShader.shaderProgram, "sunColor"), 1, glm::value_ptr(sceneLightColor));
	glUniform1f(glGetUniformLocation(skyboxShader.shaderProgram, "skyDim"), 0.4f * rainAmount);
	glUniform1f(glGetUniformLocation(skyboxShader.shaderProgram, "lightningFlash"), lightningFlash);
	glUniform1i(glGetUniformLocation(skyboxShader.shaderProgram, "isNight"), isNight ? 1 : 0);
	glUniform1i(glGetUniformLocation(skyboxShader.shaderProgram, "fogEnabled"), fogEnabled ? 1 : 0);
	glUniform3fv(glGetUniformLocation(skyboxShader.shaderProgram, "fogColor"), 1, glm::value_ptr(sceneFogColor));
	glUniform1f(glGetUniformLocation(skyboxShader.shaderProgram, "fogDensity"), sceneFogDensity);
	mySkyBox.Draw(skyboxShader, view, projection);
	glPolygonMode(GL_FRONT_AND_BACK, polygonMode);

	// ---------- clouds (semi-transparent) ----------
	// after the sky, so they blend over it. Blending: color = a * cloud + (1 - a) * behind.
	// The depth buffer is only read, not written (glDepthMask(GL_FALSE)): the layers of a
	// cloud must not hide each other. The clouds are drawn from far to near, so the near
	// ones blend over the far ones
	{
		glm::vec3 camPos = glm::vec3(glm::inverse(view)[3]);
		std::vector<std::pair<float, glm::mat4>> sorted;
		std::vector<float> opacity;
		for (const Cloud& c : clouds) {
			glm::vec3 p = c.position;
			// drift along +X and wrap around inside [-RANGE, RANGE]
			p.x = fmod(p.x + cloudDrift + CLOUD_RANGE, 2.0f * CLOUD_RANGE);
			if (p.x < 0.0f) p.x += 2.0f * CLOUD_RANGE;
			p.x -= CLOUD_RANGE;
			glm::mat4 m = glm::translate(glm::mat4(1.0f), p);
			m = glm::rotate(m, glm::radians(c.yaw), glm::vec3(0.0f, 1.0f, 0.0f));
			m = glm::scale(m, glm::vec3(c.scale));
			sorted.push_back({ glm::length(p - camPos), m });
		}
		std::sort(sorted.begin(), sorted.end(),
			[](const std::pair<float, glm::mat4>& a, const std::pair<float, glm::mat4>& b) { return a.first > b.first; });

		myCustomShader.useShaderProgram();
		glUniform1i(glGetUniformLocation(prog, "cloudMode"), 1);
		glUniform1f(glGetUniformLocation(prog, "cloudAlphaScale"), 0.08f);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDepthMask(GL_FALSE);
		glDisable(GL_CULL_FACE);           // the inside of the cloud layers is visible too
		for (auto& s : sorted) {
			// fade out near the wrap-around edge, so a cloud never pops in or out
			float x = s.second[3].x;
			float fade = 1.0f - glm::smoothstep(CLOUD_RANGE - 35.0f, CLOUD_RANGE, std::fabs(x));
			glUniform1f(glGetUniformLocation(prog, "cloudOpacity"), fade);
			setModel(s.second);
			cloudModel.Draw(myCustomShader);
		}
		glEnable(GL_CULL_FACE);
		glDepthMask(GL_TRUE);
		glDisable(GL_BLEND);
		glUniform1i(glGetUniformLocation(prog, "cloudMode"), 0);
	}

	// ---------- light sources, drawn emissive ----------
	lightShader.useShaderProgram();
	GLuint lprog = lightShader.shaderProgram;
	glUniformMatrix4fv(glGetUniformLocation(lprog, "view"), 1, GL_FALSE, glm::value_ptr(view));
	glDisable(GL_CULL_FACE);  

	glm::mat4 identity(1.0f);
	glUniformMatrix4fv(glGetUniformLocation(lprog, "model"), 1, GL_FALSE, glm::value_ptr(identity));
	glm::vec3 glassColor(0.0f);
	for (int i = 0; i < NR_LANTERNS; i++)
		glassColor += pointLightColor[i];
	glassColor /= (float)NR_LANTERNS;
	glUniform3fv(glGetUniformLocation(lprog, "cubeColor"), 1, glm::value_ptr(glassColor));
	kakarikoGlow.Draw(lightShader);

	// ---------- Navi ----------
	if (naviEnabled) {
		glm::mat4 naviModel = glm::translate(glm::mat4(1.0f), naviPos);
		naviModel = glm::rotate(naviModel, naviYaw, glm::vec3(0.0f, 1.0f, 0.0f));
		naviModel = glm::scale(naviModel, glm::vec3(NAVI_SCALE));
		naviModel = glm::translate(naviModel, -NAVI_CENTER);

		glUniformMatrix4fv(glGetUniformLocation(lprog, "model"), 1, GL_FALSE, glm::value_ptr(naviModel));
		glUniform3fv(glGetUniformLocation(lprog, "cubeColor"), 1, glm::value_ptr(NAVI_COLOR));
		naviBody.Draw(lightShader);

		// wings: rotated around the vertical axis through the sphere's center,
		// in opposite directions, like a butterfly
		glm::vec3 wingColor(0.75f, 0.9f, 1.0f); // normal
		//glm::vec3 wingColor(0.55f, 0.0f, 0.65f); // tatl
		glUniform3fv(glGetUniformLocation(lprog, "cubeColor"), 1, glm::value_ptr(wingColor));
		const float flaps[2] = { naviFlap, -naviFlap };
		gps::Model3D* wings[2] = { &naviWingLeft, &naviWingRight };
		for (int w = 0; w < 2; w++) {
			glm::mat4 wingModel = naviModel
				* glm::translate(glm::mat4(1.0f), NAVI_CENTER)
				* glm::rotate(glm::mat4(1.0f), flaps[w], glm::vec3(0.0f, 1.0f, 0.0f))
				* glm::translate(glm::mat4(1.0f), -NAVI_CENTER);
			glUniformMatrix4fv(glGetUniformLocation(lprog, "model"), 1, GL_FALSE, glm::value_ptr(wingModel));
			wings[w]->Draw(lightShader);
		}
	}

	// ---------- bounding box of the selected object (yellow lines) ----------
	// F2: all the collision boxes, red = fixed (village, trees), orange = movable objects
	if (showColliders) {
		updateDynamicColliders();
		glBindVertexArray(boundsVAO);
		for (int list = 0; list < 2; list++) {
			const std::vector<gps::AABB>& boxes = (list == 0) ? collision.StaticBoxes() : collision.DynamicBoxes();
			glm::vec3 color = (list == 0) ? glm::vec3(1.0f, 0.15f, 0.1f) : glm::vec3(1.0f, 0.6f, 0.1f);
			glUniform3fv(glGetUniformLocation(lprog, "cubeColor"), 1, glm::value_ptr(color));
			for (const gps::AABB& b : boxes) {
				glm::mat4 m = glm::translate(glm::mat4(1.0f), b.min) * glm::scale(glm::mat4(1.0f), b.max - b.min);
				glUniformMatrix4fv(glGetUniformLocation(lprog, "model"), 1, GL_FALSE, glm::value_ptr(m));
				glDrawArrays(GL_LINES, 0, 24);
			}
		}
		glBindVertexArray(0);
	}

	if (selectedObject >= 0 && tourPhase == TOUR_OFF && sceneObjects[selectedObject].model->IsLoaded()) {
		const SceneObject& o = sceneObjects[selectedObject];
		glm::vec3 mn = o.model->getMinBounds(), mx = o.model->getMaxBounds();
		glm::mat4 m = getObjectMatrix(o) * glm::translate(glm::mat4(1.0f), mn) * glm::scale(glm::mat4(1.0f), mx - mn);
		glUniformMatrix4fv(glGetUniformLocation(lprog, "model"), 1, GL_FALSE, glm::value_ptr(m));
		glm::vec3 yellow(1.0f, 0.9f, 0.1f);
		glUniform3fv(glGetUniformLocation(lprog, "cubeColor"), 1, glm::value_ptr(yellow));
		glBindVertexArray(boundsVAO);
		glDrawArrays(GL_LINES, 0, 24);
		glBindVertexArray(0);
	}
	glEnable(GL_CULL_FACE);

	// ---------- rain (semi-transparent, drawn last) ----------
	// depth test on (no rain inside the houses), depth write off: the drops are
	// transparent and must not hide each other or what is drawn after them
	if (rainAmount > 0.0f) {
		rainShader.useShaderProgram();
		GLuint rprog = rainShader.shaderProgram;
		glm::vec3 camPos = glm::vec3(glm::inverse(view)[3]);
		glm::vec3 rainColor = 0.5f * sceneLightColor + glm::vec3(0.25f, 0.27f, 0.30f) * (isNight ? 0.4f : 1.0f);
		glUniformMatrix4fv(glGetUniformLocation(rprog, "view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(rprog, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
		glUniform3fv(glGetUniformLocation(rprog, "cameraPos"), 1, glm::value_ptr(camPos));
		glUniform1f(glGetUniformLocation(rprog, "time"), (float)glfwGetTime());
		glUniform1f(glGetUniformLocation(rprog, "windStrength"), windSpeed);
		glUniform1f(glGetUniformLocation(rprog, "boxSize"), RAIN_BOX_SIZE);
		glUniform1f(glGetUniformLocation(rprog, "boxHeight"), RAIN_BOX_HEIGHT);
		glUniform1f(glGetUniformLocation(rprog, "fallSpeed"), RAIN_FALL_SPEED);
		glUniform3fv(glGetUniformLocation(rprog, "rainColor"), 1, glm::value_ptr(rainColor));
		glUniform1f(glGetUniformLocation(rprog, "rainOpacity"), rainAmount);
		glUniform1i(glGetUniformLocation(rprog, "fogEnabled"), fogEnabled ? 1 : 0);
		glUniform1f(glGetUniformLocation(rprog, "fogDensity"), sceneFogDensity);
		glUniform3fv(glGetUniformLocation(rprog, "fogColor"), 1, glm::value_ptr(sceneFogColor));

		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDepthMask(GL_FALSE);
		glDisable(GL_CULL_FACE);       
		rain.Draw(rainShader, RAIN_DROPS);
		glEnable(GL_CULL_FACE);
		glDepthMask(GL_TRUE);
		glDisable(GL_BLEND);
		glPolygonMode(GL_FRONT_AND_BACK, polygonMode);
	}
}

void drawOverlay() {
	if (retina_width <= 0 || retina_height <= 0)
		return;
	float ui = retina_height / 720.0f;    
	textRenderer.Begin(textShader, retina_width, retina_height);

	if (tourPhase != TOUR_OFF) {
		std::string hint = "TUR DE PREZENTARE    T - opreste";
		float s = 1.5f * ui;
		textRenderer.DrawText(hint, retina_width - textRenderer.TextWidth(hint, s) - 20.0f * ui,
			retina_height - 30.0f * ui, s, glm::vec4(1.0f, 1.0f, 1.0f, 0.85f));
	}

	if (cameraInfoVisible) {
		glm::mat4 inv = glm::inverse(view);
		glm::vec3 pos = glm::vec3(inv[3]);
		glm::vec3 dir = -glm::vec3(inv[2]);            
		char info[160];
		snprintf(info, sizeof(info), "camera (%.1f, %.1f, %.1f)   yaw %.0f   pitch %.0f   [I] ascunde",
			pos.x, pos.y, pos.z, glm::degrees(atan2(dir.z, dir.x)), glm::degrees(asin(glm::clamp(dir.y, -1.0f, 1.0f))));
		float s = 1.6f * ui;
		textRenderer.DrawText(info, retina_width - textRenderer.TextWidth(info, s) - 20.0f * ui, 20.0f * ui, s,
			glm::vec4(0.6f, 1.0f, 0.6f, 1.0f));
	}

	if (helpVisible) {
		const std::string help =
			"W A S D, mouse    miscare / privire  (M elibereaza cursorul)\n"
			"Space / Ctrl      sus / jos      Shift  viteza mare\n"
			"1 2 3 / 4         solid, wireframe, puncte / flat-smooth\n"
			"T                 turul de prezentare\n"
			"L                 amurg / noapte\n"
			"H / P             umbre / PCF (margini netede)\n"
			"F                 ceata      5 / 6  ceata mai rara / mai deasa\n"
			"+ / -             viteza vantului (moara, morisci, copaci)\n"
			"N                 Navi\n"
			"B                 Blinn-Phong / Phong\n"
			"O                 selecteaza obiectul urmator (personaje, moara, tarabe)\n"
			"sageti, PgUp/PgDn muta obiectul selectat (pe sol / pe Y)\n"
			"Q / E   Z / X     roteste / scaleaza obiectul selectat\n"
			"Backspace         reseteaza obiectul selectat\n"
			"R                 ploaie      K  fulger (cand ploua)\n"
			"J                 lanterna (lumina spot)\n"
			"I                 pozitia camerei      F11  ecran complet (borderless)\n"
			"C                 coliziuni      F2  arata cutiile de coliziune\n"
			"Tab               ascunde lista      Esc  iesire";
		float titleScale = 2.6f * ui, s = 1.6f * ui, pad = 18.0f * ui;
		float w = textRenderer.TextWidth(help, s), h = textRenderer.TextHeight(help, s) + 40.0f * ui;
		float x = (retina_width - w) / 2.0f, y = (retina_height - h) / 2.0f;
		textRenderer.DrawRect(x - pad, y - pad, w + 2 * pad, h + 2 * pad, glm::vec4(0.0f, 0.0f, 0.0f, 0.65f));
		textRenderer.DrawText("Comenzi", x, y, titleScale, glm::vec4(1.0f, 0.85f, 0.45f, 1.0f));
		textRenderer.DrawText(help, x, y + 40.0f * ui, s, glm::vec4(1.0f, 1.0f, 1.0f, 1.0f));
	} else if (tourPhase == TOUR_OFF) {
		if (selectedObject >= 0) {
			const SceneObject& o = sceneObjects[selectedObject];
			char info[160];
			snprintf(info, sizeof(info), "Obiect: %s   poz (%.1f, %.1f, %.1f)   rot %.0f   scala %.2f",
				o.name.c_str(), o.position.x, o.position.y, o.position.z, o.rotationY, o.scale);
			std::string keys = "sageti / PgUp PgDn - muta   Q E - roteste   Z X - scaleaza   Backspace - reset   O - urmatorul";
			textRenderer.DrawText(info, 20.0f * ui, retina_height - 82.0f * ui, 2.0f * ui, glm::vec4(1.0f, 0.9f, 0.3f, 1.0f));
			textRenderer.DrawText(keys, 20.0f * ui, retina_height - 56.0f * ui, 1.5f * ui, glm::vec4(1.0f, 1.0f, 1.0f, 0.85f));
		}
		textRenderer.DrawText("Tab - comenzi", 20.0f * ui, retina_height - 30.0f * ui, 1.5f * ui, glm::vec4(1.0f, 1.0f, 1.0f, 0.7f));
	}

	textRenderer.End();
}

void updateTiming() {
	double now = glfwGetTime();
	deltaTime = (float)(now - lastFrameTime);
	lastFrameTime = now;

	fpsFrames++;
	if (now - fpsTimer >= 0.5) {
		double fps = fpsFrames / (now - fpsTimer);
		char fog[16];
		snprintf(fog, sizeof(fog), "%.4f", fogDensity);
		std::string title = "Zelda_PG - " + std::to_string((int)(fps + 0.5)) + " FPS";
		glfwSetWindowTitle(glWindow, title.c_str());
		fpsFrames = 0;
		fpsTimer = now;
	}
}

void cleanup() {
	glDeleteBuffers(1, &boundsVBO);
	glDeleteVertexArrays(1, &boundsVAO);
	glDeleteTextures(1, &depthMapTexture);
	glDeleteFramebuffers(1, &shadowMapFBO);

	glfwDestroyWindow(glWindow);
	//close GL context and any other GLFW resources
	glfwTerminate();
}

int main(int argc, const char * argv[]) {

	if (!initOpenGLWindow()) {
		glfwTerminate();
		return 1;
	}

	initOpenGLState();
	initModels();
	initShaders();
	initUniforms();
	initFBO();
	glCheckError();

	std::cout << "Controls:\n"
		<< "  W/A/S/D, mouse   - move / look (M = release / capture the cursor)\n"
		<< "  SPACE / L-CTRL   - up / down\n"
		<< "  L-SHIFT          - fast movement\n"
		<< "  1 / 2 / 3 / 4    - solid / wireframe / points / flat-smooth\n"
		<< "  O                - select the next object (characters, windmill, stalls)\n"
		<< "  arrows, PgUp/PgDn- move the selected object\n"
		<< "  Q / E, Z / X     - rotate / scale the selected object (Backspace = reset)\n"
		<< "  + / -            - wind speed (windmill blades)\n"
		<< "  N                - Navi on / off\n"
		<< "  F                - fog on / off, 5 / 6 - thinner / thicker\n"
		<< "  T                - presentation tour\n"
		<< "  Tab              - list of controls on screen\n"
		<< "  R                - rain on / off\n"
		<< "  F11              - borderless fullscreen\n"
		<< "  J                - flashlight (spot light)\n"
		<< "  K                - lightning (while it rains)\n"
		<< "  I                - camera position on screen (and in the console)\n"
		<< "  C                - collisions on / off (F2 shows the boxes)\n"
		<< "  L                - dusk / night\n"
		<< "  H                - shadows on / off\n"
		<< "  P                - PCF (soft shadow edges) on / off\n"
		<< "  B                - Blinn-Phong / Phong\n";

	lastFrameTime = fpsTimer = glfwGetTime();

	while (!glfwWindowShouldClose(glWindow)) {
		updateTiming();
		processMovement();
		updateAnimations();
		renderScene();
		drawOverlay();

		glfwPollEvents();
		glfwSwapBuffers(glWindow);
	}

	cleanup();

	return 0;
}
