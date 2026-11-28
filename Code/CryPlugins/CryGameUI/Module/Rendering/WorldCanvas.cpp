#include "StdAfx.h"
#include "WorldCanvas.h"
#include <CrySystem/File/ICryPak.h>

#include <Cry3DEngine/I3DEngine.h>
#include <Cry3DEngine/IIndexedMesh.h>
#include <Cry3DEngine/IMaterial.h>
#include <Cry3DEngine/IStatObj.h>
#include <CryEntitySystem/IEntitySystem.h>
#include <CryMath/Cry_Camera.h>
#include <CryPhysics/physinterface.h>
#include <CryRenderer/IRenderer.h>
#include <CryRenderer/ITexture.h>
#include <CrySchematyc/Env/Elements/EnvComponent.h>
#include <CrySchematyc/Env/EnvPackage.h>
#include <CrySchematyc/Env/IEnvRegistrar.h>
#include <CrySchematyc/Env/IEnvRegistry.h>
#include <CrySchematyc/ICore.h>
#include <CrySerialization/Decorators/Resources.h>
#include <CrySystem/ICryPluginManager.h>
#include <CrySystem/IConsole.h>
#include <CrySystem/ITimer.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <vector>

namespace Cry::GameUI
{
namespace
{
constexpr CryGUID SurfacePackage = "3acaefd6-d8bd-4990-8d2d-0b91be26f23c"_cry_guid;
const Vec2i TextureSize(1024, 576);

ICryGameUI* GetGameUI()
{
	Cry::IPluginManager* manager = gEnv && gEnv->pSystem ? gEnv->pSystem->GetIPluginManager() : nullptr;
	return manager ? manager->QueryPlugin<ICryGameUI>() : nullptr;
}

class CCanvasSurface;
std::vector<CCanvasSurface*> g_surfaces;
CCanvasSurface* g_hover = nullptr;
CCanvasSurface* g_capture = nullptr;
CCanvasSurface* g_focus = nullptr;

struct SCanvasAssetPath
{
	string value;

	static void ReflectType(Schematyc::CTypeDesc<SCanvasAssetPath>& desc)
	{
		desc.SetGUID("ba5e494b-9a5e-4c69-b746-b6e1224ef488"_cry_guid);
		desc.SetLabel("Game UI Canvas Asset");
	}

	bool operator==(const SCanvasAssetPath& other) const { return value == other.value; }
	bool operator!=(const SCanvasAssetPath& other) const { return !(*this == other); }
};

bool Serialize(Serialization::IArchive& archive, SCanvasAssetPath& path, const char* name, const char* label)
{
	return archive(Serialization::ResourceSelector<string>(path.value, "GameUICanvas"), name, label);
}

class CCanvasSurface final : public IEntityComponent
{
public:
	static void ReflectType(Schematyc::CTypeDesc<CCanvasSurface>& desc)
	{
		desc.SetGUID("880d7b25-39cb-446e-b86d-64b684e1fe1d"_cry_guid);
		desc.SetLabel("Game UI Canvas Surface");
		desc.SetEditorCategory("Game UI");
		desc.SetDescription("Draws a Game UI canvas on a world-space plane. The front of the plane faces local -Y.");
		desc.SetComponentFlags({ EFlags::Transform, EFlags::Socket, EFlags::Attach, EFlags::ClientOnly });
		desc.AddMember(&CCanvasSurface::m_asset, 'asst', "Canvas", "Canvas",
			"Project-relative path to a .uicanvas asset", SCanvasAssetPath());
		desc.AddMember(&CCanvasSurface::m_width, 'widt', "Width", "Width", "Width in meters", 1.6f);
		desc.AddMember(&CCanvasSurface::m_height, 'heig', "Height", "Height", "Height in meters", 0.9f);
		desc.AddMember(&CCanvasSurface::m_refreshRate, 'rate', "RefreshRate", "Refresh Rate",
			"Maximum updates per second. Zero updates every rendered frame.", 30.0f);
	}

	void SetCanvas(const char* asset, const char* materialTemplate = nullptr)
	{
		Release(GetGameUI());
		m_asset.value = asset;
		m_materialTemplate = materialTemplate ? materialTemplate : "";
	}

