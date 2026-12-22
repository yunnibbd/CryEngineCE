// A local test-only OpenXR runtime. The real Khronos loader discovers it via
// a process-local XR_RUNTIME_JSON; it never changes system runtime registration.
#define NOMINMAX
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <wrl/client.h>
#define XR_USE_PLATFORM_WIN32
#define XR_USE_GRAPHICS_API_D3D11
#define XR_NO_PROTOTYPES
#include <openxr/openxr.h>
#include <openxr/openxr_platform.h>
#include <openxr/openxr_loader_negotiation.h>
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdarg>
#include <cstring>
#include <map>
#include <string>
#include <vector>

using Microsoft::WRL::ComPtr;
struct XrInstance_T {};
struct XrSession_T
{
    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    bool running=false,waited=false,begun=false;
    uint32_t frames=0;
    int event=0;
};
struct XrSpace_T { XrReferenceSpaceType type; XrPosef offset; XrPath hand=0; };
struct XrActionSet_T {};
struct XrAction_T { XrActionType type; std::string name; };
struct XrHandTrackerEXT_T { XrHandEXT hand; };
struct XrSwapchain_T
{
    std::array<ComPtr<ID3D11Texture2D>,2> images;
    uint32_t next=0,active=0,released=0;
    bool acquired=false,waited=false,hasImage=false;
};

