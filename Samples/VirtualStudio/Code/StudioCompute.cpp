// Isolated from the renderer context. The post-skin job only consumes a packed correction per node.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <vector>
#include <algorithm>
#include <mutex>
#include <new>
#include "StudioCompute.h"
using Microsoft::WRL::ComPtr;
namespace StudioGpu {
static constexpr char Source[] =
#include "StudioPhysics.hlsl.inl"
;
struct Device {
    std::mutex guard;
    ComPtr<ID3D11Device> d;
    ComPtr<ID3D11DeviceContext> c;
    ComPtr<ID3D11Buffer> cb;
    ComPtr<ID3D11ComputeShader> passes[4];
    int status=0;
    int init() {
        if(status)return status;
        D3D_FEATURE_LEVEL feature=D3D_FEATURE_LEVEL_11_0;
        if(FAILED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,&feature,1,D3D11_SDK_VERSION,&d,nullptr,&c)))return status=-2;
        const char* entry[]={"Predict","Bin","Project","Finish"};
        for(int i=0;i<4;i++){
            ComPtr<ID3DBlob> bytecode,err;
            auto hr=D3DCompile(Source,sizeof(Source)-1,"StudioPhysics",nullptr,nullptr,entry[i],"cs_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&bytecode,&err);
            if(FAILED(hr)){
                if(err)OutputDebugStringA(static_cast<const char*>(err->GetBufferPointer()));
#ifdef STUDIO_KERNEL_TEST
                if(err)fwrite(err->GetBufferPointer(),1,err->GetBufferSize(),stderr);
#endif
                return status=-10-i;
            }
            if(FAILED(d->CreateComputeShader(bytecode->GetBufferPointer(),bytecode->GetBufferSize(),nullptr,&passes[i])))return status=-3;
        }
        D3D11_BUFFER_DESC desc={};
        desc.ByteWidth=sizeof(Constants);
        desc.BindFlags=D3D11_BIND_CONSTANT_BUFFER;
        if(FAILED(d->CreateBuffer(&desc,nullptr,&cb)))return status=-4;
        return status=1;
    }
};
struct Buffer {
    ComPtr<ID3D11Buffer> b;
    ComPtr<ID3D11ShaderResourceView> r;
    ComPtr<ID3D11UnorderedAccessView> w;
    bool make(Device& dev,unsigned n,unsigned stride,const void* src=nullptr,int mode=0) {
        D3D11_BUFFER_DESC bd={};
        bd.ByteWidth=n*stride;
        bd.Usage=mode==2?D3D11_USAGE_STAGING:D3D11_USAGE_DEFAULT;
        bd.BindFlags=mode==2?0:mode==1?D3D11_BIND_UNORDERED_ACCESS:D3D11_BIND_SHADER_RESOURCE;
        bd.CPUAccessFlags=mode==2?D3D11_CPU_ACCESS_READ:0;
        bd.MiscFlags=mode==2?0:D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;
        bd.StructureByteStride=mode==2?0:stride;
        D3D11_SUBRESOURCE_DATA raw={src,0,0};
        if(FAILED(dev.d->CreateBuffer(&bd,src?&raw:nullptr,&b)))return false;
        if(mode==2)return true;
        if(mode==1)return SUCCEEDED(dev.d->CreateUnorderedAccessView(b.Get(),nullptr,&w));
        return SUCCEEDED(dev.d->CreateShaderResourceView(b.Get(),nullptr,&r));
    }
};
struct Slot {
    Buffer input,bind,intervals,links,history,a,b,result,head,chain,readback;
    unsigned nodes=0;
    bool create(Device& d, Task& t) {
        nodes=t.params.count;
        return input.make(d,nodes,16)&&bind.make(d,nodes,16,t.bind)&&intervals.make(d,nodes,16,t.intervals)
            &&links.make(d,t.linkCount,16,t.links)&&history.make(d,nodes,48,nullptr,1)
            &&a.make(d,nodes,16,nullptr,1)&&b.make(d,nodes,16,nullptr,1)
            &&result.make(d,nodes+5,4,nullptr,1)&&head.make(d,t.params.kind==2?131072:1,4,nullptr,1)
            &&chain.make(d,std::max(1u,t.params.faces),4,nullptr,1)&&readback.make(d,nodes+5,4,nullptr,2);
    }
    int run(Device& dev,Task& t,std::unique_lock<std::mutex>& lock) {
        auto c=dev.c.Get();
        auto p=t.params;
        if(nodes!=p.count)return -5;
        c->UpdateSubresource(input.b.Get(),0,nullptr,t.goals,0,0);
        ID3D11ShaderResourceView* srv[]={input.r.Get(),bind.r.Get(),intervals.r.Get(),links.r.Get()};
        ID3D11UnorderedAccessView* uav[]={history.w.Get(),a.w.Get(),b.w.Get(),result.w.Get(),head.w.Get(),chain.w.Get()};
        c->CSSetShaderResources(0,4,srv);
        c->CSSetUnorderedAccessViews(0,6,uav,nullptr);
        ID3D11Buffer* cb=dev.cb.Get();
        c->CSSetConstantBuffers(0,1,&cb);
        auto dispatch=[&](int pass,unsigned n){
            c->UpdateSubresource(cb,0,nullptr,&p,0,0);
            c->CSSetShader(dev.passes[pass].Get(),nullptr,0);
            c->Dispatch((n+127)/128,1,1);
        };
        const UINT zero[4]={},none[4]={~0u,~0u,~0u,~0u};
        c->ClearUnorderedAccessViewUint(result.w.Get(),zero);
        dispatch(0,nodes);
        if(p.kind==2 && (p.collisions&1)){
            c->ClearUnorderedAccessViewUint(head.w.Get(),none);
            dispatch(1,p.faces);
        }
        int passes=p.kind==1?6:p.kind==2?(p.reduced?1:2):4;
        for(int i=0;i<passes;++i){p.iteration=i;dispatch(2,nodes);}
        p.iteration=passes;
        dispatch(3,nodes);
        ID3D11ShaderResourceView* nullSrvs[4]={};
        ID3D11UnorderedAccessView* nullUavs[6]={};
        c->CSSetShaderResources(0,4,nullSrvs);c->CSSetUnorderedAccessViews(0,6,nullUavs,nullptr);
        c->CopyResource(readback.b.Get(),result.b.Get());
        c->Flush();
        // Other actors and slots can submit while this single correction buffer is pending.
        D3D11_MAPPED_SUBRESOURCE mapped={};
        auto deadline=GetTickCount64()+1500;
        for(;;){
            HRESULT hr=c->Map(readback.b.Get(),0,D3D11_MAP_READ,D3D11_MAP_FLAG_DO_NOT_WAIT,&mapped);
            if(hr==S_OK)break;
            if(hr!=DXGI_ERROR_WAS_STILL_DRAWING||GetTickCount64()>=deadline)return -6;
            lock.unlock();SwitchToThread();lock.lock();
        }
        auto src=static_cast<const unsigned*>(mapped.pData);
        memcpy(t.packed,src,nodes*4);
        t.contacts=src[nodes];t.tested=src[nodes+1];t.swept=src[nodes+2];t.depth=src[nodes+3]*.001f;
        bool valid=src[nodes+4]==0;
        c->Unmap(readback.b.Get(),0);
        return valid?1:-7;
    }
};
Device& device(){static Device d;return d;}
extern "C" __declspec(dllexport) int StudioCompute6(unsigned version, void** handle, Task* t) {
    if(version!=Api||!handle)return -1;
    if(!t){delete static_cast<Slot*>(*handle);*handle=nullptr;return 1;}
    Device& d=device();
    std::unique_lock<std::mutex> lock(d.guard);
    int res=d.init();if(res<0)return res;
    if(!*handle) {
        auto p=new(std::nothrow) Slot;
        if(!p||!p->create(d,*t)){delete p;return -8;}
        *handle=p;
    }
    return static_cast<Slot*>(*handle)->run(d,*t,lock);
}
}
#ifdef STUDIO_KERNEL_TEST
int main(){int result=StudioGpu::device().init();printf("DX11 hardware kernel init %d\n",result);return result!=1;}
#endif
