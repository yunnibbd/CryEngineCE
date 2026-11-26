#include "GLoader.h"

#include "../../Format/ByteBuffer.h"
#include "GMovieClip.h"
#include "../Package/ObjectFactory.h"
#include "../Package/PackageRegistry.h"
#include "../Package/UIPackage.h"
#include "../Resources/PackageAssetProvider.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace Cry::FairyGUI
{
namespace
{
FColor DecodeLoaderColor(uint32_t color)
{
	return { ((color >> 24) & 0xffu) / 255.0f, ((color >> 16) & 0xffu) / 255.0f,
		((color >> 8) & 0xffu) / 255.0f, (color & 0xffu) / 255.0f };
}

Format::TResult<void> LoaderError(Format::EFuiErrorCode code, const std::string& message)
{
	return Format::TResult<void>::Failure(Format::MakeFuiError(code, 0, message.c_str()));
}

thread_local std::vector<std::string> g_loaderContentStack;

class FLoaderContentScope
{
public:
	explicit FLoaderContentScope(std::string key)
		: m_key(std::move(key))
	{
		if (g_loaderContentStack.size() >= Format::kDefaultMaximumNestedDepth
			|| std::find(g_loaderContentStack.begin(), g_loaderContentStack.end(), m_key)
				!= g_loaderContentStack.end())
		{
			return;
		}
		g_loaderContentStack.push_back(m_key);
		m_entered = true;
	}

	~FLoaderContentScope()
	{
		if (m_entered)
			g_loaderContentStack.pop_back();
	}

	bool Entered() const { return m_entered; }
	bool DepthExceeded() const
	{
		return g_loaderContentStack.size() >= Format::kDefaultMaximumNestedDepth;
	}

private:
	std::string m_key;
	bool m_entered = false;
};
}

CGLoader::CGLoader(CUIContext& context)
	: CGObject(context, EObjectType::Loader, std::make_shared<CContainer>())
{
	m_container = std::static_pointer_cast<CContainer>(m_displayObject);
	m_imageNode = std::make_shared<CImageNode>();
	m_imageNode->SetOwner(this);
	m_imageNode->SetTouchable(false);
	m_container->AddChild(m_imageNode);
}

CGLoader::~CGLoader()
{
	OnDispose();
}

void CGLoader::SetSize(float width, float height)
{
	CGObject::SetSize(width, height);
	RefreshLayout();
}

void CGLoader::SetIcon(const char* packageUrl)
{
	auto loaded = SetUrl(packageUrl != nullptr ? packageUrl : "");
	if (!loaded) m_lastLoadError = loaded.Error();
}

void CGLoader::SetPlaying(bool playing)
{
	m_playing = playing;
	if (auto* pMovieClip = dynamic_cast<CGMovieClip*>(m_loadedContent.get()))
		pMovieClip->SetPlaying(playing);
}

void CGLoader::SetFrame(int32_t frame)
{
	m_frame = std::max(0, frame);
	if (auto* pMovieClip = dynamic_cast<CGMovieClip*>(m_loadedContent.get()))
		pMovieClip->SetFrame(m_frame);
}

void CGLoader::SetColor(const FColor& color)
{
	m_imageNode->SetColor(color);
	if (auto* pMovieClip = dynamic_cast<CGMovieClip*>(m_loadedContent.get()))
		pMovieClip->SetColor(color);
}

void CGLoader::SetTimeScale(float timeScale)
{
	m_timeScale = std::max(0.0f, timeScale);
	if (auto* pMovieClip = dynamic_cast<CGMovieClip*>(m_loadedContent.get()))
		pMovieClip->SetTimeScale(m_timeScale);
}

void CGLoader::ClearLoadedContent()
{
	if (m_loadedContent != nullptr)
	{
		m_container->RemoveChild(m_loadedContent->DisplayObject());
		m_loadedContent->Dispose();
		m_loadedContent.reset();
	}
	m_imageNode->SetVisible(true);
}

Format::TResult<void> CGLoader::SetUrl(std::string url)
{
	m_url = std::move(url);
	auto loaded = RefreshContent();
	if (!loaded) m_lastLoadError = loaded.Error();
	return loaded;
}

Format::TResult<void> CGLoader::RefreshContent()
{
	m_lastLoadError = {};
	ClearLoadedContent();
	m_context.Textures().Release(m_textureResource);
	m_textureResource = {};
	FTextureRegion emptyRegion;
	ImageNode()->SetTextureRegion(emptyRegion);

	if (m_url.empty())
	{
		RefreshLayout();
		return Format::TResult<void>::Success();
	}
	if (m_url.compare(0, 5, "ui://") != 0)
	{
		if (m_context.Services().pTextureProvider == nullptr)
		{
			emptyRegion.originalSize = Size();
			emptyRegion.packedSize = Size();
			ImageNode()->SetTextureRegion(emptyRegion);
			RefreshLayout();
			return Format::TResult<void>::Success();
		}
		if (!SetTexturePath(m_url.c_str()))
			return LoaderError(Format::EFuiErrorCode::IoError,
				"loader texture could not be acquired: " + m_url);
		FTextureRegion region = ImageNode()->TextureRegion();
		if (region.originalSize.x <= 0.0f || region.originalSize.y <= 0.0f)
		{
			region.originalSize = Size();
			region.packedSize = Size();
			ImageNode()->SetTextureRegion(region);
			RefreshLayout();
		}
		return Format::TResult<void>::Success();
	}

	const std::shared_ptr<CUIPackage>& owner = PackageOwner();
	if (owner == nullptr)
		return Format::TResult<void>::Success();
	CUIPackage* pSourcePackage = nullptr;
	const Format::FPackageItem* pSourceItem = nullptr;
	CPackageAssetProvider assets(m_pPackages);
	if (!assets.ResolveUrl(m_url, *owner, pSourcePackage, pSourceItem))
		return LoaderError(Format::EFuiErrorCode::MissingReference,
			"loader package URL could not be resolved: " + m_url);
	FLoaderContentScope contentScope(pSourcePackage->Id() + ":" + pSourceItem->id);
	if (!contentScope.Entered())
	{
		return LoaderError(contentScope.DepthExceeded()
				? Format::EFuiErrorCode::InvalidCount : Format::EFuiErrorCode::MalformedRecord,
			contentScope.DepthExceeded()
				? "loader component nesting exceeds configured limit of "
					+ std::to_string(Format::kDefaultMaximumNestedDepth) + " levels: " + m_url
				: "recursive loader package content reference: " + m_url);
	}
	if (pSourceItem->type == Format::EWirePackageItemType::MovieClip)
	{
		auto movieClip = std::make_unique<CGMovieClip>(m_context);
		if (m_pPackages != nullptr)
			movieClip->SetPackageOwner(m_pPackages->Share(pSourcePackage));
		auto setup = movieClip->SetupResource(*pSourcePackage, *pSourceItem);
		if (!setup) return setup;
		movieClip->SetTouchable(false);
		movieClip->SetPlaying(m_playing);
		movieClip->SetFrame(m_frame);
		movieClip->SetTimeScale(m_timeScale);
		movieClip->SetColor(m_imageNode->Color());
		m_imageNode->SetVisible(false);
		m_container->AddChild(movieClip->DisplayObjectShared());
		m_loadedContent = std::move(movieClip);
		if (m_autoSize)
			SetSize(static_cast<float>(pSourceItem->width), static_cast<float>(pSourceItem->height));
		RefreshLayout();
		return Format::TResult<void>::Success();
	}
	if (pSourceItem->type == Format::EWirePackageItemType::Component)
	{
		if (m_pPackages == nullptr)
			return LoaderError(Format::EFuiErrorCode::MissingReference,
				"loader component content requires a package registry: " + m_url);
		CObjectFactory factory(m_context, *m_pPackages);
		auto created = factory.Create(*pSourcePackage, *pSourceItem);
		if (!created) return Format::TResult<void>::Failure(created.Error());
		std::unique_ptr<CGObject> content = created.TakeValue();
		content->SetTouchable(false);
		m_imageNode->SetVisible(false);
		m_container->AddChild(content->DisplayObjectShared());
		m_loadedContent = std::move(content);
		if (m_autoSize)
			SetSize(static_cast<float>(pSourceItem->width), static_cast<float>(pSourceItem->height));
		RefreshLayout();
		return Format::TResult<void>::Success();
	}
	if (pSourceItem->type != Format::EWirePackageItemType::Image)
		return LoaderError(Format::EFuiErrorCode::UnsupportedItemType,
			"loader package URL has unsupported content type: " + m_url);

	FTextureRegion region;
	region.originalSize = { static_cast<float>(pSourceItem->width), static_cast<float>(pSourceItem->height) };
	region.packedSize = region.originalSize;
	const Format::FAtlasSprite* pSprite = nullptr;
	const Format::FPackageItem* pAtlas = nullptr;
	std::string texturePath;
	if (!assets.ResolveAtlas(*pSourcePackage, *pSourceItem, pSprite, pAtlas, texturePath))
		return LoaderError(Format::EFuiErrorCode::MissingReference,
			"loader image has no resolvable atlas sprite: " + m_url);
	region.rotated = pSprite->rotated;
	region.offset = { static_cast<float>(pSprite->offset.x), static_cast<float>(pSprite->offset.y) };
	region.originalSize = { static_cast<float>(pSprite->originalSize.width), static_cast<float>(pSprite->originalSize.height) };
	region.packedSize = { static_cast<float>(pSprite->rect.width), static_cast<float>(pSprite->rect.height) };
	region.trimmed = pSprite->offset.x != 0 || pSprite->offset.y != 0
		|| pSprite->originalSize.width != pSprite->rect.width
		|| pSprite->originalSize.height != pSprite->rect.height;
	if (pAtlas != nullptr && pAtlas->width > 0 && pAtlas->height > 0)
	{
		region.uv = CPackageAssetProvider::CalculateAtlasUv(*pSprite, *pAtlas);
	}
	if (m_context.Services().pTextureProvider != nullptr)
	{
		FTextureHandle texture = 0;
		m_textureResource = m_context.Textures().Acquire(texturePath.c_str(), true, texture);
		if (!m_textureResource.IsValid())
			return LoaderError(Format::EFuiErrorCode::IoError,
				"loader atlas texture could not be acquired: " + texturePath);
		region.texture = texture;
	}
	ImageNode()->SetTextureRegion(region);
	if (m_autoSize)
		SetSize(static_cast<float>(pSourceItem->width), static_cast<float>(pSourceItem->height));
	RefreshLayout();
	return Format::TResult<void>::Success();
}

bool CGLoader::SetTexturePath(const char* path, bool premultipliedAlpha)
{
	if (path == nullptr || path[0] == '\0') return false;
	FTextureHandle texture = 0;
	FTextureResourceHandle resource = m_context.Textures().Acquire(path, premultipliedAlpha, texture);
	if (!resource.IsValid()) return false;
	m_context.Textures().Release(m_textureResource);
	m_textureResource = resource;
	FTextureRegion region = ImageNode()->TextureRegion();
	region.texture = texture;
	ImageNode()->SetTextureRegion(region);
	RefreshLayout();
	return true;
}

bool CGLoader::SetFillMode(uint8_t fillMode)
{
	if (fillMode > static_cast<uint8_t>(ELoaderFillType::ScaleNoBorder))
		return false;
	m_fillMode = fillMode;
	RefreshLayout();
	return true;
}

void CGLoader::RefreshLayout()
{
	const FTextureRegion& region = ImageNode()->TextureRegion();
	FVec2 sourceSize = m_loadedContent != nullptr ? m_loadedContent->Size() : region.originalSize;
	if (m_loadedContent == nullptr && (sourceSize.x <= 0.0f || sourceSize.y <= 0.0f))
		sourceSize = region.packedSize;
	if (sourceSize.x <= 0.0f || sourceSize.y <= 0.0f)
	{
		ImageNode()->SetContentBounds({});
		return;
	}

	const FVec2 ownerSize = Size();
	float scaleX = 1.0f;
	float scaleY = 1.0f;
	switch (static_cast<ELoaderFillType>(m_fillMode))
	{
	case ELoaderFillType::None:
		break;
	case ELoaderFillType::Scale:
	{
		const float scale = std::min(ownerSize.x / sourceSize.x, ownerSize.y / sourceSize.y);
		scaleX = scaleY = scale;
		break;
	}
	case ELoaderFillType::ScaleMatchHeight:
		scaleX = scaleY = ownerSize.y / sourceSize.y;
		break;
	case ELoaderFillType::ScaleMatchWidth:
		scaleX = scaleY = ownerSize.x / sourceSize.x;
		break;
	case ELoaderFillType::ScaleFree:
		scaleX = ownerSize.x / sourceSize.x;
		scaleY = ownerSize.y / sourceSize.y;
		break;
	case ELoaderFillType::ScaleNoBorder:
	{
		const float scale = std::max(ownerSize.x / sourceSize.x, ownerSize.y / sourceSize.y);
		scaleX = scaleY = scale;
		break;
	}
	}
	if (m_shrinkOnly)
	{
		scaleX = std::min(scaleX, 1.0f);
		scaleY = std::min(scaleY, 1.0f);
	}
	const float contentWidth = sourceSize.x * std::max(0.0f, scaleX);
	const float contentHeight = sourceSize.y * std::max(0.0f, scaleY);
	float x = 0.0f;
	float y = 0.0f;
	if (m_horizontalAlign == 1) x = (ownerSize.x - contentWidth) * 0.5f;
	else if (m_horizontalAlign == 2) x = ownerSize.x - contentWidth;
	if (m_verticalAlign == 1) y = (ownerSize.y - contentHeight) * 0.5f;
	else if (m_verticalAlign == 2) y = ownerSize.y - contentHeight;
	if (m_loadedContent != nullptr)
	{
		m_loadedContent->SetPosition(x, y);
		m_loadedContent->SetScale(std::max(0.0f, scaleX), std::max(0.0f, scaleY));
	}
	else
		ImageNode()->SetContentBounds({ x, y, contentWidth, contentHeight });
}

Format::TResult<void> CGLoader::SetupLoader(const Format::FBufferView& data,
	const Format::FPackageData& packageData)
{
	Format::CByteBuffer buffer(data);
	buffer.SetVersion(packageData.header.version);
	buffer.SetStringTable(&packageData.stringTable);
	auto found = buffer.SeekBlock(0, 5);
	if (!found) return Format::TResult<void>::Failure(found.Error());
	if (!found.Value()) return Format::TResult<void>::Success();

	auto url = buffer.ReadStringRef();
	auto horizontalAlign = buffer.ReadU8();
	auto verticalAlign = buffer.ReadU8();
	auto fillMode = buffer.ReadU8();
	auto shrinkOnly = buffer.ReadBool();
	auto autoSize = buffer.ReadBool();
	auto showErrorSign = buffer.ReadBool();
	auto playing = buffer.ReadBool();
	auto frame = buffer.ReadI32();
	if (!url || !horizontalAlign || !verticalAlign || !fillMode || !shrinkOnly
		|| !autoSize || !showErrorSign || !playing || !frame)
	{
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "loader setup is truncated"));
	}
	m_url = url.TakeValue();
	m_horizontalAlign = horizontalAlign.Value();
	m_verticalAlign = verticalAlign.Value();
	m_fillMode = fillMode.Value();
	m_shrinkOnly = shrinkOnly.Value();
	m_autoSize = autoSize.Value();
	m_showErrorSign = showErrorSign.Value();
	m_playing = playing.Value();
	m_frame = frame.Value();
	if (m_horizontalAlign > 2 || m_verticalAlign > 2)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, data.Offset(), "loader alignment is out of range"));
	if (m_fillMode > static_cast<uint8_t>(ELoaderFillType::ScaleNoBorder))
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, data.Offset(), "loader fill mode is out of range"));
	if (m_frame < 0)
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, data.Offset(), "loader frame is negative"));

	auto hasColor = buffer.ReadBool();
	if (!hasColor) return Format::TResult<void>::Failure(hasColor.Error());
	if (hasColor.Value())
	{
		auto color = buffer.ReadU32();
		if (!color) return Format::TResult<void>::Failure(color.Error());
		ImageNode()->SetColor(DecodeLoaderColor(color.Value()));
	}
	auto fillMethod = buffer.ReadU8();
	if (!fillMethod) return Format::TResult<void>::Failure(fillMethod.Error());
	if (fillMethod.Value() > static_cast<uint8_t>(EFillMethod::Radial360))
		return Format::TResult<void>::Failure(Format::MakeFuiError(
			Format::EFuiErrorCode::MalformedRecord, data.Offset(), "loader fill method is out of range"));
	if (fillMethod.Value() != 0)
	{
		auto origin = buffer.ReadU8();
		auto clockwise = buffer.ReadBool();
		auto amount = buffer.ReadF32();
		if (!origin || !clockwise || !amount)
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::UnexpectedEnd, buffer.AbsoluteOffset(), "loader fill setup is truncated"));
		const EFillMethod method = static_cast<EFillMethod>(fillMethod.Value());
		const uint8_t maximumOrigin = method == EFillMethod::Horizontal || method == EFillMethod::Vertical ? 1 : 3;
		if (origin.Value() > maximumOrigin || !std::isfinite(amount.Value()))
			return Format::TResult<void>::Failure(Format::MakeFuiError(
				Format::EFuiErrorCode::MalformedRecord, data.Offset(), "loader fill parameters are invalid"));
		ImageNode()->SetFill(method, origin.Value(), clockwise.Value(),
			std::max(0.0f, std::min(1.0f, amount.Value())));
	}
	else
		ImageNode()->SetFill(EFillMethod::None, 0, true, 1.0f);
	RefreshLayout();
	return Format::TResult<void>::Success();
}

void CGLoader::OnDispose()
{
	ClearLoadedContent();
	if (m_imageNode != nullptr) m_imageNode->SetOwner(nullptr);
	m_context.Textures().Release(m_textureResource);
}
}
