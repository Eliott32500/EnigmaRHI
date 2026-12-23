#pragma once

#include <GLFW/glfw3.h>
#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3native.h>

class Window
{
public:

	void Create(int width, int height, const char* title);
	void Destroy();
	GLFWwindow* GetHandle() const { return window; }

private:

	GLFWwindow* window = nullptr;
};