#include "window.h"
#include "InputManager.h"

void Window::Create(int width, int height, const char* title)
{
	glfwInit();

	glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
	glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

	window = glfwCreateWindow(width, height, title, nullptr, nullptr);
	glfwSetWindowUserPointer(window, this);
	glfwSetCursorPosCallback(window, InputManager::MouseCallback);
}

void  Window::Destroy()
{
	glfwDestroyWindow(window);
	glfwTerminate();
}
