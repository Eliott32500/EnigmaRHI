#pragma once

#include "../include/Model.h"
#include "../include/texture.h"
#include "../include/camera.h"
#include "../include/window.h"
#include "../include/renderer.h"
#include "../include/ImguiImplVulkan.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <iostream>
#include <limits>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <unordered_map>
#include <vector>

struct RenderObject
{
	std::array<EnigmaRHI::IBindingSet*, EnigmaRHI::MAX_FRAMES_IN_FLIGHT> frameSets = {};
	Model* model = nullptr;
	EnigmaRHI::IImage* texture = nullptr;

	glm::mat4 T = glm::mat4(1.f);
	glm::mat4 R = glm::mat4(1.f);
	glm::mat4 S = glm::mat4(1.f);
};

class Application
{
public:

	void Run();

private:

	Camera* cam = nullptr;

	Renderer* renderer = nullptr;

	void InitAPI();
	void MainLoop();
	void CleanUp();

	Window* window = nullptr;

	const uint32_t WIDTH = 1920;
	const uint32_t HEIGHT = 1080;

	const char* TEXTURE_PATH = "Assets/Textures/viking_room.png";
	const char* MODEL_PATH = "Assets/Meshes/viking_room.obj";
	const char* TEXTURE_PATH2 = "Assets/Textures/container.png";
	const char* MODEL_PATH2 = "Assets/Meshes/cube.obj";

	void DrawFrame();
	void ResizeSwapChain();

	ImguiImplVulkan* imgui = nullptr;

	std::vector<RenderObject*> renderObjets;
	RenderObject* CreateObject(const char* modelPath, const char* texturePath, glm::vec3 translate, float rotate, glm::vec3 scale);
};