namespace
{
XrSession session=nullptr;
bool requirements=false;
std::map<std::string,XrPath> paths;

bool interactive() {return GetEnvironmentVariableA("CRY_OPENXR_TEST_INTERACTION",nullptr,0)>0;}
bool grip(XrPath hand)
{
    if(!session || !interactive())return false;
    const unsigned phase=session->frames%96;
    return hand==paths["/user/hand/left"]?phase>=16&&phase<45:phase>=32&&phase<61;
}

void log(const char* format,...)
{
    char path[4096];
    const DWORD length=GetEnvironmentVariableA("CRY_OPENXR_MOCK_LOG",path,DWORD(sizeof(path)));
    if (!length || length>=sizeof(path))return;
    FILE* file=nullptr;
    if (fopen_s(&file,path,"a"))return;
    va_list args;va_start(args,format);vfprintf(file,format,args);va_end(args);
    fputc('\n',file);fclose(file);
}
template<class T> XrResult enumerate(uint32_t capacity,uint32_t* count,T* output,const std::vector<T>& values)
{
    *count=uint32_t(values.size());
    if(!capacity)return XR_SUCCESS;
    if(capacity<values.size())return XR_ERROR_SIZE_INSUFFICIENT;
    std::copy(values.begin(),values.end(),output);return XR_SUCCESS;
}
XrPosef pose(float x=0,float y=0,float z=0) { return {{0,0,0,1},{x,y,z}}; }

XrResult XRAPI_CALL EnumerateInstanceExtensionProperties(const char*,uint32_t capacity,uint32_t* count,XrExtensionProperties* properties)
{
    XrExtensionProperties p{XR_TYPE_EXTENSION_PROPERTIES};strcpy_s(p.extensionName,XR_KHR_D3D11_ENABLE_EXTENSION_NAME);p.extensionVersion=XR_KHR_D3D11_enable_SPEC_VERSION;
    XrExtensionProperties hand{XR_TYPE_EXTENSION_PROPERTIES};strcpy_s(hand.extensionName,XR_EXT_HAND_TRACKING_EXTENSION_NAME);hand.extensionVersion=XR_EXT_hand_tracking_SPEC_VERSION;
    return enumerate(capacity,count,properties,std::vector<XrExtensionProperties>{p,hand});
}
XrResult XRAPI_CALL CreateInstance(const XrInstanceCreateInfo*,XrInstance* instance)
{
    *instance=new XrInstance_T;log("mock instance created");return XR_SUCCESS;
}
XrResult XRAPI_CALL DestroyInstance(XrInstance instance) { delete instance;log("mock instance destroyed");return XR_SUCCESS; }
XrResult XRAPI_CALL GetInstanceProperties(XrInstance,XrInstanceProperties* p)
{
    p->runtimeVersion=XR_MAKE_VERSION(1,0,0);strcpy_s(p->runtimeName,"CryEngine local test runtime");return XR_SUCCESS;
}
XrResult XRAPI_CALL GetSystem(XrInstance,const XrSystemGetInfo*,XrSystemId* id) {*id=1;return XR_SUCCESS;}
XrResult XRAPI_CALL GetSystemProperties(XrInstance,XrSystemId,XrSystemProperties* p)
{
    p->systemId=1;p->vendorId=0;strcpy_s(p->systemName,"CryEngine test stereo headset");
    p->graphicsProperties={2048,2048,4};p->trackingProperties={XR_TRUE,XR_TRUE};
    if(p->next){auto* hand=static_cast<XrSystemHandTrackingPropertiesEXT*>(p->next);if(hand->type==XR_TYPE_SYSTEM_HAND_TRACKING_PROPERTIES_EXT)hand->supportsHandTracking=XR_TRUE;}
    return XR_SUCCESS;
}
XrResult XRAPI_CALL EnumerateViewConfigurationViews(XrInstance,XrSystemId,XrViewConfigurationType,uint32_t capacity,uint32_t* count,XrViewConfigurationView* views)
{
    XrViewConfigurationView v{XR_TYPE_VIEW_CONFIGURATION_VIEW};v.recommendedImageRectWidth=640;v.recommendedImageRectHeight=480;
    v.maxImageRectWidth=2048;v.maxImageRectHeight=2048;v.recommendedSwapchainSampleCount=v.maxSwapchainSampleCount=1;
    return enumerate(capacity,count,views,std::vector<XrViewConfigurationView>{v,v});
}
XrResult XRAPI_CALL EnumerateViewConfigurations(XrInstance,XrSystemId,uint32_t capacity,uint32_t* count,XrViewConfigurationType* views)
{
    return enumerate(capacity,count,views,std::vector<XrViewConfigurationType>{XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO});
}
XrResult XRAPI_CALL GetViewConfigurationProperties(XrInstance,XrSystemId,XrViewConfigurationType type,XrViewConfigurationProperties* p)
{
    p->viewConfigurationType=type;p->fovMutable=XR_FALSE;return XR_SUCCESS;
}
XrResult XRAPI_CALL GetD3D11GraphicsRequirementsKHR(XrInstance,XrSystemId,XrGraphicsRequirementsD3D11KHR* p)
{
    ComPtr<IDXGIFactory1> factory;ComPtr<IDXGIAdapter1> adapter;DXGI_ADAPTER_DESC1 desc{};
    if(FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))||FAILED(factory->EnumAdapters1(0,&adapter))||FAILED(adapter->GetDesc1(&desc)))return XR_ERROR_RUNTIME_FAILURE;
    p->adapterLuid=desc.AdapterLuid;p->minFeatureLevel=D3D_FEATURE_LEVEL_11_0;requirements=true;return XR_SUCCESS;
}
XrResult XRAPI_CALL CreateSession(XrInstance,const XrSessionCreateInfo* info,XrSession* output)
{
    if(!requirements)return XR_ERROR_GRAPHICS_REQUIREMENTS_CALL_MISSING;
    const auto* binding=static_cast<const XrGraphicsBindingD3D11KHR*>(info->next);
    if(!binding||binding->type!=XR_TYPE_GRAPHICS_BINDING_D3D11_KHR||!binding->device)return XR_ERROR_GRAPHICS_DEVICE_INVALID;
    session=new XrSession_T;session->device=binding->device;session->device->GetImmediateContext(&session->context);
    *output=session;log("D3D11 session created");return XR_SUCCESS;
}
XrResult XRAPI_CALL DestroySession(XrSession s)
{
    log("session destroyed frames=%u balanced=%d",s->frames,int(!s->begun&&!s->waited));delete s;session=nullptr;return XR_SUCCESS;
}
XrResult XRAPI_CALL PollEvent(XrInstance,XrEventDataBuffer* event)
{
    if(!session||session->event>1|| (session->event==1&&!session->running))return XR_EVENT_UNAVAILABLE;
    XrEventDataSessionStateChanged state{XR_TYPE_EVENT_DATA_SESSION_STATE_CHANGED};state.session=session;
    state.state=session->event++==0?XR_SESSION_STATE_READY:XR_SESSION_STATE_FOCUSED;state.time=1;
    std::memcpy(event,&state,sizeof(state));return XR_SUCCESS;
}
XrResult XRAPI_CALL EnumerateEnvironmentBlendModes(XrInstance,XrSystemId,XrViewConfigurationType,uint32_t capacity,uint32_t* count,XrEnvironmentBlendMode* modes)
{return enumerate(capacity,count,modes,std::vector<XrEnvironmentBlendMode>{XR_ENVIRONMENT_BLEND_MODE_OPAQUE});}
XrResult XRAPI_CALL BeginSession(XrSession s,const XrSessionBeginInfo*) {s->running=true;return XR_SUCCESS;}
XrResult XRAPI_CALL EndSession(XrSession s) {s->running=false;return XR_SUCCESS;}
XrResult XRAPI_CALL WaitFrame(XrSession s,const XrFrameWaitInfo*,XrFrameState* state)
{
    if(!s->running||s->begun||s->waited)return XR_ERROR_CALL_ORDER_INVALID;
    Sleep(8);s->waited=true;state->predictedDisplayTime=(s->frames+1)*16666667ll;
    state->predictedDisplayPeriod=16666667;state->shouldRender=XR_TRUE;return XR_SUCCESS;
}
XrResult XRAPI_CALL BeginFrame(XrSession s,const XrFrameBeginInfo*)
{
    if(!s->waited||s->begun)return XR_ERROR_CALL_ORDER_INVALID;
    s->waited=false;s->begun=true;return XR_SUCCESS;
}

