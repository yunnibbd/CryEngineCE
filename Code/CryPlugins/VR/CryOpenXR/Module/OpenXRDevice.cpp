#include "StdAfx.h"
#include "OpenXRDevice.h"
#include <CrySystem/ISystem.h>
#include <CrySystem/IConsole.h>
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#define XR_USE_GRAPHICS_API_D3D11
#define XR_USE_PLATFORM_WIN32
#define XR_NO_PROTOTYPES
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <array>
#include <atomic>
#include <mutex>

namespace CryVR
{
namespace
{
using Microsoft::WRL::ComPtr;

#define CRY_XR_FUNCTIONS(X) \
	X(DestroyInstance) X(GetSystem) X(GetSystemProperties) X(EnumerateViewConfigurationViews) \
	X(GetD3D11GraphicsRequirementsKHR) X(CreateSession) X(DestroySession) X(PollEvent) \
	X(EnumerateEnvironmentBlendModes) X(BeginSession) X(EndSession) X(WaitFrame) X(BeginFrame) X(EndFrame) \
	X(CreateReferenceSpace) X(DestroySpace) X(LocateSpace) X(LocateViews) X(GetReferenceSpaceBoundsRect) \
	X(EnumerateSwapchainFormats) X(CreateSwapchain) X(DestroySwapchain) X(EnumerateSwapchainImages) \
	X(AcquireSwapchainImage) X(WaitSwapchainImage) X(ReleaseSwapchainImage) \
	X(StringToPath) X(CreateActionSet) X(DestroyActionSet) X(CreateAction) X(DestroyAction) \
	X(SuggestInteractionProfileBindings) X(AttachSessionActionSets) X(CreateActionSpace) X(SyncActions) \
	X(GetActionStateBoolean) X(GetActionStateFloat) X(GetActionStateVector2f) X(GetActionStatePose) X(ApplyHapticFeedback)

struct Dispatch
{
	PFN_xrGetInstanceProcAddr GetInstanceProcAddr = nullptr;
	PFN_xrCreateInstance CreateInstance = nullptr;
	PFN_xrEnumerateInstanceExtensionProperties EnumerateInstanceExtensionProperties = nullptr;
#define CRY_XR_DECLARE(name) PFN_xr##name name = nullptr;
	CRY_XR_FUNCTIONS(CRY_XR_DECLARE)
#undef CRY_XR_DECLARE
	bool LoadInstance(XrInstance instance)
	{
#define CRY_XR_LOAD(name) if (XR_FAILED(GetInstanceProcAddr(instance, "xr" #name, reinterpret_cast<PFN_xrVoidFunction*>(&name))) || !name) return false;
		CRY_XR_FUNCTIONS(CRY_XR_LOAD)
#undef CRY_XR_LOAD
		return true;
	}
};
#undef CRY_XR_FUNCTIONS

const Quat& XrToCryBasis()
{
	static const Quat basis = Quat::CreateRotationX(gf_PI * .5f);
	return basis;
}

QuatT RawPose(const XrPosef& pose)
{
	return QuatT(Quat(pose.orientation.w, pose.orientation.x, pose.orientation.y, pose.orientation.z).GetNormalized(),
	             Vec3(pose.position.x, pose.position.y, pose.position.z));
}

QuatT ToCry(const XrPosef& pose)
{
	const QuatT raw = RawPose(pose);
	const Quat& basis = XrToCryBasis();
	return QuatT(basis * raw.q * basis.GetInverted(), basis * raw.t);
}

XrPosef ToXr(const QuatT& pose)
{
	const Quat& basis = XrToCryBasis();
	const Quat q = basis.GetInverted() * pose.q * basis;
	const Vec3 t = basis.GetInverted() * pose.t;
	return {{q.v.x, q.v.y, q.v.z, q.w}, {t.x, t.y, t.z}};
}

HmdTrackingState Tracking(const XrSpaceLocation& location, bool local)
{
	HmdTrackingState result;
	if (!(location.locationFlags & XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))
		return result;
	const QuatT pose = local ? ToCry(location.pose) : RawPose(location.pose);
	result.pose.orientation = pose.q;
	result.pose.position = pose.t;
	result.statusFlags = eHmdStatus_HmdConnected | eHmdStatus_OrientationTracked;
	if (location.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT)
		result.statusFlags |= eHmdStatus_PositionConnected | eHmdStatus_PositionTracked;
	return result;
}

struct HandState
{
	HmdTrackingState native, local;
	HmdTrackingState aim;
	std::array<SOpenXRHandJoint, OpenXRHandJointCount> joints;
	bool handTracked = false;
	float trigger = 0.f, grip = 0.f;
	Vec2 stick = ZERO;
	bool select = false, menu = false;
};

struct TrackingSnapshot
{
	HmdTrackingState native, local;
	std::array<HandState, 2> hands;
	std::array<QuatT, 2> eyes = {{QuatT(Quat(IDENTITY), Vec3(-.032f, 0, 0)), QuatT(Quat(IDENTITY), Vec3(.032f, 0, 0))}};
	std::array<XrFovf, 2> fov = {{{-.8f, .8f, .8f, -.8f}, {-.8f, .8f, .8f, -.8f}}};
	Vec2 bounds = ZERO;
	bool validEyes = false;
};

struct Swapchain
{
	XrSwapchain handle = XR_NULL_HANDLE;
	std::vector<XrSwapchainImageD3D11KHR> images;
	uint32 width = 0, height = 0;
};

class COpenXRDevice final : public IOpenXRDevice, public IHmdController
{
public:
	~COpenXRDevice() override;
	bool Probe();
	void AddRef() override { ++m_refs; }
	void Release() override { if (--m_refs == 0) delete this; }
	EHmdClass GetClass() const override { return eHmdClass_OpenXR; }
	void GetDeviceInfo(HmdDeviceInfo& info) const override;
	void GetCameraSetupInfo(float& fov, float& aspect) const override;
	HMDCameraSetup GetHMDCameraSetup(int eye, float aspect, float nearPlane) const override;
	void UpdateInternal(EInternalUpdate) override {}
	void RecenterPose() override { m_recenter = true; }
	void UpdateTrackingState(EVRComponent, uint64_t) override;
	const HmdTrackingState& GetNativeTrackingState() const override { return m_main.native; }
	const HmdTrackingState& GetLocalTrackingState() const override { return m_disabled ? m_identity : m_main.local; }
	Quad GetPlayArea() const override;
	Vec2 GetPlayAreaSize() const override { return m_main.bounds; }
	const IHmdController* GetController() const override { return this; }
	int GetControllerCount() const override { return 2; }
	void GetPreferredRenderResolution(unsigned& width, unsigned& height) override { width = m_width; height = m_height; }
	void DisableHMDTracking(bool disable) override { m_disabled = disable; }
	stl::optional<Matrix34> RequestAsyncCameraUpdate(uint64_t, const Quat& origin, const Vec3& position) override;