	void Render(ICryGameUI& ui, IRenderer& renderer, IUIRenderer& output, const SUIDisplayContext& display)
	{
		if (!m_pEntity || m_pEntity->IsHidden() || m_asset.value.empty() ||
		    !std::isfinite(m_width) || !std::isfinite(m_height) || m_width < 0.01f || m_height < 0.01f)
			return;
		if (m_target && m_deviceGeneration != output.GetDeviceGeneration())
			ReleaseTarget();
		if (!m_canvas && !m_loadFailed)
		{
			m_canvas = ui.CreateCanvas(m_asset.value.c_str());
			m_loadFailed = m_canvas == 0;
		}
		if (!m_canvas)
			return;
		if (!m_target)
		{
			SUIRenderTargetDesc target;
			target.width = TextureSize.x;
			target.height = TextureSize.y;
			target.transient = false;
			TUITextureHandle texture = 0;
			m_target = output.CreateRenderTarget(target, texture);
			m_deviceGeneration = output.GetDeviceGeneration();
		}
		if (!m_target)
			return;

		// The render thread materializes the persistent texture on the first submitted frame.
		if (!m_meshCreated)
		{
			char name[64];
			cry_sprintf(name, "$UI2DTarget_%016llx", static_cast<unsigned long long>(m_target));
			if (ITexture* texture = renderer.EF_GetTextureByName(name, FT_USAGE_ALLOWREADSRGB))
				m_meshCreated = m_materialTemplate.empty()
					? CreateMesh(texture->GetTextureID()) : BindMaterial(texture->GetTextureID());
		}
		const CTimeValue now = gEnv->pTimer ? gEnv->pTimer->GetAsyncTime() : CTimeValue();
		if (m_lastDraw.IsValid() && m_refreshRate > 0.0f
		    && (now - m_lastDraw).GetSeconds() < 1.0f / clamp_tpl(m_refreshRate, 1.0f, 240.0f))
			return;
		SUIDisplayContext targetDisplay = display;
		targetDisplay.width = TextureSize.x;
		targetDisplay.height = TextureSize.y;
		if (ui.RenderCanvas(m_canvas, Vec2(static_cast<float>(TextureSize.x), static_cast<float>(TextureSize.y)), targetDisplay, m_target))
			m_lastDraw = now;
	}

	bool Intersect(const Vec3& origin, const Vec3& direction, float distance, float& hitDistance, Vec2& uv) const
	{
		if (!m_meshCreated || !m_materialTemplate.empty() || !m_pEntity || m_pEntity->IsHidden())
			return false;
		const Matrix34 transform = GetWorldTransformMatrix();
		if (std::abs(transform.GetColumn0().Dot(transform.GetColumn1().Cross(transform.GetColumn2()))) < 1e-8f)
			return false;
		const Matrix34 inverse = transform.GetInverted();
		const Vec3 position = inverse.TransformPoint(origin);
		const Vec3 ray = inverse.TransformVector(direction);
		if (ray.y <= 1e-6f)
			return false;
		hitDistance = -position.y / ray.y;
		if (hitDistance < 0 || hitDistance > distance)
			return false;
		const Vec3 hit = position + ray * hitDistance;
		uv = Vec2(0.5f + hit.x / m_width, 0.5f - hit.z / m_height);
		return uv.x >= 0 && uv.y >= 0 && uv.x < 1 && uv.y < 1;
	}

	CanvasId GetCanvas() const { return m_canvas; }

	void Release(ICryGameUI* ui)
	{
		ReleaseTarget();
		if (ui && m_canvas)
			ui->DestroyCanvas(m_canvas);
		m_canvas = 0;
		m_loadFailed = false;
	}

protected:
	void Initialize() override { g_surfaces.push_back(this); }

	void OnShutDown() override
	{
		Release(GetGameUI());
		g_surfaces.erase(std::remove(g_surfaces.begin(), g_surfaces.end(), this), g_surfaces.end());
	}

	Cry::Entity::EventFlags GetEventMask() const override { return ENTITY_EVENT_COMPONENT_PROPERTY_CHANGED; }

	void ProcessEvent(const SEntityEvent& event) override
	{
		if (event.event == ENTITY_EVENT_COMPONENT_PROPERTY_CHANGED)
			Release(GetGameUI());
	}

private:
	bool BindMaterial(int textureId)
	{
		IMaterialManager* materials = gEnv->p3DEngine->GetMaterialManager();
		IMaterial* prototype = materials->LoadMaterial(m_materialTemplate.c_str(), false);
		if (!prototype)
			return false;
		m_material = materials->CloneMaterial(prototype);
		if (!m_material)
			return false;
		m_material->SetTexture(textureId, EFTT_DIFFUSE);
		m_previousMaterial = m_pEntity->GetMaterial();
		m_pEntity->SetMaterial(m_material);
		return true;
	}