uint64_t sampleImage(XrSession s,XrSwapchain chain)
{
    if(!chain||!chain->hasImage)return 0;
    auto texture=chain->images[chain->released];D3D11_TEXTURE2D_DESC desc{};texture->GetDesc(&desc);
    desc.Usage=D3D11_USAGE_STAGING;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;desc.BindFlags=0;desc.MiscFlags=0;
    ComPtr<ID3D11Texture2D> staging;
    if(FAILED(s->device->CreateTexture2D(&desc,nullptr,&staging)))return 0;
    s->context->CopyResource(staging.Get(),texture.Get());D3D11_MAPPED_SUBRESOURCE mapped{};
    if(FAILED(s->context->Map(staging.Get(),0,D3D11_MAP_READ,0,&mapped)))return 0;
    uint64_t hash=1469598103934665603ull;
    for(uint32_t y=0;y<desc.Height;y+=std::max(1u,desc.Height/16))
        for(uint32_t x=0;x<desc.Width;x+=std::max(1u,desc.Width/16))
        {
            uint32_t pixel;
            memcpy(&pixel,static_cast<uint8_t*>(mapped.pData)+y*mapped.RowPitch+4*x,4);
            hash=(hash^pixel)*1099511628211ull;
        }
    s->context->Unmap(staging.Get(),0);return hash;
}
XrResult XRAPI_CALL EndFrame(XrSession s,const XrFrameEndInfo* end)
{
    if(!s->begun)return XR_ERROR_CALL_ORDER_INVALID;
    s->begun=false;++s->frames;
    if(end->layerCount)
    {
        auto* projection=reinterpret_cast<const XrCompositionLayerProjection*>(end->layers[0]);
        if(projection->type!=XR_TYPE_COMPOSITION_LAYER_PROJECTION||projection->viewCount!=2)return XR_ERROR_LAYER_INVALID;
        const auto left=projection->views[0].subImage.swapchain,right=projection->views[1].subImage.swapchain;
        if(left==right||!left||!right||!left->hasImage||!right->hasImage||left->acquired||right->acquired)return XR_ERROR_LAYER_INVALID;
        if(s->frames<=4||s->frames%30==0)
            log("projection frame=%u layers=%u left=%016llx right=%016llx ipd=%.4f",s->frames,end->layerCount,
                sampleImage(s,left),sampleImage(s,right),projection->views[1].pose.position.x-projection->views[0].pose.position.x);
    }
    return XR_SUCCESS;
}
XrResult XRAPI_CALL CreateReferenceSpace(XrSession,const XrReferenceSpaceCreateInfo* info,XrSpace* space)
{
    *space=new XrSpace_T{info->referenceSpaceType,info->poseInReferenceSpace};return XR_SUCCESS;
}
XrResult XRAPI_CALL DestroySpace(XrSpace space) {delete space;return XR_SUCCESS;}
XrResult XRAPI_CALL LocateSpace(XrSpace space,XrSpace base,XrTime,XrSpaceLocation* location)
{
    location->locationFlags=XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_POSITION_VALID_BIT|
        XR_SPACE_LOCATION_POSITION_TRACKED_BIT|XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT;
    location->pose=space->hand?pose(space->hand==paths["/user/hand/left"]?-.28f:.28f,1.28f,-.42f):
        space->type==XR_REFERENCE_SPACE_TYPE_VIEW?pose(0,1.65f,0):space->offset;
    if(base){location->pose.position.x-=base->offset.position.x;location->pose.position.y-=base->offset.position.y;location->pose.position.z-=base->offset.position.z;}
    return XR_SUCCESS;
}
XrResult XRAPI_CALL LocateViews(XrSession,const XrViewLocateInfo* info,XrViewState* state,uint32_t capacity,uint32_t* count,XrView* views)
{
    state->viewStateFlags=XR_VIEW_STATE_ORIENTATION_VALID_BIT|XR_VIEW_STATE_POSITION_VALID_BIT;
    XrView l{XR_TYPE_VIEW},r{XR_TYPE_VIEW};l.pose=pose(-.032f,1.65f,0);r.pose=pose(.032f,1.65f,0);
    if(info->space)for(auto* v:{&l,&r}){v->pose.position.x-=info->space->offset.position.x;v->pose.position.y-=info->space->offset.position.y;v->pose.position.z-=info->space->offset.position.z;}
    l.fov={-.76f,.70f,.64f,-.66f};r.fov={-.70f,.76f,.64f,-.66f};
    return enumerate(capacity,count,views,std::vector<XrView>{l,r});
}
XrResult XRAPI_CALL GetReferenceSpaceBoundsRect(XrSession,XrReferenceSpaceType,XrExtent2Df* rect) {*rect={2,2};return XR_SUCCESS;}
XrResult XRAPI_CALL EnumerateSwapchainFormats(XrSession,uint32_t capacity,uint32_t* count,int64_t* formats)
{return enumerate(capacity,count,formats,std::vector<int64_t>{DXGI_FORMAT_R8G8B8A8_UNORM_SRGB,DXGI_FORMAT_R8G8B8A8_UNORM});}
XrResult XRAPI_CALL CreateSwapchain(XrSession s,const XrSwapchainCreateInfo* info,XrSwapchain* output)
{
    auto chain=new XrSwapchain_T;D3D11_TEXTURE2D_DESC desc{};
    desc.Width=info->width;desc.Height=info->height;desc.Format=DXGI_FORMAT(info->format);desc.MipLevels=desc.ArraySize=1;
    desc.SampleDesc.Count=1;desc.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
    for(auto& texture:chain->images)if(FAILED(s->device->CreateTexture2D(&desc,nullptr,&texture))){delete chain;return XR_ERROR_RUNTIME_FAILURE;}
    *output=chain;return XR_SUCCESS;
}
XrResult XRAPI_CALL DestroySwapchain(XrSwapchain chain) {delete chain;return XR_SUCCESS;}
XrResult XRAPI_CALL EnumerateSwapchainImages(XrSwapchain chain,uint32_t capacity,uint32_t* count,XrSwapchainImageBaseHeader* output)
{
    std::vector<XrSwapchainImageD3D11KHR> images;
    for(auto& image:chain->images)images.push_back({XR_TYPE_SWAPCHAIN_IMAGE_D3D11_KHR,nullptr,image.Get()});
    return enumerate(capacity,count,reinterpret_cast<XrSwapchainImageD3D11KHR*>(output),images);
}
XrResult XRAPI_CALL AcquireSwapchainImage(XrSwapchain chain,const XrSwapchainImageAcquireInfo*,uint32_t* index)
{
    if(chain->acquired)return XR_ERROR_CALL_ORDER_INVALID;
    chain->acquired=true;chain->active=chain->next++%2;*index=chain->active;return XR_SUCCESS;
}
XrResult XRAPI_CALL WaitSwapchainImage(XrSwapchain chain,const XrSwapchainImageWaitInfo*)
{
    if(!chain->acquired||chain->waited)return XR_ERROR_CALL_ORDER_INVALID;chain->waited=true;return XR_SUCCESS;
}
XrResult XRAPI_CALL ReleaseSwapchainImage(XrSwapchain chain,const XrSwapchainImageReleaseInfo*)
{
    if(!chain->waited)return XR_ERROR_CALL_ORDER_INVALID;
    chain->released=chain->active;chain->hasImage=true;chain->acquired=chain->waited=false;return XR_SUCCESS;
}
XrResult XRAPI_CALL StringToPath(XrInstance,const char* name,XrPath* path)
{
    auto p=paths.emplace(name,paths.size()+1);*path=p.first->second;return XR_SUCCESS;
}
XrResult XRAPI_CALL CreateActionSet(XrInstance,const XrActionSetCreateInfo*,XrActionSet* set) {*set=new XrActionSet_T;return XR_SUCCESS;}
XrResult XRAPI_CALL DestroyActionSet(XrActionSet set) {delete set;return XR_SUCCESS;}
XrResult XRAPI_CALL CreateAction(XrActionSet,const XrActionCreateInfo* info,XrAction* action) {*action=new XrAction_T{info->actionType,info->actionName};return XR_SUCCESS;}
XrResult XRAPI_CALL DestroyAction(XrAction action) {delete action;return XR_SUCCESS;}
XrResult XRAPI_CALL SuggestInteractionProfileBindings(XrInstance,const XrInteractionProfileSuggestedBinding*) {return XR_SUCCESS;}
XrResult XRAPI_CALL AttachSessionActionSets(XrSession,const XrSessionActionSetsAttachInfo*) {log("action set attached");return XR_SUCCESS;}
XrResult XRAPI_CALL CreateActionSpace(XrSession,const XrActionSpaceCreateInfo* info,XrSpace* space)
{*space=new XrSpace_T{XR_REFERENCE_SPACE_TYPE_LOCAL,info->poseInActionSpace,info->subactionPath};return XR_SUCCESS;}
XrResult XRAPI_CALL SyncActions(XrSession,const XrActionsSyncInfo*) {return XR_SUCCESS;}
XrResult XRAPI_CALL GetActionStateBoolean(XrSession,const XrActionStateGetInfo*,XrActionStateBoolean* state) {state->isActive=XR_TRUE;state->currentState=XR_FALSE;return XR_SUCCESS;}
XrResult XRAPI_CALL GetActionStateFloat(XrSession,const XrActionStateGetInfo* info,XrActionStateFloat* state)
{
    state->isActive=XR_TRUE;state->currentState=.25f;
    if(interactive() && info->action->name=="grip")state->currentState=grip(info->subactionPath)?.9f:0.f;
    if(interactive() && info->action->name=="trigger")state->currentState=session&&session->frames%96>=70&&session->frames%96<74?.9f:0.f;
    return XR_SUCCESS;
}
XrResult XRAPI_CALL GetActionStateVector2f(XrSession,const XrActionStateGetInfo*,XrActionStateVector2f* state) {state->isActive=XR_TRUE;state->currentState={.2f,-.1f};return XR_SUCCESS;}
XrResult XRAPI_CALL GetActionStatePose(XrSession,const XrActionStateGetInfo*,XrActionStatePose* state) {state->isActive=XR_TRUE;return XR_SUCCESS;}
XrResult XRAPI_CALL ApplyHapticFeedback(XrSession,const XrHapticActionInfo*,const XrHapticBaseHeader*) {log("haptic");return XR_SUCCESS;}
XrResult XRAPI_CALL CreateHandTrackerEXT(XrSession,const XrHandTrackerCreateInfoEXT* info,XrHandTrackerEXT* tracker)
{*tracker=new XrHandTrackerEXT_T{info->hand};log("hand tracker created %d",int(info->hand));return XR_SUCCESS;}
XrResult XRAPI_CALL DestroyHandTrackerEXT(XrHandTrackerEXT tracker){delete tracker;return XR_SUCCESS;}
XrResult XRAPI_CALL LocateHandJointsEXT(XrHandTrackerEXT tracker,const XrHandJointsLocateInfoEXT*,XrHandJointLocationsEXT* result)
{
    result->isActive=XR_TRUE;
    for(uint32_t i=0;i<result->jointCount;++i)
    {
        auto& joint=result->jointLocations[i];joint.locationFlags=XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_POSITION_VALID_BIT;
        joint.pose=pose(tracker->hand==XR_HAND_LEFT_EXT?-.28f:.28f,1.25f,-.4f-float(i)*.002f);joint.radius=.01f;
        if(interactive() && i>=2)
        {
            const bool left=tracker->hand==XR_HAND_LEFT_EXT;
            const float center=left?-.28f:.28f;
            const unsigned finger=i<=5?0:1+(i-6)/5;
            const unsigned segment=i<=5?i-2:(i-6)%5;
            const bool closed=grip(paths[left?"/user/hand/left":"/user/hand/right"]);
            joint.pose=pose(center+(float(finger)-2.f)*.024f,1.25f-(closed?.014f:.001f)*float(segment),-.4f-.014f*float(segment));
            if(closed&&(i==5||i==10))joint.pose=pose(center+(i==5?-.005f:.005f),1.20f,-.45f);
            if(!closed&&i==5)joint.pose.position.x=center-.065f;
        }
    }
    if(session&&session->frames==0)log("hand joints located %u",result->jointCount);
    return XR_SUCCESS;
}
XrResult XRAPI_CALL ResultToString(XrInstance,XrResult result,char buffer[XR_MAX_RESULT_STRING_SIZE]) {sprintf_s(buffer,XR_MAX_RESULT_STRING_SIZE,"XR_TEST_%d",int(result));return XR_SUCCESS;}
XrResult XRAPI_CALL StructureTypeToString(XrInstance,XrStructureType type,char buffer[XR_MAX_STRUCTURE_NAME_SIZE]) {sprintf_s(buffer,XR_MAX_STRUCTURE_NAME_SIZE,"XR_TEST_%d",int(type));return XR_SUCCESS;}