	bool IsConnected(EHmdController id) const override { return uint32(id)<2 && m_main.hands[id].local.statusFlags!=0; }
	bool IsButtonPressed(EHmdController id, EKeyId key) const override;
	bool IsButtonTouched(EHmdController, EKeyId) const override { return false; }
	bool IsGestureTriggered(EHmdController, EKeyId) const override { return false; }
	float GetTriggerValue(EHmdController id, EKeyId key) const override;
	Vec2 GetThumbStickValue(EHmdController id, EKeyId) const override { return uint32(id)<2 ? m_main.hands[id].stick : Vec2(ZERO); }
	const HmdTrackingState& GetNativeTrackingState(EHmdController id) const override { return uint32(id)<2 ? m_main.hands[id].native : m_identity; }
	const HmdTrackingState& GetLocalTrackingState(EHmdController id) const override { return uint32(id)<2 ? m_main.hands[id].local : m_identity; }
	void ApplyForceFeedback(EHmdController id, float frequency, float amplitude) override;
	void SetLightColor(EHmdController, TLightColor) override {}
	TLightColor GetControllerColor(EHmdController) const override { return 0; }
	uint32 GetCaps(EHmdController id) const override { return uint32(id)<2 ? eCaps_Buttons | eCaps_Tracking | eCaps_Sticks | eCaps_ForceFeedback : 0; }

	bool InitializeD3D11(void* device, uint32 width, uint32 height) override;
	void ShutdownGraphics() override;
	void BeginFrame(uint64 frameId) override;
	void SubmitFrame(void* left, void* right, const SOpenXRQuad* quads, uint32 count) override;
	bool GetEyeRelativePose(int eye, QuatT& pose) const override;
	HmdTrackingState GetAimTrackingState(EHmdController hand) const override { return uint32(hand)<2?m_main.hands[hand].aim:HmdTrackingState(); }
	bool GetHandJoints(EHmdController hand,SOpenXRHandJoint* joints,uint32 count) const override
	{
		if(uint32(hand)>=2||!joints||count<OpenXRHandJointCount||!m_main.hands[hand].handTracked)return false;
		std::copy(m_main.hands[hand].joints.begin(),m_main.hands[hand].joints.end(),joints);return true;
	}

private:
	bool CreateActions();
	bool MakeAction(XrAction& action, const char* name, XrActionType type);
	void BindProfile(const char* profile, const std::initializer_list<std::pair<XrAction, const char*>>& bindings);
	bool CreateSwapchain(Swapchain& swapchain, uint32 width, uint32 height);
	void DestroySwapchain(Swapchain& swapchain);
	bool CopyImage(Swapchain& swapchain, void* source);
	void PollEvents();
	void ReadActions(TrackingSnapshot& snapshot);
	void ReadHandJoints(TrackingSnapshot& snapshot);
	void ResetReferenceSpace();
	void Publish(const TrackingSnapshot& snapshot) { std::lock_guard<std::mutex> guard(m_trackingLock); m_latest = snapshot; }
	void EndFrame(const XrCompositionLayerBaseHeader* const* layers, uint32 count);
	void LogFailure(const char* step, XrResult result) const;

	std::atomic<int> m_refs{1};
	HMODULE m_loader = nullptr;
	Dispatch m_xr;
	XrInstance m_instance = XR_NULL_HANDLE;
	XrSystemId m_system = XR_NULL_SYSTEM_ID;
	XrSession m_session = XR_NULL_HANDLE;
	XrSpace m_space = XR_NULL_HANDLE, m_viewSpace = XR_NULL_HANDLE;
	XrReferenceSpaceType m_spaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
	QuatT m_referenceOrigin = QuatT(IDENTITY);
	XrEnvironmentBlendMode m_blend = XR_ENVIRONMENT_BLEND_MODE_OPAQUE;
	XrSessionState m_state = XR_SESSION_STATE_UNKNOWN;
	bool m_running = false, m_begun = false, m_render = false;
	XrFrameState m_frame = {XR_TYPE_FRAME_STATE};
	std::array<XrView, 2> m_views = {{{XR_TYPE_VIEW}, {XR_TYPE_VIEW}}};
	std::array<Swapchain, 2> m_eyes;
	std::array<Swapchain, 3> m_quads;
	uint32 m_width = 1, m_height = 1, m_maxWidth = 1, m_maxHeight = 1, m_maxLayers = 1;
	int64_t m_format = DXGI_FORMAT_R8G8B8A8_UNORM;
	char m_name[XR_MAX_SYSTEM_NAME_SIZE] = {};
	ComPtr<ID3D11Device> m_device;
	ComPtr<ID3D11DeviceContext> m_context;