	bool CreateMesh(int textureId)
	{
		IMaterialManager* materials = gEnv->p3DEngine->GetMaterialManager();
		IMaterial* prototype = materials->LoadMaterial("%ENGINE%/GameUI/WorldSurface", false);
		if (!prototype)
			return false;
		_smart_ptr<IMaterial> material = materials->CloneMaterial(prototype);
		material->SetTexture(textureId, EFTT_EMITTANCE);

		_smart_ptr<IStatObj> plane = gEnv->p3DEngine->CreateStatObj();
		plane->SetFlags(plane->GetFlags() | STATIC_OBJECT_GENERATED);
		plane->SetMaterial(material);
		IIndexedMesh* geometry = plane->GetIndexedMesh(true);
		geometry->SetVertexCount(4);
		geometry->SetTexCoordCount(4);
		geometry->SetIndexCount(6);
		geometry->SetSubSetCount(1);
		geometry->SetSubsetIndexVertexRanges(0, 0, 6, 0, 4);
		geometry->SetSubsetMaterialId(0, 0);

		CMesh* mesh = geometry->GetMesh();
		auto* positions = mesh->GetStreamPtr<Vec3>(CMesh::POSITIONS);
		auto* normals = mesh->GetStreamPtr<SMeshNormal>(CMesh::NORMALS);
		auto* uvs = mesh->GetStreamPtr<SMeshTexCoord>(CMesh::TEXCOORDS);
		auto* indices = mesh->GetStreamPtr<vtx_idx>(CMesh::INDICES);
		for (int i = 0; i < 4; ++i)
		{
			const float u = static_cast<float>(i % 2);
			const float v = static_cast<float>(i / 2);
			positions[i] = Vec3((u - 0.5f) * m_width, 0, (0.5f - v) * m_height);
			normals[i] = SMeshNormal(Vec3(0, -1, 0));
			uvs[i] = SMeshTexCoord(u, v);
		}
		const vtx_idx triangles[] = { 0, 2, 1, 1, 2, 3 };
		std::copy(std::begin(triangles), std::end(triangles), indices);
		geometry->CalcBBox();
		geometry->SetSubsetBounds(0, Vec3(ZERO), geometry->GetBBox().GetRadius());
		plane->SetBBoxMin(geometry->GetBBox().min);
		plane->SetBBoxMax(geometry->GetBBox().max);
		plane->Invalidate();
		const int slot = m_pEntity->SetStatObj(plane, GetOrMakeEntitySlotId() | ENTITY_SLOT_ACTUAL, false);
		if (slot >= 0)
			m_pEntity->SetSlotFlags(slot, ENTITY_SLOT_RENDER);
		return slot >= 0;
	}

	void ReleaseTarget()
	{
		if (g_hover == this)
			g_hover = nullptr;
		if (g_capture == this)
			g_capture = nullptr;
		if (g_focus == this)
			g_focus = nullptr;
		if (m_material)
		{
			if (m_pEntity && m_pEntity->GetMaterial() == m_material.get())
				m_pEntity->SetMaterial(m_previousMaterial);
			m_material.reset();
			m_previousMaterial.reset();
		}
		else if (m_meshCreated)
			FreeEntitySlot();
		m_meshCreated = false;
		if (m_target && gEnv->pRenderer)
		{
			IUIRenderer* output = gEnv->pRenderer->GetUIRenderer();
			if (output && output->GetDeviceGeneration() == m_deviceGeneration)
				output->DestroyRenderTarget(m_target);
		}
		m_target = 0;
		m_lastDraw = CTimeValue();
	}

