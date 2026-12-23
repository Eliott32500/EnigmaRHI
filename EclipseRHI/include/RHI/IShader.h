#pragma once

#include "RHI/IShaderModule.h"

namespace EnigmaRHI
{
	struct Shader
	{
		IShaderModule* vertShader = nullptr;
		IShaderModule* fragShader = nullptr;
		IShaderModule* geomShader = nullptr;
		IShaderModule* computeShader = nullptr;
		IShaderModule* tessControlShader = nullptr;
		IShaderModule* tessEvalShader = nullptr;
		IShaderModule* meshShader = nullptr;
		IShaderModule* taskShader = nullptr;
	};
}