	XrActionSet m_actionSet = XR_NULL_HANDLE;
	XrAction m_gripPose = XR_NULL_HANDLE, m_aimPose = XR_NULL_HANDLE, m_trigger = XR_NULL_HANDLE, m_grip = XR_NULL_HANDLE,
	          m_stick = XR_NULL_HANDLE, m_select = XR_NULL_HANDLE, m_menu = XR_NULL_HANDLE, m_haptic = XR_NULL_HANDLE;
	std::array<XrPath, 2> m_hands = {};
	std::array<XrSpace, 2> m_handSpaces = {};
	std::array<XrSpace, 2> m_aimSpaces = {};
	bool m_handTracking = false;
	PFN_xrCreateHandTrackerEXT m_createHandTracker = nullptr;
	PFN_xrDestroyHandTrackerEXT m_destroyHandTracker = nullptr;
	PFN_xrLocateHandJointsEXT m_locateHandJoints = nullptr;
	std::array<XrHandTrackerEXT, 2> m_handTrackers = {};
	std::array<std::atomic<float>, 2> m_hapticAmplitude{}, m_hapticFrequency{};
	mutable std::mutex m_trackingLock;
	TrackingSnapshot m_latest, m_main;
	HmdTrackingState m_identity;
	std::atomic<bool> m_disabled{false}, m_recenter{false};
	uint64 m_lastCameraCleanup=0;
};

void COpenXRDevice::LogFailure(const char* step, XrResult result) const
{
	CryLogAlways("[HMD][OpenXR] %s returned %d", step, int(result));
}

COpenXRDevice::~COpenXRDevice()
{
	ShutdownGraphics();
	if (m_instance && m_xr.DestroyInstance)
		m_xr.DestroyInstance(m_instance);
	if (m_loader)
		FreeLibrary(m_loader);
}

bool COpenXRDevice::Probe()
{
#if defined(CRY_OPENXR_TEST_RUNTIME)
	// Defined only when building the isolated renderer integration test.
	m_loader = LoadLibraryExW(L"CryOpenXRMock.dll", nullptr, LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32);
#else
	m_loader = LoadLibraryExW(L"openxr_loader.dll", nullptr, LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
#endif
	if (!m_loader)
	{
		CryLogAlways("[HMD][OpenXR] Loader unavailable; desktop rendering remains available");
		return false;
	}
	m_xr.GetInstanceProcAddr = reinterpret_cast<PFN_xrGetInstanceProcAddr>(GetProcAddress(m_loader, "xrGetInstanceProcAddr"));
	if (!m_xr.GetInstanceProcAddr ||
	    XR_FAILED(m_xr.GetInstanceProcAddr(XR_NULL_HANDLE, "xrCreateInstance", reinterpret_cast<PFN_xrVoidFunction*>(&m_xr.CreateInstance))) ||
	    XR_FAILED(m_xr.GetInstanceProcAddr(XR_NULL_HANDLE, "xrEnumerateInstanceExtensionProperties", reinterpret_cast<PFN_xrVoidFunction*>(&m_xr.EnumerateInstanceExtensionProperties))))
		return false;
	uint32_t count = 0;
	XrResult result = m_xr.EnumerateInstanceExtensionProperties(nullptr, 0, &count, nullptr);
	if (XR_FAILED(result)) { LogFailure("EnumerateInstanceExtensionProperties", result); return false; }
	std::vector<XrExtensionProperties> extensions(count, {XR_TYPE_EXTENSION_PROPERTIES});
	if (XR_FAILED(m_xr.EnumerateInstanceExtensionProperties(nullptr, count, &count, extensions.data())) ||
	    std::none_of(extensions.begin(), extensions.end(), [](const XrExtensionProperties& e) { return !strcmp(e.extensionName, XR_KHR_D3D11_ENABLE_EXTENSION_NAME); }))
	{
		CryLogAlways("[HMD][OpenXR] Runtime has no D3D11 graphics binding");
		return false;
	}
	m_handTracking=std::any_of(extensions.begin(),extensions.end(),[](const XrExtensionProperties& e){return !strcmp(e.extensionName,XR_EXT_HAND_TRACKING_EXTENSION_NAME);});
	const char* required[] = {XR_KHR_D3D11_ENABLE_EXTENSION_NAME,XR_EXT_HAND_TRACKING_EXTENSION_NAME};
	XrInstanceCreateInfo create = {XR_TYPE_INSTANCE_CREATE_INFO};
	cry_strcpy(create.applicationInfo.applicationName, "CryEngineCE");
	cry_strcpy(create.applicationInfo.engineName, "CRYENGINE");
	create.applicationInfo.apiVersion = XR_MAKE_VERSION(1, 0, 0);
	create.enabledExtensionCount = m_handTracking?2:1;
	create.enabledExtensionNames = required;
	result = m_xr.CreateInstance(&create, &m_instance);
	if (XR_FAILED(result)) { LogFailure("CreateInstance", result); return false; }
	if (!m_xr.LoadInstance(m_instance)) return false;
	XrSystemGetInfo system = {XR_TYPE_SYSTEM_GET_INFO};
	system.formFactor = XR_FORM_FACTOR_HEAD_MOUNTED_DISPLAY;
	result = m_xr.GetSystem(m_instance, &system, &m_system);
	if (XR_FAILED(result)) { LogFailure("GetSystem", result); return false; }
	XrSystemProperties properties = {XR_TYPE_SYSTEM_PROPERTIES};
	XrSystemHandTrackingPropertiesEXT handProperties={XR_TYPE_SYSTEM_HAND_TRACKING_PROPERTIES_EXT};
	if(m_handTracking)properties.next=&handProperties;
	if (XR_FAILED(m_xr.GetSystemProperties(m_instance, m_system, &properties))) return false;
	if(m_handTracking)
	{
		m_handTracking=handProperties.supportsHandTracking&&
			XR_SUCCEEDED(m_xr.GetInstanceProcAddr(m_instance,"xrCreateHandTrackerEXT",reinterpret_cast<PFN_xrVoidFunction*>(&m_createHandTracker)))&&
			XR_SUCCEEDED(m_xr.GetInstanceProcAddr(m_instance,"xrDestroyHandTrackerEXT",reinterpret_cast<PFN_xrVoidFunction*>(&m_destroyHandTracker)))&&
			XR_SUCCEEDED(m_xr.GetInstanceProcAddr(m_instance,"xrLocateHandJointsEXT",reinterpret_cast<PFN_xrVoidFunction*>(&m_locateHandJoints)));
	}
	cry_strcpy(m_name, properties.systemName);
	m_maxLayers = properties.graphicsProperties.maxLayerCount;
	std::array<XrViewConfigurationView, 2> recommended = {{{XR_TYPE_VIEW_CONFIGURATION_VIEW}, {XR_TYPE_VIEW_CONFIGURATION_VIEW}}};
	if (XR_FAILED(m_xr.EnumerateViewConfigurationViews(m_instance, m_system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 2, &count, recommended.data())) || count != 2)
		return false;
	m_width = max(recommended[0].recommendedImageRectWidth, recommended[1].recommendedImageRectWidth);
	m_height = max(recommended[0].recommendedImageRectHeight, recommended[1].recommendedImageRectHeight);
	m_maxWidth = min(recommended[0].maxImageRectWidth, recommended[1].maxImageRectWidth);
	m_maxHeight = min(recommended[0].maxImageRectHeight, recommended[1].maxImageRectHeight);
	if (XR_FAILED(m_xr.EnumerateEnvironmentBlendModes(m_instance, m_system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, 0, &count, nullptr)) || !count)
		return false;
	std::vector<XrEnvironmentBlendMode> modes(count);
	if (XR_FAILED(m_xr.EnumerateEnvironmentBlendModes(m_instance, m_system, XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO, count, &count, modes.data())))
		return false;
	if (std::find(modes.begin(), modes.end(), m_blend) == modes.end()) m_blend = modes.front();
	CryLogAlways("[HMD][OpenXR] %s, %ux%u per eye", m_name, m_width, m_height);
	return m_width && m_height && m_maxLayers;
}

bool COpenXRDevice::MakeAction(XrAction& action, const char* name, XrActionType type)
{
	XrActionCreateInfo create = {XR_TYPE_ACTION_CREATE_INFO};
	cry_strcpy(create.actionName, name);
	cry_strcpy(create.localizedActionName, name);
	create.actionType = type;
	create.countSubactionPaths = 2;
	create.subactionPaths = m_hands.data();
	return XR_SUCCEEDED(m_xr.CreateAction(m_actionSet, &create, &action));
}

void COpenXRDevice::BindProfile(const char* profile, const std::initializer_list<std::pair<XrAction, const char*>>& bindings)
{
	XrPath path = XR_NULL_PATH;
	if (XR_FAILED(m_xr.StringToPath(m_instance, profile, &path))) return;
	std::vector<XrActionSuggestedBinding> suggested;
	for (const auto& pair : bindings)
	{
		XrPath input = XR_NULL_PATH;
		if (XR_FAILED(m_xr.StringToPath(m_instance, pair.second, &input))) return;
		suggested.push_back({pair.first, input});
	}
	XrInteractionProfileSuggestedBinding info = {XR_TYPE_INTERACTION_PROFILE_SUGGESTED_BINDING};
	info.interactionProfile = path;
	info.countSuggestedBindings = uint32(suggested.size());
	info.suggestedBindings = suggested.data();
	// A runtime may support only a subset of standard interaction profiles.
	m_xr.SuggestInteractionProfileBindings(m_instance, &info);
}

bool COpenXRDevice::CreateActions()
{
	if (XR_FAILED(m_xr.StringToPath(m_instance, "/user/hand/left", &m_hands[0])) ||
	    XR_FAILED(m_xr.StringToPath(m_instance, "/user/hand/right", &m_hands[1]))) return false;
	XrActionSetCreateInfo create = {XR_TYPE_ACTION_SET_CREATE_INFO};
	cry_strcpy(create.actionSetName, "cryengine_input");
	cry_strcpy(create.localizedActionSetName, "CryEngine input");
	if (XR_FAILED(m_xr.CreateActionSet(m_instance, &create, &m_actionSet)) ||
	    !MakeAction(m_gripPose, "grip_pose", XR_ACTION_TYPE_POSE_INPUT) ||
	    !MakeAction(m_aimPose, "aim_pose", XR_ACTION_TYPE_POSE_INPUT) ||
	    !MakeAction(m_trigger, "trigger", XR_ACTION_TYPE_FLOAT_INPUT) ||
	    !MakeAction(m_grip, "grip", XR_ACTION_TYPE_FLOAT_INPUT) ||
	    !MakeAction(m_stick, "thumbstick", XR_ACTION_TYPE_VECTOR2F_INPUT) ||
	    !MakeAction(m_select, "select", XR_ACTION_TYPE_BOOLEAN_INPUT) ||
	    !MakeAction(m_menu, "menu", XR_ACTION_TYPE_BOOLEAN_INPUT) ||
	    !MakeAction(m_haptic, "haptic", XR_ACTION_TYPE_VIBRATION_OUTPUT)) return false;
	BindProfile("/interaction_profiles/khr/simple_controller", {
		{m_gripPose,"/user/hand/left/input/grip/pose"},{m_gripPose,"/user/hand/right/input/grip/pose"},
		{m_aimPose,"/user/hand/left/input/aim/pose"},{m_aimPose,"/user/hand/right/input/aim/pose"},
		{m_select,"/user/hand/left/input/select/click"},{m_select,"/user/hand/right/input/select/click"},
		{m_menu,"/user/hand/left/input/menu/click"},{m_menu,"/user/hand/right/input/menu/click"},
		{m_haptic,"/user/hand/left/output/haptic"},{m_haptic,"/user/hand/right/output/haptic"}});
	BindProfile("/interaction_profiles/oculus/touch_controller", {
		{m_gripPose,"/user/hand/left/input/grip/pose"},{m_gripPose,"/user/hand/right/input/grip/pose"},
		{m_aimPose,"/user/hand/left/input/aim/pose"},{m_aimPose,"/user/hand/right/input/aim/pose"},
		{m_trigger,"/user/hand/left/input/trigger/value"},{m_trigger,"/user/hand/right/input/trigger/value"},
		{m_grip,"/user/hand/left/input/squeeze/value"},{m_grip,"/user/hand/right/input/squeeze/value"},
		{m_stick,"/user/hand/left/input/thumbstick"},{m_stick,"/user/hand/right/input/thumbstick"},
		{m_select,"/user/hand/left/input/x/click"},{m_select,"/user/hand/right/input/a/click"},
		{m_menu,"/user/hand/left/input/menu/click"},{m_haptic,"/user/hand/left/output/haptic"},{m_haptic,"/user/hand/right/output/haptic"}});
	BindProfile("/interaction_profiles/valve/index_controller", {
		{m_gripPose,"/user/hand/left/input/grip/pose"},{m_gripPose,"/user/hand/right/input/grip/pose"},
		{m_aimPose,"/user/hand/left/input/aim/pose"},{m_aimPose,"/user/hand/right/input/aim/pose"},
		{m_trigger,"/user/hand/left/input/trigger/value"},{m_trigger,"/user/hand/right/input/trigger/value"},
		{m_grip,"/user/hand/left/input/squeeze/value"},{m_grip,"/user/hand/right/input/squeeze/value"},
		{m_stick,"/user/hand/left/input/thumbstick"},{m_stick,"/user/hand/right/input/thumbstick"},
		{m_select,"/user/hand/left/input/a/click"},{m_select,"/user/hand/right/input/a/click"},
		{m_menu,"/user/hand/left/input/b/click"},{m_menu,"/user/hand/right/input/b/click"},
		{m_haptic,"/user/hand/left/output/haptic"},{m_haptic,"/user/hand/right/output/haptic"}});
	BindProfile("/interaction_profiles/microsoft/motion_controller", {
		{m_gripPose,"/user/hand/left/input/grip/pose"},{m_gripPose,"/user/hand/right/input/grip/pose"},
		{m_aimPose,"/user/hand/left/input/aim/pose"},{m_aimPose,"/user/hand/right/input/aim/pose"},
		{m_trigger,"/user/hand/left/input/trigger/value"},{m_trigger,"/user/hand/right/input/trigger/value"},
		{m_stick,"/user/hand/left/input/thumbstick"},{m_stick,"/user/hand/right/input/thumbstick"},
		{m_select,"/user/hand/left/input/trigger/click"},{m_select,"/user/hand/right/input/trigger/click"},
		{m_menu,"/user/hand/left/input/menu/click"},{m_menu,"/user/hand/right/input/menu/click"},
		{m_haptic,"/user/hand/left/output/haptic"},{m_haptic,"/user/hand/right/output/haptic"}});
	XrSessionActionSetsAttachInfo attach = {XR_TYPE_SESSION_ACTION_SETS_ATTACH_INFO};
	attach.countActionSets = 1;
	attach.actionSets = &m_actionSet;
	if (XR_FAILED(m_xr.AttachSessionActionSets(m_session, &attach))) return false;
	for (uint32 i = 0; i < 2; ++i)
	{
		XrActionSpaceCreateInfo space = {XR_TYPE_ACTION_SPACE_CREATE_INFO};
		space.action = m_gripPose;
		space.subactionPath = m_hands[i];
		space.poseInActionSpace.orientation.w = 1.f;
		if (XR_FAILED(m_xr.CreateActionSpace(m_session, &space, &m_handSpaces[i]))) return false;
		space.action=m_aimPose;
		if (XR_FAILED(m_xr.CreateActionSpace(m_session,&space,&m_aimSpaces[i])))return false;
	}
	return true;
}

bool COpenXRDevice::CreateSwapchain(Swapchain& chain, uint32 width, uint32 height)
{
	XrSwapchainCreateInfo create = {XR_TYPE_SWAPCHAIN_CREATE_INFO};
	create.usageFlags = XR_SWAPCHAIN_USAGE_COLOR_ATTACHMENT_BIT | XR_SWAPCHAIN_USAGE_TRANSFER_DST_BIT;
	create.format = m_format;
	create.sampleCount = create.faceCount = create.arraySize = create.mipCount = 1;
	create.width = width;
	create.height = height;
	if (XR_FAILED(m_xr.CreateSwapchain(m_session, &create, &chain.handle))) return false;
	uint32_t count = 0;
	if (XR_FAILED(m_xr.EnumerateSwapchainImages(chain.handle, 0, &count, nullptr)) || !count) return false;
	chain.images.resize(count, {XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR});
	if (XR_FAILED(m_xr.EnumerateSwapchainImages(chain.handle, count, &count, reinterpret_cast<XrSwapchainImageBaseHeader*>(chain.images.data())))) return false;
	chain.width = width;
	chain.height = height;
	return true;
}

void COpenXRDevice::DestroySwapchain(Swapchain& chain)
{
	if (chain.handle) m_xr.DestroySwapchain(chain.handle);
	chain = {};
}

bool COpenXRDevice::InitializeD3D11(void* device, uint32 width, uint32 height)
{
	ShutdownGraphics();
	if (!device || !width || !height || width > m_maxWidth || height > m_maxHeight) return false;
	m_device = static_cast<ID3D11Device*>(device);
	XrGraphicsRequirementsD3D11KHR requirements = {XR_TYPE_GRAPHICS_REQUIREMENTS_D3D11_KHR};
	ComPtr<IDXGIDevice> dxgi;
	ComPtr<IDXGIAdapter> adapter;
	DXGI_ADAPTER_DESC description = {};
	if (XR_FAILED(m_xr.GetD3D11GraphicsRequirementsKHR(m_instance, m_system, &requirements)) ||
	    FAILED(m_device.As(&dxgi)) || FAILED(dxgi->GetAdapter(&adapter)) || FAILED(adapter->GetDesc(&description)) ||
	    memcmp(&description.AdapterLuid, &requirements.adapterLuid, sizeof(LUID)) != 0 || m_device->GetFeatureLevel() < requirements.minFeatureLevel)
	{
		CryLogAlways("[HMD][OpenXR] D3D11 device does not satisfy the runtime's adapter or feature-level requirements");
		ShutdownGraphics();
		return false;
	}
	m_device->GetImmediateContext(&m_context);
	XrGraphicsBindingD3D11KHR binding = {XR_TYPE_GRAPHICS_BINDING_D3D11_KHR};
	binding.device = m_device.Get();
	XrSessionCreateInfo info = {XR_TYPE_SESSION_CREATE_INFO};
	info.next = &binding;
	info.systemId = m_system;
	XrResult result = m_xr.CreateSession(m_instance, &info, &m_session);
	if (XR_FAILED(result)) { LogFailure("CreateSession", result); ShutdownGraphics(); return false; }
	uint32_t count = 0;
	if (XR_FAILED(m_xr.EnumerateSwapchainFormats(m_session, 0, &count, nullptr))) { ShutdownGraphics(); return false; }
	std::vector<int64_t> formats(count);
	if (XR_FAILED(m_xr.EnumerateSwapchainFormats(m_session, count, &count, formats.data()))) { ShutdownGraphics(); return false; }
	m_format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	if (std::find(formats.begin(), formats.end(), m_format) == formats.end()) m_format = DXGI_FORMAT_R8G8B8A8_UNORM;
	if (std::find(formats.begin(), formats.end(), m_format) == formats.end()) { ShutdownGraphics(); return false; }
	for (auto& eye : m_eyes)
		if (!CreateSwapchain(eye, width, height)) { ShutdownGraphics(); return false; }
	XrReferenceSpaceCreateInfo space = {XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
	space.poseInReferenceSpace.orientation.w = 1.f;
	auto* origin = gEnv->pConsole->GetCVar("hmd_tracking_origin");
	const bool seated=origin&&origin->GetIVal()==int(EHmdTrackingOrigin::Seated);
	m_spaceType = seated ? XR_REFERENCE_SPACE_TYPE_LOCAL : XR_REFERENCE_SPACE_TYPE_STAGE;
	space.referenceSpaceType = m_spaceType;
	if (XR_FAILED(m_xr.CreateReferenceSpace(m_session, &space, &m_space)))
	{
		space.referenceSpaceType = m_spaceType = XR_REFERENCE_SPACE_TYPE_LOCAL;
		if (XR_FAILED(m_xr.CreateReferenceSpace(m_session, &space, &m_space))) { ShutdownGraphics(); return false; }
	}
	space.referenceSpaceType = XR_REFERENCE_SPACE_TYPE_VIEW;
	if (XR_FAILED(m_xr.CreateReferenceSpace(m_session, &space, &m_viewSpace)) || !CreateActions())
	{
		ShutdownGraphics();
		return false;
	}
	if(m_handTracking)
	{
		for(uint32 i=0;i<2;++i)
		{
			XrHandTrackerCreateInfoEXT tracker={XR_TYPE_HAND_TRACKER_CREATE_INFO_EXT};
			tracker.hand=i?XR_HAND_RIGHT_EXT:XR_HAND_LEFT_EXT;tracker.handJointSet=XR_HAND_JOINT_SET_DEFAULT_EXT;
			m_createHandTracker(m_session,&tracker,&m_handTrackers[i]);
		}
		CryLogAlways("[HMD][OpenXR] Hand tracking available left=%d right=%d",m_handTrackers[0]!=XR_NULL_HANDLE,m_handTrackers[1]!=XR_NULL_HANDLE);
	}
	m_referenceOrigin.SetIdentity();
	m_recenter=seated;
	CryLogAlways("[HMD][OpenXR] D3D11 session initialized, %ux%u", width, height);
	return true;
}

void COpenXRDevice::ShutdownGraphics()
{
	if (m_begun) EndFrame(nullptr, 0);
	if (m_session)
	{
		for (auto& chain : m_eyes) DestroySwapchain(chain);
		for (auto& chain : m_quads) DestroySwapchain(chain);
		for (auto& hand : m_handSpaces) { if (hand) m_xr.DestroySpace(hand); hand = XR_NULL_HANDLE; }
		for (auto& aim:m_aimSpaces){if(aim)m_xr.DestroySpace(aim);aim=XR_NULL_HANDLE;}
		for (auto& tracker:m_handTrackers){if(tracker)m_destroyHandTracker(tracker);tracker=XR_NULL_HANDLE;}
		if (m_viewSpace) m_xr.DestroySpace(m_viewSpace);
		if (m_space) m_xr.DestroySpace(m_space);
		m_xr.DestroySession(m_session);
	}
	m_session = XR_NULL_HANDLE;
	m_space = m_viewSpace = XR_NULL_HANDLE;
	for (XrAction* action : {&m_gripPose, &m_aimPose, &m_trigger, &m_grip, &m_stick, &m_select, &m_menu, &m_haptic})
	{
		if (*action) m_xr.DestroyAction(*action);
		*action = XR_NULL_HANDLE;
	}
	if (m_actionSet) m_xr.DestroyActionSet(m_actionSet);
	m_actionSet = XR_NULL_HANDLE;
	m_running = m_begun = m_render = false;
	m_state = XR_SESSION_STATE_UNKNOWN;
	m_context.Reset(); m_device.Reset();
	Publish(TrackingSnapshot());
}

void COpenXRDevice::PollEvents()
{
	XrEventDataBuffer event = {XR_TYPE_EVENT_DATA_BUFFER};
	while (m_xr.PollEvent(m_instance, &event) == XR_SUCCESS)
	{
		if (event.type == XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED)
		{
			const auto& state = *reinterpret_cast<XrEventDataSessionStateChanged*>(&event);
			if (state.session == m_session)
			{
				m_state = state.state;
				if (m_state == XR_SESSION_STATE_READY && !m_running)
				{
					XrSessionBeginInfo begin = {XR_TYPE_SESSION_BEGIN_INFO};
					begin.primaryViewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
					m_running = XR_SUCCEEDED(m_xr.BeginSession(m_session, &begin));
				}
				else if (m_state == XR_SESSION_STATE_STOPPING && m_running)
				{
					if (m_begun) EndFrame(nullptr, 0);
					m_xr.EndSession(m_session);
					m_running = false;
				}
				else if (m_state == XR_SESSION_STATE_EXITING || m_state == XR_SESSION_STATE_LOSS_PENDING)
					m_running = false;
			}
		}
		else if (event.type == XR_TYPE_EVENT_DATA_INSTANCE_LOSS_PENDING) m_running = false;
		event = {XR_TYPE_EVENT_DATA_BUFFER};
	}
}

void COpenXRDevice::ResetReferenceSpace()
{
	XrSpaceLocation head = {XR_TYPE_SPACE_LOCATION};
	if (XR_FAILED(m_xr.LocateSpace(m_viewSpace, m_space, m_frame.predictedDisplayTime, &head)) ||
	    !(head.locationFlags & XR_SPACE_LOCATION_POSITION_VALID_BIT)) return;
	const QuatT pose = ToCry(head.pose);
	const Vec3 forward = pose.q * Vec3(0, 1, 0);
	QuatT local(Quat::CreateRotationZ(atan2f(-forward.x, forward.y)), pose.t);
	if (m_spaceType == XR_REFERENCE_SPACE_TYPE_STAGE) local.t.z = 0.f;
	XrReferenceSpaceCreateInfo create = {XR_TYPE_REFERENCE_SPACE_CREATE_INFO};
	create.referenceSpaceType = m_spaceType;
	const QuatT next = m_referenceOrigin * local;
	create.poseInReferenceSpace = ToXr(next);
	XrSpace space = XR_NULL_HANDLE;
	if (XR_SUCCEEDED(m_xr.CreateReferenceSpace(m_session, &create, &space)))
	{
		m_xr.DestroySpace(m_space);
		m_space = space;
		m_referenceOrigin = next;
	}
}

void COpenXRDevice::ReadActions(TrackingSnapshot& snapshot)
{
	XrActiveActionSet active = {m_actionSet, XR_NULL_PATH};
	XrActionsSyncInfo sync = {XR_TYPE_ACTIONS_SYNC_INFO};
	sync.countActiveActionSets = 1; sync.activeActionSets = &active;
	if (m_xr.SyncActions(m_session, &sync) != XR_SUCCESS) return;
	for (uint32 i = 0; i < 2; ++i)
	{
		auto& hand = snapshot.hands[i];
		XrActionStateGetInfo get = {XR_TYPE_ACTION_STATE_GET_INFO};
		get.subactionPath = m_hands[i];
		get.action = m_gripPose;
		XrActionStatePose pose = {XR_TYPE_ACTION_STATE_POSE};
		if (XR_SUCCEEDED(m_xr.GetActionStatePose(m_session, &get, &pose)) && pose.isActive)
		{
			XrSpaceLocation location = {XR_TYPE_SPACE_LOCATION};
			if (XR_SUCCEEDED(m_xr.LocateSpace(m_handSpaces[i], m_space, m_frame.predictedDisplayTime, &location)))
			{
				hand.native = Tracking(location, false);
				hand.local = Tracking(location, true);
			}
		}
		get.action=m_aimPose;pose={XR_TYPE_ACTION_STATE_POSE};
		if(XR_SUCCEEDED(m_xr.GetActionStatePose(m_session,&get,&pose))&&pose.isActive)
		{
			XrSpaceLocation location={XR_TYPE_SPACE_LOCATION};
			if(XR_SUCCEEDED(m_xr.LocateSpace(m_aimSpaces[i],m_space,m_frame.predictedDisplayTime,&location)))hand.aim=Tracking(location,true);
		}
		auto analog = [&](XrAction action) {
			get.action = action; XrActionStateFloat value = {XR_TYPE_ACTION_STATE_FLOAT};
			return XR_SUCCEEDED(m_xr.GetActionStateFloat(m_session, &get, &value)) && value.isActive ? value.currentState : 0.f;
		};
		auto button = [&](XrAction action) {
			get.action = action; XrActionStateBoolean value = {XR_TYPE_ACTION_STATE_BOOLEAN};
			return XR_SUCCEEDED(m_xr.GetActionStateBoolean(m_session, &get, &value)) && value.isActive && value.currentState;
		};
		hand.select = button(m_select); hand.menu = button(m_menu);
		hand.trigger = max(analog(m_trigger), hand.select ? 1.f : 0.f); hand.grip = analog(m_grip);
		get.action = m_stick; XrActionStateVector2f stick = {XR_TYPE_ACTION_STATE_VECTOR2F};
		if (XR_SUCCEEDED(m_xr.GetActionStateVector2f(m_session, &get, &stick)) && stick.isActive)
			hand.stick = Vec2(stick.currentState.x, stick.currentState.y);
		const float amplitude = m_hapticAmplitude[i].exchange(0.f);
		if (amplitude > 0.f && m_state == XR_SESSION_STATE_FOCUSED)
		{
			XrHapticActionInfo action = {XR_TYPE_HAPTIC_ACTION_INFO}; action.action = m_haptic; action.subactionPath = m_hands[i];
			XrHapticVibration vibration = {XR_TYPE_HAPTIC_VIBRATION}; vibration.amplitude = amplitude;
			vibration.frequency = m_hapticFrequency[i].load(); vibration.duration = 40000000;
			m_xr.ApplyHapticFeedback(m_session, &action, reinterpret_cast<XrHapticBaseHeader*>(&vibration));
		}
	}
}

void COpenXRDevice::ReadHandJoints(TrackingSnapshot& snapshot)
{
	static_assert(OpenXRHandJointCount==XR_HAND_JOINT_COUNT_EXT,"OpenXR hand joint layout");
	for(uint32 i=0;i<2;++i)
	{
		if(!m_handTrackers[i])continue;
		XrHandJointsLocateInfoEXT locate={XR_TYPE_HAND_JOINTS_LOCATE_INFO_EXT};
		locate.baseSpace=m_space;locate.time=m_frame.predictedDisplayTime;
		std::array<XrHandJointLocationEXT,XR_HAND_JOINT_COUNT_EXT> values={};
		XrHandJointLocationsEXT result={XR_TYPE_HAND_JOINT_LOCATIONS_EXT};
		result.jointCount=uint32(values.size());result.jointLocations=values.data();
		if(XR_FAILED(m_locateHandJoints(m_handTrackers[i],&locate,&result))||!result.isActive)continue;
		auto& hand=snapshot.hands[i];hand.handTracked=true;
		for(uint32 j=0;j<values.size();++j)
		{
			const auto& from=values[j];auto& to=hand.joints[j];
			if((from.locationFlags&(XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))!=(XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT))continue;
			to.pose=ToCry(from.pose);to.radius=from.radius;
			to.statusFlags=eHmdStatus_OrientationTracked|eHmdStatus_PositionTracked;
		}
	}
}

void COpenXRDevice::BeginFrame(uint64)
{
	if (!m_session) return;
	if (m_begun) EndFrame(nullptr, 0);
	PollEvents();
	if (!m_running) { Publish(TrackingSnapshot()); return; }
	XrFrameWaitInfo wait = {XR_TYPE_FRAME_WAIT_INFO};
	m_frame = {XR_TYPE_FRAME_STATE};
	if (XR_FAILED(m_xr.WaitFrame(m_session, &wait, &m_frame))) return;
	XrFrameBeginInfo begin = {XR_TYPE_FRAME_BEGIN_INFO};
	if (XR_FAILED(m_xr.BeginFrame(m_session, &begin))) return;
	m_begun = true; m_render = false;
	if (m_recenter.exchange(false)) ResetReferenceSpace();
	TrackingSnapshot snapshot;
	XrSpaceLocation head = {XR_TYPE_SPACE_LOCATION};
	if (XR_SUCCEEDED(m_xr.LocateSpace(m_viewSpace, m_space, m_frame.predictedDisplayTime, &head)))
	{
		snapshot.local = Tracking(head, true);
		snapshot.native = Tracking(head, false);
	}
	XrViewLocateInfo locate = {XR_TYPE_VIEW_LOCATE_INFO};
	locate.viewConfigurationType = XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;
	locate.displayTime = m_frame.predictedDisplayTime;
	locate.space = m_space;
	XrViewState state = {XR_TYPE_VIEW_STATE}; uint32_t count = 0;
	if (XR_SUCCEEDED(m_xr.LocateViews(m_session, &locate, &state, 2, &count, m_views.data())) && count == 2 &&
	    (state.viewStateFlags & (XR_VIEW_STATE_ORIENTATION_VALID_BIT | XR_VIEW_STATE_POSITION_VALID_BIT)) == (XR_VIEW_STATE_ORIENTATION_VALID_BIT | XR_VIEW_STATE_POSITION_VALID_BIT))
	{
		QuatT h;
		if (snapshot.local.CheckStatusFlags(eHmdStatus_OrientationTracked | eHmdStatus_PositionTracked))
			h = QuatT(snapshot.local.pose.orientation, snapshot.local.pose.position);
		else
		{
			const QuatT a=ToCry(m_views[0].pose),b=ToCry(m_views[1].pose);
			h=QuatT(Quat::CreateNlerp(a.q,b.q,.5f),(a.t+b.t)*.5f);
			snapshot.local.pose.orientation=h.q;snapshot.local.pose.position=h.t;
			snapshot.local.statusFlags=eHmdStatus_HmdConnected|eHmdStatus_OrientationTracked|eHmdStatus_PositionTracked;
		}
		for (uint32 i = 0; i < 2; ++i)
		{
			snapshot.fov[i] = m_views[i].fov;
			snapshot.eyes[i] = h.GetInverted() * ToCry(m_views[i].pose);
		}
		snapshot.validEyes = true;
		m_render = m_frame.shouldRender != 0;
	}
	XrExtent2Df bounds = {};
	if (m_xr.GetReferenceSpaceBoundsRect(m_session, m_spaceType, &bounds) == XR_SUCCESS)
		snapshot.bounds = Vec2(bounds.width, bounds.height);
	ReadActions(snapshot);
	ReadHandJoints(snapshot);
	Publish(snapshot);
}

bool COpenXRDevice::CopyImage(Swapchain& chain, void* source)
{
	if (!chain.handle || !source) return false;
	D3D11_TEXTURE2D_DESC desc = {};
	auto* texture = static_cast<ID3D11Texture2D*>(source); texture->GetDesc(&desc);
	if (desc.Width != chain.width || desc.Height != chain.height) return false;
	XrSwapchainImageAcquireInfo acquire = {XR_TYPE_SWAPCHAIN_IMAGE_ACQUIRE_INFO}; uint32_t index = 0;
	if (XR_FAILED(m_xr.AcquireSwapchainImage(chain.handle, &acquire, &index))) return false;
	XrSwapchainImageWaitInfo wait = {XR_TYPE_SWAPCHAIN_IMAGE_WAIT_INFO}; wait.timeout = XR_INFINITE_DURATION;
	if (m_xr.WaitSwapchainImage(chain.handle, &wait)!=XR_SUCCESS) return false;
	const bool valid = index < chain.images.size() && chain.images[index].texture;
	if (valid)
	{
		m_context->CopyResource(chain.images[index].texture, texture);
		m_context->Flush();
	}
	XrSwapchainImageReleaseInfo release = {XR_TYPE_SWAPCHAIN_IMAGE_RELEASE_INFO};
	return XR_SUCCEEDED(m_xr.ReleaseSwapchainImage(chain.handle, &release)) && valid;
}

void COpenXRDevice::EndFrame(const XrCompositionLayerBaseHeader* const* layers, uint32 count)
{
	XrFrameEndInfo end = {XR_TYPE_FRAME_END_INFO};
	end.displayTime = m_frame.predictedDisplayTime; end.environmentBlendMode = m_blend;
	end.layerCount = count; end.layers = layers;
	const XrResult result = m_xr.EndFrame(m_session, &end);
	if (XR_FAILED(result)) LogFailure("EndFrame", result);
	m_begun = m_render = false;
}

void COpenXRDevice::SubmitFrame(void* left, void* right, const SOpenXRQuad* quads, uint32 count)
{
	if (!m_begun) return;
	if (!m_render || !CopyImage(m_eyes[0], left) || !CopyImage(m_eyes[1], right)) { EndFrame(nullptr, 0); return; }
	std::array<XrCompositionLayerProjectionView, 2> views = {{{XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}, {XR_TYPE_COMPOSITION_LAYER_PROJECTION_VIEW}}};
	for (uint32 i = 0; i < 2; ++i)
	{
		views[i].pose = m_views[i].pose; views[i].fov = m_views[i].fov;
		views[i].subImage.swapchain = m_eyes[i].handle;
		views[i].subImage.imageRect.extent = {int32(m_eyes[i].width), int32(m_eyes[i].height)};
	}
	XrCompositionLayerProjection projection = {XR_TYPE_COMPOSITION_LAYER_PROJECTION};
	projection.space = m_space; projection.viewCount = 2; projection.views = views.data();
	std::array<const XrCompositionLayerBaseHeader*, 4> layers = {{reinterpret_cast<XrCompositionLayerBaseHeader*>(&projection)}};
	std::array<XrCompositionLayerQuad, 3> overlays = {};
	uint32 layerCount = 1;
	for (uint32 i = 0; i < count && layerCount < min(uint32(layers.size()), m_maxLayers); ++i)
	{
		const auto& source = quads[i];
		if (!source.texture || source.id >= m_quads.size()) continue;
		auto& chain = m_quads[source.id];
		D3D11_TEXTURE2D_DESC desc = {}; static_cast<ID3D11Texture2D*>(source.texture)->GetDesc(&desc);
		if (chain.handle && (chain.width != desc.Width || chain.height != desc.Height)) DestroySwapchain(chain);
		if (!chain.handle && !CreateSwapchain(chain, desc.Width, desc.Height)) { DestroySwapchain(chain); continue; }
		if (!CopyImage(chain, source.texture)) continue;
		auto& quad = overlays[layerCount - 1]; quad.type = XR_TYPE_COMPOSITION_LAYER_QUAD;
		quad.layerFlags = XR_COMPOSITION_LAYER_BLEND_TEXTURE_SOURCE_ALPHA_BIT;
		quad.space = source.headLocked ? m_viewSpace : m_space;
		quad.eyeVisibility = XR_EYE_VISIBILITY_BOTH;
		quad.subImage.swapchain = chain.handle;
		quad.subImage.imageRect.extent = {int32(chain.width), int32(chain.height)};
		quad.pose = ToXr(QuatT(source.pose.q, source.pose.t));
		quad.size = {max(.001f, source.pose.s), max(.001f, source.pose.s * float(chain.height) / float(chain.width))};
		layers[layerCount++] = reinterpret_cast<XrCompositionLayerBaseHeader*>(&quad);
	}
	EndFrame(layers.data(), layerCount);
}

void COpenXRDevice::GetDeviceInfo(HmdDeviceInfo& info) const
{
	info.productName = m_name; info.manufacturer = "OpenXR";
	info.screenWidth = m_width * 2; info.screenHeight = m_height;
	float aspect; GetCameraSetupInfo(info.fovV, aspect); info.fovH = 2.f * atanf(tanf(info.fovV * .5f) * aspect);
}

void COpenXRDevice::GetCameraSetupInfo(float& fov, float& aspect) const
{
	std::lock_guard<std::mutex> guard(m_trackingLock);
	const auto& eye = m_latest.fov[0];
	fov = eye.angleUp - eye.angleDown;
	aspect = float(m_width) / float(m_height);
}

HMDCameraSetup COpenXRDevice::GetHMDCameraSetup(int eye, float aspect, float nearPlane) const
{
	std::lock_guard<std::mutex> guard(m_trackingLock);
	const auto& v = m_latest.fov[eye == 1 ? 1 : 0];
	auto setup = HMDCameraSetup::fromAsymmetricFrustum(tanf(v.angleRight), tanf(v.angleUp), -tanf(v.angleLeft), -tanf(v.angleDown), aspect, nearPlane);
	setup.ipd = (m_latest.eyes[0].t - m_latest.eyes[1].t).GetLength();
	return setup;
}

bool COpenXRDevice::GetEyeRelativePose(int eye, QuatT& pose) const
{
	std::lock_guard<std::mutex> guard(m_trackingLock);
	if (eye < 0 || eye > 1) return false;
	pose = m_latest.eyes[eye];
	return m_latest.validEyes;
}

stl::optional<Matrix34> COpenXRDevice::RequestAsyncCameraUpdate(uint64_t, const Quat& origin, const Vec3& position)
{
	std::lock_guard<std::mutex> guard(m_trackingLock);
	if (m_disabled || !m_latest.local.CheckStatusFlags(eHmdStatus_OrientationTracked)) return stl::nullopt;
	Matrix34 result(origin * m_latest.local.pose.orientation);
	result.SetTranslation(position + origin * m_latest.local.pose.position);
	return result;
}

Quad COpenXRDevice::GetPlayArea() const
{
	const Vec2 half = m_main.bounds * .5f;
	return Quad(Vec3(-half.x,-half.y,0),Vec3(half.x,-half.y,0),Vec3(half.x,half.y,0),Vec3(-half.x,half.y,0));
}

bool COpenXRDevice::IsButtonPressed(EHmdController id, EKeyId key) const
{
	if (uint32(id) >= 2) return false;
	const auto& hand = m_main.hands[id];
	switch (key)
	{
	case eKI_Motion_OpenVR_ApplicationMenu: return hand.menu;
	case eKI_Motion_OpenVR_Grip: return hand.grip > .5f;
	case eKI_Motion_OpenVR_TriggerBtn: return hand.trigger > .5f;
	case eKI_Motion_OpenVR_TouchPadBtn: return hand.select;
	default: return false;
	}
}

float COpenXRDevice::GetTriggerValue(EHmdController id, EKeyId key) const
{
	if (uint32(id) >= 2) return 0.f;
	const auto& hand = m_main.hands[id];
	return key == eKI_Motion_OpenVR_Grip || key == eKI_Motion_OculusTouch_L2 || key == eKI_Motion_OculusTouch_R2 ? hand.grip : hand.trigger;
}

void COpenXRDevice::ApplyForceFeedback(EHmdController id, float frequency, float amplitude)
{
	if (uint32(id) >= 2 || !NumberValid(frequency) || !NumberValid(amplitude)) return;
	m_hapticFrequency[id] = max(0.f, frequency); m_hapticAmplitude[id] = clamp_tpl(amplitude, 0.f, 1.f);
}

void COpenXRDevice::UpdateTrackingState(EVRComponent, uint64_t frameId)
{
	// The base class stores late camera inputs on the main thread. Retire
	// inputs older than the renderer's in-flight window on that same thread.
	const uint64 oldest=frameId>4?frameId-4:0;
	if(oldest>m_lastCameraCleanup)
	{
		const uint64 first=max(m_lastCameraCleanup+1,oldest>128?oldest-128:0);
		for(uint64 frame=first;frame<=oldest;++frame)OnEndFrame(frame);
		m_lastCameraCleanup=oldest;
	}
	TrackingSnapshot next;
	{
		std::lock_guard<std::mutex> guard(m_trackingLock); next = m_latest;
	}
	if (gEnv->pInput)
	{
		for (uint32 i = 0; i < 2; ++i)
		{
			const auto& before = m_main.hands[i]; const auto& after = next.hands[i];
			auto post = [i](EKeyId key, const char* name, float a, float b, bool analog) {
				if (fabsf(a-b) < .0001f) return;
				SInputEvent event; event.deviceType = eIDT_MotionController; event.deviceIndex = uint8(i);
				event.keyId = key; event.keyName = TKeyName(name); event.value = b;
				event.state = analog ? eIS_Changed : (b > .5f ? eIS_Pressed : eIS_Released);
				gEnv->pInput->PostInputEvent(event);
			};
			post(eKI_Motion_OpenVR_Trigger, "openxr_trigger", before.trigger, after.trigger, true);
			post(eKI_Motion_OpenVR_Grip, "openxr_grip", before.grip > .5f, after.grip > .5f, false);
			post(eKI_Motion_OpenVR_TriggerBtn, "openxr_trigger_click", before.trigger > .5f, after.trigger > .5f, false);
			post(eKI_Motion_OpenVR_ApplicationMenu, "openxr_menu", before.menu, after.menu, false);
			post(eKI_Motion_OpenVR_TouchPadBtn, "openxr_select", before.select, after.select, false);
			post(eKI_Motion_OpenVR_TouchPad_X, "openxr_thumbstick_x", before.stick.x, after.stick.x, true);
			post(eKI_Motion_OpenVR_TouchPad_Y, "openxr_thumbstick_y", before.stick.y, after.stick.y, true);
		}
	}
	m_main = next;
}
} // namespace

IOpenXRDevice* CreateOpenXRDevice()
{
	auto* device = new COpenXRDevice;
	if (device->Probe()) return device;
	device->Release();
	return nullptr;
}
} // namespace CryVR
