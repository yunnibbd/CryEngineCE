// Copyright 2004-2021 Crytek GmbH / Crytek Group. All rights reserved.

#include <spirv_msl.hpp>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace
{
std::vector<uint32_t> ReadProgram(const char* path)
{
	std::ifstream input(path, std::ios::binary | std::ios::ate);
	if (!input)
		throw std::runtime_error("Cannot open SPIR-V input");
	const std::streamoff length = input.tellg();
	if (length < 20 || length % sizeof(uint32_t))
		throw std::runtime_error("Invalid SPIR-V input length");
	std::vector<uint32_t> words(static_cast<size_t>(length) / sizeof(uint32_t));
	input.seekg(0);
	if (!input.read(reinterpret_cast<char*>(words.data()), length) || words[0] != spv::MagicNumber)
		throw std::runtime_error("Invalid SPIR-V input");
	return words;
}

void SetVertexPosition(spirv_cross::CompilerMSL& compiler, const spirv_cross::ShaderResources& resources)
{
	// Depth and GBuffer passes use EQUAL for the same geometry.
	for (const auto& output : resources.builtin_outputs)
	{
		if (output.builtin == spv::BuiltInPosition)
		{
			compiler.set_decoration(output.resource.id, spv::DecorationInvariant);
			return;
		}
	}
	// Legacy CryFX uses POSITION instead of SV_Position for some vertex outputs.
	for (const auto& output : resources.stage_outputs)
	{
		auto semantic = compiler.get_decoration_string(output.id, spv::DecorationHlslSemanticGOOGLE);
		std::transform(semantic.begin(), semantic.end(), semantic.begin(), [](unsigned char c) { return std::toupper(c); });
		if (semantic == "POSITION" || semantic == "POSITION0")
		{
			compiler.unset_decoration(output.id, spv::DecorationLocation);
			compiler.set_decoration(output.id, spv::DecorationBuiltIn, spv::BuiltInPosition);
			compiler.set_decoration(output.id, spv::DecorationInvariant);
			return;
		}
	}
}

void Convert(const char* input, const char* entry, const char* output, const char* metadata)
{
	spirv_cross::CompilerMSL compiler(ReadProgram(input));
	const auto stage = compiler.get_execution_model();
	compiler.set_entry_point(entry, stage);

	auto options = compiler.get_msl_options();
	options.platform = spirv_cross::CompilerMSL::Options::macOS;
	options.set_msl_version(3, 1);
	options.texture_buffer_native = true;
	options.pad_fragment_output_components = true;
	compiler.set_msl_options(options);

	const auto resources = compiler.get_shader_resources(compiler.get_active_interface_variables());
	if (stage == spv::ExecutionModelVertex)
		SetVertexPosition(compiler, resources);
	const std::string program = compiler.compile();
	std::ofstream generated(output, std::ios::binary);
	generated << program;
	if (!generated)
		throw std::runtime_error("Could not write Metal shader source");

	std::ofstream json(metadata, std::ios::binary);
	json << "{\"entry\":\"" << compiler.get_cleansed_entry_point_name(entry, stage) << "\",";
	if (stage == spv::ExecutionModelGLCompute)
	{
		json << "\"groupX\":" << compiler.get_execution_mode_argument(spv::ExecutionModeLocalSize, 0) << ","
		     << "\"groupY\":" << compiler.get_execution_mode_argument(spv::ExecutionModeLocalSize, 1) << ","
		     << "\"groupZ\":" << compiler.get_execution_mode_argument(spv::ExecutionModeLocalSize, 2) << ",";
	}
	if (compiler.needs_buffer_size_buffer())
		json << "\"bufferSizeIndex\":" << options.buffer_size_buffer_index << ",";

	json << "\"bindings\":[";
	bool first = true;
	const auto writeBindings = [&](const auto& list, unsigned type)
	{
		for (const auto& resource : list)
		{
			const unsigned index = compiler.get_automatic_msl_resource_binding(resource.id);
			if (index == ~0u)
				continue;
			if (stage == spv::ExecutionModelVertex && type == 0 && index >= 16)
				throw std::runtime_error("Vertex shader buffer binding overlaps vertex streams");
			const unsigned binding = compiler.get_decoration(resource.id, spv::DecorationBinding);
			json << (first ? "" : ",") << "{\"register\":" << binding << ",\"index\":" << index << ",\"type\":" << type << "}";
			first = false;
		}
	};
	writeBindings(resources.uniform_buffers, 0);
	writeBindings(resources.storage_buffers, 0);
	writeBindings(resources.separate_images, 1);
	writeBindings(resources.storage_images, 1);
	writeBindings(resources.separate_samplers, 2);
	if (!resources.sampled_images.empty() || !resources.push_constant_buffers.empty())
		throw std::runtime_error("Combined samplers and push constants require explicit resource bindings");
	json << "]}\n";
	if (!json)
		throw std::runtime_error("Could not write Metal shader reflection");
}
}

int main(int argc, char** argv)
{
	if (argc != 5)
	{
		std::cerr << "Usage: CryMetalShaderCompiler shader.spv entry shader.metal bindings.json\n";
		return 1;
	}
	try
	{
		Convert(argv[1], argv[2], argv[3], argv[4]);
		return 0;
	}
	catch (const std::exception& error)
	{
		std::cerr << error.what() << '\n';
		return 1;
	}
}