XrResult XRAPI_CALL GetInstanceProcAddr(XrInstance,const char* name,PFN_xrVoidFunction* function)
{
    *function=nullptr;
#define XR_TEST_ENTRY(entry) if(!std::strcmp(name,"xr" #entry)){*function=reinterpret_cast<PFN_xrVoidFunction>(&entry);return XR_SUCCESS;}
    XR_TEST_ENTRY(GetInstanceProcAddr) XR_TEST_ENTRY(EnumerateInstanceExtensionProperties) XR_TEST_ENTRY(CreateInstance)
    XR_TEST_ENTRY(DestroyInstance) XR_TEST_ENTRY(GetInstanceProperties) XR_TEST_ENTRY(ResultToString) XR_TEST_ENTRY(StructureTypeToString)
    XR_TEST_ENTRY(GetSystem) XR_TEST_ENTRY(GetSystemProperties) XR_TEST_ENTRY(EnumerateViewConfigurations) XR_TEST_ENTRY(GetViewConfigurationProperties)
    XR_TEST_ENTRY(EnumerateViewConfigurationViews) XR_TEST_ENTRY(GetD3D11GraphicsRequirementsKHR) XR_TEST_ENTRY(CreateSession) XR_TEST_ENTRY(DestroySession)
    XR_TEST_ENTRY(PollEvent) XR_TEST_ENTRY(EnumerateEnvironmentBlendModes) XR_TEST_ENTRY(BeginSession) XR_TEST_ENTRY(EndSession)
    XR_TEST_ENTRY(WaitFrame) XR_TEST_ENTRY(BeginFrame) XR_TEST_ENTRY(EndFrame) XR_TEST_ENTRY(CreateReferenceSpace) XR_TEST_ENTRY(DestroySpace)
    XR_TEST_ENTRY(LocateSpace) XR_TEST_ENTRY(LocateViews) XR_TEST_ENTRY(GetReferenceSpaceBoundsRect) XR_TEST_ENTRY(EnumerateSwapchainFormats)
    XR_TEST_ENTRY(CreateSwapchain) XR_TEST_ENTRY(DestroySwapchain) XR_TEST_ENTRY(EnumerateSwapchainImages) XR_TEST_ENTRY(AcquireSwapchainImage)
    XR_TEST_ENTRY(WaitSwapchainImage) XR_TEST_ENTRY(ReleaseSwapchainImage) XR_TEST_ENTRY(StringToPath) XR_TEST_ENTRY(CreateActionSet)
    XR_TEST_ENTRY(DestroyActionSet) XR_TEST_ENTRY(CreateAction) XR_TEST_ENTRY(DestroyAction) XR_TEST_ENTRY(SuggestInteractionProfileBindings)
    XR_TEST_ENTRY(AttachSessionActionSets) XR_TEST_ENTRY(CreateActionSpace) XR_TEST_ENTRY(SyncActions) XR_TEST_ENTRY(GetActionStateBoolean)
    XR_TEST_ENTRY(GetActionStateFloat) XR_TEST_ENTRY(GetActionStateVector2f) XR_TEST_ENTRY(GetActionStatePose) XR_TEST_ENTRY(ApplyHapticFeedback)
    XR_TEST_ENTRY(CreateHandTrackerEXT) XR_TEST_ENTRY(DestroyHandTrackerEXT) XR_TEST_ENTRY(LocateHandJointsEXT)
#undef XR_TEST_ENTRY
    return XR_ERROR_FUNCTION_UNSUPPORTED;
}
} // namespace

// Entry point used by the separately built integration-test plugin. This
// exercises the same device dispatch and renderer without an installed HMD.
extern "C" __declspec(dllexport) XrResult XRAPI_CALL xrGetInstanceProcAddr(XrInstance instance,const char* name,PFN_xrVoidFunction* function)
{
    return GetInstanceProcAddr(instance,name,function);
}

extern "C" __declspec(dllexport) XrResult XRAPI_CALL xrNegotiateLoaderRuntimeInterface(const XrNegotiateLoaderInfo* loader,XrNegotiateRuntimeRequest* request)
{
    if(!loader||!request||loader->maxInterfaceVersion<1)return XR_ERROR_INITIALIZATION_FAILED;
    request->runtimeInterfaceVersion=1;
    request->runtimeApiVersion=XR_MAKE_VERSION(1,0,0);
    request->getInstanceProcAddr=GetInstanceProcAddr;
    return XR_SUCCESS;
}