	SCanvasAssetPath m_asset;
	string m_materialTemplate;
	_smart_ptr<IMaterial> m_material;
	_smart_ptr<IMaterial> m_previousMaterial;
	float m_width = 1.6f;
	float m_height = 0.9f;
	float m_refreshRate = 30.0f;
	CTimeValue m_lastDraw;
	CanvasId m_canvas = 0;
	TUIRenderTargetHandle m_target = 0;
	uint32 m_deviceGeneration = 0;
	bool m_meshCreated = false;
	bool m_loadFailed = false;
};
}

bool SetEntityCanvasSurface(IEntity& entity, const char* asset, const char* materialTemplate)
{
	if (!asset || !*asset || !gEnv->pCryPak || !gEnv->pCryPak->IsFileExist(asset))
		return false;
	if (CCanvasSurface* surface = entity.GetOrCreateComponentClass<CCanvasSurface>())
	{
		surface->SetCanvas(asset, materialTemplate);
		return true;
	}
	return false;
}

void RegisterCanvasSurface()
{
	if (gEnv->pSchematyc)
	{
		gEnv->pSchematyc->GetEnvRegistry().RegisterPackage(
			stl::make_unique<Schematyc::CEnvPackage>(SurfacePackage, "Game UI", "CryGameUI", "Game UI canvas surface",
				[](Schematyc::IEnvRegistrar& registrar)
				{
					registrar.Scope(IEntity::GetEntityScopeGUID()).Register(SCHEMATYC_MAKE_ENV_COMPONENT(CCanvasSurface));
				}));
	}
}

void UnregisterCanvasSurface()
{
	if (gEnv && gEnv->pSchematyc)
		gEnv->pSchematyc->GetEnvRegistry().DeregisterPackage(SurfacePackage);
}

void ReleaseCanvasSurfaces(ICryGameUI& ui)
{
	for (CCanvasSurface* surface : g_surfaces)
		surface->Release(&ui);
}

void RenderCanvasSurfaces(ICryGameUI& ui, IRenderer& renderer, IUIRenderer& output, const SUIDisplayContext& display)
{
	for (CCanvasSurface* surface : g_surfaces)
		surface->Render(ui, renderer, output, display);
}

bool DispatchCanvasRay(ICryGameUI& ui, EPointerEvent event, const Vec3& origin, const Vec3& direction, float distance)
{
	if (event == EPointerEvent::Cancel || event == EPointerEvent::Leave)
	{
		if (g_hover)
			ui.HandlePointer(g_hover->GetCanvas(), event, Vec2(ZERO));
		if (event == EPointerEvent::Cancel)
		{
			if (g_capture && g_capture != g_hover)
				ui.HandlePointer(g_capture->GetCanvas(), event, Vec2(ZERO));
			if (g_focus && g_focus != g_capture && g_focus != g_hover)
				ui.HandlePointer(g_focus->GetCanvas(), event, Vec2(ZERO));
			g_capture = g_focus = nullptr;
		}
		g_hover = nullptr;
		return false;
	}

	CCanvasSurface* closest = nullptr;
	Vec2 coordinate(ZERO);
	if (origin.IsValid() && direction.IsValid() && direction.GetLengthSquared() > 1e-8f
	    && std::isfinite(distance) && distance > 0)
	{
		const Vec3 ray = direction.GetNormalized();
		float limit = distance;
		for (CCanvasSurface* surface : g_surfaces)
		{
			float hitDistance;
			Vec2 uv;
			if (surface->Intersect(origin, ray, limit, hitDistance, uv))
			{
				closest = surface;
				coordinate = uv;
				limit = hitDistance;
			}
		}
		ray_hit obstruction;
		if (closest && gEnv->pPhysicalWorld && limit > 0.001f &&
		    gEnv->pPhysicalWorld->RayWorldIntersection(origin, ray * (limit - 0.001f),
			    ent_static | ent_terrain | ent_rigid | ent_sleeping_rigid, rwi_stop_at_pierceable, &obstruction, 1) > 0)
			closest = nullptr;
	}

	if (g_hover && g_hover != closest)
		ui.HandlePointer(g_hover->GetCanvas(), EPointerEvent::Leave, Vec2(ZERO));
	g_hover = closest;
	if (g_capture && (event == EPointerEvent::Move || event == EPointerEvent::Release))
	{
		CCanvasSurface* captured = g_capture;
		if (event == EPointerEvent::Release)
			g_capture = nullptr;
		return ui.HandlePointer(captured->GetCanvas(), event, captured == closest ? coordinate : Vec2(-1, -1));
	}
	const bool handled = closest && ui.HandlePointer(closest->GetCanvas(), event, coordinate);
	if (event == EPointerEvent::Press)
	{
		if (g_focus && (g_focus != closest || !handled))
			ui.HandlePointer(g_focus->GetCanvas(), EPointerEvent::Cancel, Vec2(ZERO));
		g_capture = g_focus = handled ? closest : nullptr;
	}
	return handled;
}

CanvasId GetWorldCanvasFocus()
{
	return g_focus ? g_focus->GetCanvas() : 0;
}

void SpawnCanvasSurface(IConsoleCmdArgs* args)
{
	if (args->GetArgCount() != 2 || !gEnv->pEntitySystem)
		return;
	const CCamera& camera = gEnv->pSystem->GetViewCamera();
	SEntitySpawnParams entity;
	entity.sName = "Game UI Canvas Surface";
	entity.vPosition = camera.GetPosition() + camera.GetViewdir() * 3.0f;
	entity.qRotation = Quat(camera.GetMatrix());
	entity.nFlags = ENTITY_FLAG_CLIENT_ONLY;
	if (IEntity* surface = gEnv->pEntitySystem->SpawnEntity(entity))
	{
		if (CCanvasSurface* component = surface->CreateComponentClass<CCanvasSurface>())
			component->SetCanvas(args->GetArg(1));
	}
}
}
