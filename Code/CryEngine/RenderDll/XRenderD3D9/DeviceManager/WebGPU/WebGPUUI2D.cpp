#include <CryCore/Platform/platform.h>
#include "WebGPUUI2D.h"

#include <Cry3DEngine/ImageExtensionHelper.h>
#include <CrySystem/File/CryFile.h>
#include <array>
#include <cstring>

namespace WebGPU
{
namespace
{
struct SVertex
{
	float position[4];
	uint32 color;
	Vec2 uv;
};

struct SClipUniforms
{
	Vec4 softness;
	Vec4 rectangle;
};

wgpu::BlendState BlendState(EUIBlendMode mode)
{
	using F = wgpu::BlendFactor;
	wgpu::BlendState result;
	result.color.srcFactor = F::One;
	result.color.dstFactor = F::OneMinusSrcAlpha;
	result.alpha = result.color;
	switch (mode)
	{
	case EUIBlendMode::NormalStraight: result.color.srcFactor = F::SrcAlpha; break;
	case EUIBlendMode::Add: result.color.dstFactor = F::One; break;
	case EUIBlendMode::Multiply: result.color.srcFactor = F::Dst; break;
	case EUIBlendMode::Screen: result.color.dstFactor = F::OneMinusSrc; break;
	default: break;
	}
	return result;
}
}

bool CUI2D::SBuffer::Upload(const CDevice& device, wgpu::BufferUsage usage, const void* data, uint64 bytes)
{
	if (bytes > device.GetCapabilities().maxBufferSize)
		return false;
	if (!buffer || capacity < bytes)
	{
		wgpu::BufferDescriptor description;
		description.size = std::min<uint64>(device.GetCapabilities().maxBufferSize, std::max<uint64>(bytes + bytes / 2, 256));
		description.size = Align(description.size, uint64(4));
		description.usage = usage | wgpu::BufferUsage::CopyDst;
		buffer = device.GetDevice().CreateBuffer(&description);
		capacity = description.size;
	}
	if (!buffer)
		return false;
	device.GetQueue().WriteBuffer(buffer, 0, data, bytes);
	return true;
}

bool CUI2D::Prepare()
{
	if (m_device.GetState() != CDevice::EState::Ready)
		return false;
	if (m_generation == m_device.GetGeneration())
		return bool(m_layout);

	m_generation = m_device.GetGeneration();
	OnDeviceReset();
	m_gpuTextures.clear();
	m_images.clear();
	m_pipelines.clear();
	m_stencil = nullptr;
	m_vertexBuffer = {};
	m_indexBuffer = {};
	m_uniformBuffer = {};
	m_imageId = 0;

	const auto& device = m_device.GetDevice();
	std::array<wgpu::BindGroupLayoutEntry, 3> entries;
	entries[0].binding = 0;
	entries[0].visibility = wgpu::ShaderStage::Fragment;
	entries[0].buffer.type = wgpu::BufferBindingType::Uniform;
	entries[0].buffer.hasDynamicOffset = true;
	entries[0].buffer.minBindingSize = sizeof(SClipUniforms);
	entries[1].binding = 128;
	entries[1].visibility = wgpu::ShaderStage::Fragment;
	entries[1].texture.sampleType = wgpu::TextureSampleType::Float;
	entries[1].texture.viewDimension = wgpu::TextureViewDimension::e2D;
	entries[2].binding = 256;
	entries[2].visibility = wgpu::ShaderStage::Fragment;
	entries[2].sampler.type = wgpu::SamplerBindingType::Filtering;

	wgpu::BindGroupLayoutDescriptor bindGroup;
	bindGroup.entryCount = entries.size();
	bindGroup.entries = entries.data();
	m_bindings = device.CreateBindGroupLayout(&bindGroup);
	wgpu::PipelineLayoutDescriptor layout;
	layout.bindGroupLayoutCount = 1;
	layout.bindGroupLayouts = &m_bindings;
	m_layout = device.CreatePipelineLayout(&layout);

	wgpu::SamplerDescriptor sampler;
	sampler.magFilter = wgpu::FilterMode::Linear;
	sampler.minFilter = wgpu::FilterMode::Linear;
	m_sampler = device.CreateSampler(&sampler);
	m_white = CreateTexture(wgpu::TextureFormat::RGBA8Unorm, 1, 1);
	const uint32 white = 0xffffffff;
	UploadTexture(m_white, 0, 0, 1, 1, &white, sizeof(white), sizeof(white), 1);
	return m_layout && m_sampler && m_white.view;
}

CUI2D::STexture CUI2D::CreateTexture(wgpu::TextureFormat format, uint32 width, uint32 height) const
{
	const uint32 limit = m_device.GetCapabilities().maxTextureDimension2D;
	if (!width || !height || width > limit || height > limit)
		return {};
	wgpu::TextureDescriptor description;
	description.size = { width, height, 1 };
	description.format = format;
	description.usage = wgpu::TextureUsage::TextureBinding | wgpu::TextureUsage::CopyDst;
	const auto texture = m_device.GetDevice().CreateTexture(&description);
	return { texture, texture ? texture.CreateView() : wgpu::TextureView(), width, height };
}

void CUI2D::UploadTexture(const STexture& texture, uint32 x, uint32 y, uint32 width, uint32 height,
	const void* data, size_t bytes, uint32 pitch, uint32 rows) const
{
	if (!texture.texture)
		return;
	wgpu::TexelCopyTextureInfo destination;
	destination.texture = texture.texture;
	destination.origin = { x, y, 0 };
	wgpu::TexelCopyBufferLayout layout;
	layout.bytesPerRow = pitch;
	layout.rowsPerImage = rows;
	const wgpu::Extent3D size{ width, height, 1 };
	m_device.GetQueue().WriteTexture(&destination, data, bytes, &layout, &size);
}

TUITextureHandle CUI2D::LoadImage(const char* path, uint32& width, uint32& height)
{
	if (const auto found = m_images.find(path); found != m_images.end())
	{
		const auto& texture = m_gpuTextures.at(found->second);
		width = texture.width;
		height = texture.height;
		return found->second;
	}

	CCryFile file;
	const string ddsPath = PathUtil::ReplaceExtension(path, "dds");
	CImageExtensionHelper::DDS_FILE_DESC dds = {};
	if (!file.Open(ddsPath, "rb") || file.ReadRaw(&dds, sizeof(dds)) != sizeof(dds) || !dds.IsValid())
		return 0;
	const auto& header = dds.header;
	if (header.dwCubemapFlags & (DDS_CUBEMAP_ALLFACES | DDS_FLAGS_VOLUME))
		return 0;
	ETEX_Format format;
	if (header.IsDX10Ext())
	{
		CImageExtensionHelper::DDS_HEADER_DXT10 extension = {};
		if (file.ReadRaw(&extension, sizeof(extension)) != sizeof(extension) || extension.arraySize != 1)
			return 0;
		format = DDSFormats::GetFormatByDesc(header.ddspf, extension.dxgiFormat);
	}
	else
		format = DDSFormats::GetFormatByDesc(header.ddspf);
	wgpu::TextureFormat gpuFormat = wgpu::TextureFormat::Undefined;
	uint32 blockSize = 4;
	uint32 bytesPerBlock = 0;
	switch (format)
	{
	case eTF_BC1: gpuFormat = wgpu::TextureFormat::BC1RGBAUnorm; bytesPerBlock = 8; break;
	case eTF_BC2: gpuFormat = wgpu::TextureFormat::BC2RGBAUnorm; bytesPerBlock = 16; break;
	case eTF_BC3: gpuFormat = wgpu::TextureFormat::BC3RGBAUnorm; bytesPerBlock = 16; break;
	case eTF_BC7: gpuFormat = wgpu::TextureFormat::BC7RGBAUnorm; bytesPerBlock = 16; break;
	case eTF_R8G8B8A8: gpuFormat = wgpu::TextureFormat::RGBA8Unorm; blockSize = 1; bytesPerBlock = 4; break;
	case eTF_B8G8R8A8: gpuFormat = wgpu::TextureFormat::BGRA8Unorm; blockSize = 1; bytesPerBlock = 4; break;
	default: return 0;
	}
	if (blockSize != 1 && (!m_device.GetCapabilities().blockCompression ||
		header.dwWidth % blockSize || header.dwHeight % blockSize))
		return 0;
	STexture texture = CreateTexture(gpuFormat, header.dwWidth, header.dwHeight);
	if (!texture.view)
		return 0;
	const uint32 pitch = texture.width / blockSize * bytesPerBlock;
	const uint32 rows = texture.height / blockSize;
	std::vector<uint8> pixels(size_t(pitch) * rows);
	if (file.ReadRaw(pixels.data(), pixels.size()) != pixels.size())
		return 0;
	UploadTexture(texture, 0, 0, texture.width, texture.height, pixels.data(), pixels.size(), pitch, rows);
	width = texture.width;
	height = texture.height;
	const uint32 id = ++m_imageId;
	m_images.emplace(path, id);
	m_gpuTextures.emplace(id, std::move(texture));
	return id;
}

void CUI2D::UploadPendingTextures()
{
	std::vector<STextureSnapshot> dirty;
	std::vector<TUITextureHandle> destroyed;
	ConsumeTextureChanges(dirty, destroyed);
	for (TUITextureHandle texture : destroyed)
		m_gpuTextures.erase(texture);
	for (const auto& snapshot : dirty)
	{
		auto& texture = m_gpuTextures[snapshot.handle];
		if (!texture.texture)
			texture = CreateTexture(snapshot.desc.format == EUITextureFormat::Bgra8 ?
				wgpu::TextureFormat::BGRA8Unorm : wgpu::TextureFormat::RGBA8Unorm,
				snapshot.desc.width, snapshot.desc.height);
		const uint8* pixels = snapshot.pixels.data();
		std::vector<uint32> alpha;
		if (snapshot.desc.format == EUITextureFormat::R8)
		{
			alpha.reserve(snapshot.pixels.size());
			for (uint8 value : snapshot.pixels)
				alpha.push_back(uint32(value) << 24);
			pixels = reinterpret_cast<const uint8*>(alpha.data());
		}
		UploadTexture(texture, snapshot.x, snapshot.y, snapshot.width, snapshot.height,
			pixels, size_t(snapshot.width) * snapshot.height * 4, snapshot.width * 4, snapshot.height);
	}
}

wgpu::RenderPipeline CUI2D::GetPipeline(EUIShaderVariant variant, EUIBlendMode blend, EUIMaskOp mask)
{
	const bool writeMask = mask == EUIMaskOp::Push || mask == EUIMaskOp::Pop;
	const char* fragment = "UI2DPS";
	if (writeMask)
		fragment = "UI2DMaskPS";
	else if (variant == EUIShaderVariant::Alpha)
		fragment = "UI2DAlphaPS";
	else if (variant == EUIShaderVariant::SdfText)
		fragment = "UI2DSdfPS";
	const uint32 key = (uint32(variant) << 16) | (uint32(blend) << 8) | uint32(mask);
	if (const auto found = m_pipelines.find(key); found != m_pipelines.end())
		return found->second;

	wgpu::RenderPipelineDescriptor description;
	description.layout = m_layout;
	description.vertex.module = m_shaders.Find("ui2d", "UI2DVS");
	description.vertex.entryPoint = "UI2DVS";
	wgpu::FragmentState pixel;
	pixel.module = m_shaders.Find("ui2d", fragment);
	pixel.entryPoint = fragment;
	if (!description.vertex.module || !pixel.module)
		return {};
	description.fragment = &pixel;
	std::array<wgpu::VertexAttribute, 3> attributes;
	attributes[0].format = wgpu::VertexFormat::Float32x4;
	attributes[0].offset = offsetof(SVertex, position);
	attributes[0].shaderLocation = 0;
	attributes[1].format = wgpu::VertexFormat::Unorm8x4;
	attributes[1].offset = offsetof(SVertex, color);
	attributes[1].shaderLocation = 1;
	attributes[2].format = wgpu::VertexFormat::Float32x2;
	attributes[2].offset = offsetof(SVertex, uv);
	attributes[2].shaderLocation = 2;
	wgpu::VertexBufferLayout geometry;
	geometry.arrayStride = sizeof(SVertex);
	geometry.attributeCount = attributes.size();
	geometry.attributes = attributes.data();
	description.vertex.bufferCount = 1;
	description.vertex.buffers = &geometry;
	description.primitive.topology = wgpu::PrimitiveTopology::TriangleList;

	wgpu::ColorTargetState color;
	color.format = m_device.GetSurfaceFormat();
	color.writeMask = writeMask ? wgpu::ColorWriteMask::None : wgpu::ColorWriteMask::All;
	const wgpu::BlendState blendState = BlendState(blend);
	color.blend = blend == EUIBlendMode::Replace ? nullptr : &blendState;
	pixel.targets = &color;
	pixel.targetCount = 1;
	wgpu::DepthStencilState stencil;
	stencil.format = wgpu::TextureFormat::Stencil8;
	stencil.depthWriteEnabled = wgpu::OptionalBool::False;
	stencil.stencilFront.compare = mask == EUIMaskOp::None ? wgpu::CompareFunction::Always : wgpu::CompareFunction::Equal;
	if (mask == EUIMaskOp::Push)
		stencil.stencilFront.passOp = wgpu::StencilOperation::IncrementClamp;
	else if (mask == EUIMaskOp::Pop)
		stencil.stencilFront.passOp = wgpu::StencilOperation::DecrementClamp;
	stencil.stencilBack = stencil.stencilFront;
	stencil.stencilWriteMask = writeMask ? 0xff : 0;
	description.depthStencil = &stencil;
	const auto pipeline = m_device.GetDevice().CreateRenderPipeline(&description);
	m_pipelines.emplace(key, pipeline);
	return pipeline;
}

bool CUI2D::Draw(const wgpu::TextureView& output)
{
	UploadPendingTextures();
	TUIFrameHandle handle = 0;
	SReadView frame;
	if (!ConsumeLatest(0, handle, frame))
		return false;
	const bool drawn = DrawFrame(output, frame);
	ReleaseFrame(handle);
	return drawn;
}

bool CUI2D::DrawFrame(const wgpu::TextureView& output, const SReadView& frame)
{
	const uint32 width = frame.desc.viewportWidth;
	const uint32 height = frame.desc.viewportHeight;
	if (!width || !height || width != m_device.GetWidth() || height != m_device.GetHeight() ||
		!frame.counts.vertexCount || !frame.counts.indexCount || !frame.counts.commandCount)
		return false;

	std::vector<SVertex> vertices;
	vertices.reserve(frame.counts.vertexCount);
	for (uint32 i = 0; i < frame.counts.vertexCount; ++i)
	{
		const SUIVertex& in = frame.pVertices[i];
		vertices.push_back({ { 2.0f * in.position.x / width - 1.0f, 1.0f - 2.0f * in.position.y / height, 0.0f, 1.0f },
			in.color, in.uv });
	}
	const uint32 stride = Align(uint32(sizeof(SClipUniforms)), m_device.GetCapabilities().uniformBufferAlignment);
	m_uniforms.resize(size_t(stride) * frame.counts.commandCount);
	for (uint32 i = 0; i < frame.counts.commandCount; ++i)
	{
		const auto& draw = frame.pCommands[i];
		if (draw.firstIndex > frame.counts.indexCount || draw.indexCount > frame.counts.indexCount - draw.firstIndex ||
			draw.constantsOffset > frame.counts.constantsSize ||
			sizeof(SUICommandConstants) > frame.counts.constantsSize - draw.constantsOffset)
			return false;
		SUICommandConstants constants;
		std::memcpy(&constants, frame.pConstants + draw.constantsOffset, sizeof(constants));
		const SClipUniforms uniforms{ constants.softClipSoftness, constants.softClipRectangle };
		std::memcpy(m_uniforms.data() + size_t(stride) * i, &uniforms, sizeof(uniforms));
	}
	if (!m_vertexBuffer.Upload(m_device, wgpu::BufferUsage::Vertex, vertices.data(), vertices.size() * sizeof(SVertex))
		|| !m_indexBuffer.Upload(m_device, wgpu::BufferUsage::Index, frame.pIndices, frame.counts.indexCount * sizeof(uint32))
		|| !m_uniformBuffer.Upload(m_device, wgpu::BufferUsage::Uniform, m_uniforms.data(), m_uniforms.size()))
		return false;

	const auto& device = m_device.GetDevice();
	if (!m_stencil || m_stencil.GetWidth() != width || m_stencil.GetHeight() != height)
	{
		wgpu::TextureDescriptor depth;
		depth.size = { width, height, 1 };
		depth.format = wgpu::TextureFormat::Stencil8;
		depth.usage = wgpu::TextureUsage::RenderAttachment;
		m_stencil = device.CreateTexture(&depth);
	}
	wgpu::RenderPassColorAttachment color;
	color.view = output;
	color.loadOp = wgpu::LoadOp::Clear;
	color.storeOp = wgpu::StoreOp::Store;
	color.clearValue = { 0.02, 0.03, 0.04, 1.0 };
	wgpu::RenderPassDepthStencilAttachment stencil;
	stencil.view = m_stencil.CreateView();
	stencil.depthClearValue = 0.0f;
	stencil.depthReadOnly = true;
	stencil.stencilLoadOp = wgpu::LoadOp::Clear;
	stencil.stencilStoreOp = wgpu::StoreOp::Discard;
	wgpu::RenderPassDescriptor description;
	description.colorAttachmentCount = 1;
	description.colorAttachments = &color;
	description.depthStencilAttachment = &stencil;
	const auto encoder = device.CreateCommandEncoder();
	const auto pass = encoder.BeginRenderPass(&description);
	pass.SetVertexBuffer(0, m_vertexBuffer.buffer);
	pass.SetIndexBuffer(m_indexBuffer.buffer, wgpu::IndexFormat::Uint32);
	std::unordered_map<TUITextureHandle, wgpu::BindGroup> bindGroups;
	for (uint32 i = 0; i < frame.counts.commandCount; ++i)
	{
		const auto& draw = frame.pCommands[i];
		if (!draw.indexCount || (draw.maskOp == EUIMaskOp::Push && !draw.stencilRef))
			continue;
		const auto pipeline = GetPipeline(draw.shader, draw.blend, draw.maskOp);
		if (!pipeline)
			continue;
		const int left = std::max(0, draw.scissor.x);
		const int top = std::max(0, draw.scissor.y);
		const int right = std::min(int(width), draw.scissor.x + draw.scissor.width);
		const int bottom = std::min(int(height), draw.scissor.y + draw.scissor.height);
		if (right <= left || bottom <= top)
			continue;
		auto& group = bindGroups[draw.texture];
		if (!group)
		{
			const auto image = m_gpuTextures.find(draw.texture);
			std::array<wgpu::BindGroupEntry, 3> bindings;
			bindings[0].binding = 0;
			bindings[0].buffer = m_uniformBuffer.buffer;
			bindings[0].size = sizeof(SClipUniforms);
			bindings[1].binding = 128;
			bindings[1].textureView = image != m_gpuTextures.end() && image->second.view ? image->second.view : m_white.view;
			bindings[2].binding = 256;
			bindings[2].sampler = m_sampler;
			wgpu::BindGroupDescriptor textureGroup;
			textureGroup.layout = m_bindings;
			textureGroup.entryCount = bindings.size();
			textureGroup.entries = bindings.data();
			group = device.CreateBindGroup(&textureGroup);
		}
		const uint32 offset = i * stride;
		pass.SetPipeline(pipeline);
		pass.SetScissorRect(left, top, right - left, bottom - top);
		pass.SetBindGroup(0, group, 1, &offset);
		pass.SetStencilReference(draw.maskOp == EUIMaskOp::Push ? draw.stencilRef - 1 : draw.stencilRef);
		pass.DrawIndexed(draw.indexCount, 1, draw.firstIndex, draw.baseVertex);
	}
	pass.End();
	m_device.Submit(encoder.Finish());
	return true;
}
}
