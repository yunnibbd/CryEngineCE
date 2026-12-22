#pragma once

// Studio IPC uses numeric channels and 128-bit content IDs, never arbitrary file paths.
#include <deque>
#include <unordered_map>
#include <vector>
namespace Studio
{
struct Globals
{
	float yaw, distance, x, y, z, pitch, fov;
	float chairX, chairY, chairYaw, chairVisible, chairZ;
	float carX, carY, carYaw, carVisible, carScale;
	float capture, quit, outputStep;
	struct Light { float x, y, z, level, r, g, b, enabled; } lights[4];
	float reserved[3];
    float environment[18];
};
struct Parameters : Globals
{
	struct Person
	{
		float visible, x, y, angle, size;
		float jumper, width, smile, blink, face, build;
		float raiseR, raiseL, crouch, headYaw, headTilt, step, lift;
		float follow, handX, handY, handZ;
		float tintR, tintG, tintB, skin, grip, hair;
		float leftX, leftY, leftZ, leftPin;
		float footX, footY, footZ, footPin;
		float leftFootX, leftFootY, leftFootZ, leftFootPin;
	};
	struct Details
	{
		float shapes[216];
		float pants, shoes;
		float trouser[3], footwear[3], hair[3], eyes[3];
		float eyeYaw, eyePitch, lookAt, wristR, wristL, gripL, lean, turn, balance, breath;
		float tissue, recovery, damping, volume, cloth, clothStiffness, friction, clearance;
		float hairGain, hairStiffness, hairDrag, gravity, windX, windY, collisions, separation;
	};
    struct Rig
    {
        float z, mix[4], pole[4][3], curl[10], spread[10];
        float angles[22][3];
        float spring[4], drag[4];
        float rotSpring[22],rotDrag[22],lockBits[2];
    };
    struct Object
    {
        unsigned id, kind, flags;
        char asset[32];
        float pos[3],rot[4],scale[3],rgb[3],power,radius;
        float material[6];
    };
    struct RuntimeOptions
    {
        unsigned flags=0, actor=0, reset=0, traceTextures=0;
        enum { Physics=1, Running=2, SpatialVR=4 };
    } runtime;
    struct BodyRequest
    {
        unsigned flags;
        float mass,friction,bounce,stiffness,damping,spin,angularDamping;
        float target[3],yaw;
        enum { Dynamic=1, Grab=2, Teleport=4 };
    };
    struct BoneFrame
    {
        float rows[3][4],point[3],rotation[4];
        Vec3 Rotate(const Vec3& p) const
        {
            return Vec3(p.x*rows[0][0]+p.y*rows[0][1]+p.z*rows[0][2],
                        p.x*rows[1][0]+p.y*rows[1][1]+p.z*rows[1][2],
                        p.x*rows[2][0]+p.y*rows[2][1]+p.z*rows[2][2]);
        }
        Vec3 Apply(const Vec3& p) const {return Rotate(p)+Vec3(rows[0][3],rows[1][3],rows[2][3]);}
    };
    struct SkinMaterial {float show,r,g,b,roughness,metal,glow,spec;};
    struct Profile
    {
        char surface[32]={},guides[32]={};
        float channels[40]={};
        bool SameFiles(const Profile& p) const
        {
            return !memcmp(surface,p.surface,sizeof(surface)) && !memcmp(guides,p.guides,sizeof(guides));
        }
        static constexpr unsigned CorrectiveCount=16+CryAnimation::RuntimeFacialActionCount;
        float CorrectiveWeight(unsigned index) const
        {
            return index<16?channels[index]:CryAnimation::ClampRuntimeFacialWeight(channels[29+index-16]);
        }
    };
    static_assert(sizeof(Profile)==224,"V9 portrait layout");
    struct Live
    {
        Profile profile;
        string key;
        unsigned controls[32]={};
        std::vector<BoneFrame> bones;
        std::vector<float> morph;
        std::vector<SkinMaterial> materials;
    };
    std::vector<Live> live;
    std::vector<Person> actors;
    std::vector<Details> extra;
    std::vector<Rig> rigs;
    std::vector<float> quality,outfit;
    std::vector<unsigned> identity;
    CryPathTracing::Settings trace{};
    CryPathTracing::Backend traceBackend = CryPathTracing::Backend::CPU;
    bool traceLive = false, traceNative = false;
    std::vector<Object> objects;
    std::vector<BodyRequest> bodies;
    void resize(size_t n)
    {
        live.resize(n);actors.resize(n);extra.resize(n);quality.resize(n);outfit.resize(n);
        identity.resize(n);rigs.resize(n);
    }
};
static_assert(sizeof(Globals)==73*4 && sizeof(Parameters::Rig)==157*4 && sizeof(Parameters::Object)==128,"V8 channel layout");

struct SurfaceStats
{
	float softMM, fabricMM, hairMM, tissueMeanMM;
	float clothBeforeMM, clothAfterMM, hairBeforeMM, hairAfterMM;
	float contacts, steps, timeUS, reset;
	float layersBeforeMM, layersAfterMM, selfContacts, radiusMM;
};
static_assert(sizeof(SurfaceStats)==64,"Motion statistics");

struct Link
{
    static constexpr size_t Split=4u*1024*1024;
    struct Packet
    {
        volatile LONG serial;
        LONG ack, tick, errors, capture;
        float fps;
        float wrist[4][3], ankle[4][3], spare[2];
        unsigned version, actors, count, bytes;
        unsigned liveActors, liveProps, liveLights, liveMeshes;
    };
    struct Result
    {
        float joints[15][3];
        SurfaceStats stats;
        StudioMesh::Stats mesh[4];
        StudioMesh::Telemetry compute[4];
        float extra[11][3];
        float rotation[22][4];
        float fingers[10][4];
    };
    struct Wire
    {
        unsigned id;
        float quality,outfit;
        Parameters::Person actor;
        Parameters::Details extra;
        Parameters::Rig rig;
        char key[32];
        unsigned bones,morphs,materials;
    };
    static_assert(sizeof(Packet)==160 && sizeof(Result)==1208 && sizeof(Wire)==1868,"Unexpected studio channel size");
    Packet* page=nullptr;
    HANDLE handle=nullptr;
    Parameters data{};
    LONG seen=0;
    int screenshot=0,captureAt=0;
    Result& result(int i) {return reinterpret_cast<Result*>(reinterpret_cast<char*>(page)+Split)[i];}
    static constexpr size_t MaxActorSlots=(Split-sizeof(Packet)-sizeof(Globals))/sizeof(Wire);
    static_assert(MaxActorSlots*(sizeof(Result)+4*sizeof(StudioMesh::ContactTelemetry)+sizeof(StudioMesh::JointContactTelemetry)+sizeof(StudioMesh::NativePoseTelemetry))<=Split-3*sizeof(unsigned),
                  "Reserve contact feedback without moving existing results");
    StudioMesh::ContactTelemetry* contact(int i)
    {
        if(i<0 || size_t(i)>=MaxActorSlots)return nullptr;
        auto* base=reinterpret_cast<char*>(page)+Split+MaxActorSlots*sizeof(Result);
        return reinterpret_cast<StudioMesh::ContactTelemetry*>(base)+4*i;
    }
    StudioMesh::JointContactTelemetry* jointContact(int i)
    {
        if(i<0 || size_t(i)>=MaxActorSlots)return nullptr;
        auto* base=reinterpret_cast<char*>(page)+Split+
            MaxActorSlots*(sizeof(Result)+4*sizeof(StudioMesh::ContactTelemetry));
        return reinterpret_cast<StudioMesh::JointContactTelemetry*>(base)+i;
    }
    StudioMesh::NativePoseTelemetry* nativePose(int i)
    {
        if(i<0 || size_t(i)>=MaxActorSlots)return nullptr;
        auto* base=reinterpret_cast<char*>(page)+Split+
            MaxActorSlots*(sizeof(Result)+4*sizeof(StudioMesh::ContactTelemetry)+sizeof(StudioMesh::JointContactTelemetry));
        return reinterpret_cast<StudioMesh::NativePoseTelemetry*>(base)+i;
    }
    // Versioned feedback fits in the unused tail of the result page. Existing
    // actor offsets and the original 20-byte CPU request stay unchanged.
    struct TraceFeedback { unsigned version, serial, device; };
    static_assert(Split % sizeof(Result) >= sizeof(TraceFeedback), "Reserve trace feedback");
    TraceFeedback& feedback()
    {
        return *reinterpret_cast<TraceFeedback*>(reinterpret_cast<char*>(page)+2*Split-sizeof(TraceFeedback));
    }
    struct BodyFeedback
    {
        unsigned id,flags,contacts;
        float position[3],rotation[4],velocity[3];
    };
    struct HandFeedback
    {
        unsigned flags,object;
        float position[3],rotation[4],curl[5],trigger,grip;
    };
    struct RuntimeFeedback
    {
        volatile LONG stamp;
        unsigned version,serial,count,actor,contactCount;
        HandFeedback hands[2];
        BodyFeedback bodies[512];
        unsigned contacts[512][2];
    };
    static_assert(sizeof(BodyFeedback)==52 && sizeof(HandFeedback)==64 && sizeof(RuntimeFeedback)==30872,"V10 feedback layout");
    static_assert(MaxActorSlots*(sizeof(Result)+4*sizeof(StudioMesh::ContactTelemetry)+sizeof(StudioMesh::JointContactTelemetry)+sizeof(StudioMesh::NativePoseTelemetry))+sizeof(RuntimeFeedback)+sizeof(TraceFeedback)<=Split,"Reserve runtime feedback");
    RuntimeFeedback& runtimeFeedback()
    {
        return *reinterpret_cast<RuntimeFeedback*>(reinterpret_cast<char*>(page)+2*Split-sizeof(TraceFeedback)-sizeof(RuntimeFeedback));
    }
    ~Link()
    {
        if(page)UnmapViewOfFile(page);
        if(handle)CloseHandle(handle);
    }
    bool Open()
    {
        char name[96]={};
        DWORD len=GetEnvironmentVariableA("VIRTUALSTUDIO_LINK",name,sizeof(name));
        if(!len||len>=sizeof(name)||strncmp(name,"Local\\VirtualStudio_",20)!=0)return false;
        handle=OpenFileMappingA(FILE_MAP_READ|FILE_MAP_WRITE,FALSE,name);
        if(handle)page=static_cast<Packet*>(MapViewOfFile(handle,FILE_MAP_READ|FILE_MAP_WRITE,0,0,Split*2));
        if(page) {feedback()={4,0,0};runtimeFeedback().version=1;}
        return page!=nullptr;
    }
    bool Read()
    {
        if(!page)return false;
        const LONG next=page->serial;
        if(next==seen || (next&1))return false;
        MemoryBarrier();
        const size_t n=page->actors,c=page->count;
        const size_t bytes=page->bytes,minimum=sizeof(Globals)+n*sizeof(Wire)+c*sizeof(Parameters::Object);
        const bool runtime=page->version==10;
        if((page->version!=9 && !runtime) || n<4 || bytes<minimum || bytes>Split-sizeof(Packet) || n>MaxActorSlots)
            return false;
        Parameters pending;
        const char* src=reinterpret_cast<const char*>(page+1);
        const char* end=src+bytes;
        memcpy(static_cast<Globals*>(&pending),src,sizeof(Globals));src+=sizeof(Globals);
        pending.resize(n);
        auto finite=[](const void* p,size_t len){
            for(size_t i=0;i<len;i+=sizeof(float)){
                float v;memcpy(&v,static_cast<const char*>(p)+i,sizeof(v));
                if(!std::isfinite(v)||fabsf(v)>1000000.f)return false;
            }
            return true;
        };
        if(!finite(&pending,sizeof(Globals)))return false;
        for(size_t i=0;i<n;++i)
        {
            if(size_t(end-src)<sizeof(Wire))return false;
            Wire w;
            memcpy(&w,src,sizeof(w));src+=sizeof(w);
            if(!finite(&w.quality,sizeof(Wire)-48))return false;
            if(w.bones)
            {
                if(w.bones>2048||w.materials>256||!w.materials||w.morphs>2048)return false;
                for(char x:w.key)if(!(x>='0'&&x<='9')&&!(x>='a'&&x<='f'))return false;
                auto& live=pending.live[i];
                live.key.assign(w.key,32);
                size_t length=w.bones*sizeof(Parameters::BoneFrame)+w.morphs*4+w.materials*sizeof(Parameters::SkinMaterial);
                if(size_t(end-src)<sizeof(live.controls)+length)return false;
                memcpy(live.controls,src,sizeof(live.controls));src+=sizeof(live.controls);
                for(unsigned j:live.controls)if(j>=w.bones)return false;
                if(!finite(src,length))return false;
                auto read=[&](auto& v,unsigned size){
                    v.resize(size);
                    if(size)memcpy(v.data(),src,size*sizeof(v[0]));
                    src+=size*sizeof(v[0]);
                };
                read(live.bones,w.bones);read(live.morph,w.morphs);read(live.materials,w.materials);
                auto& pr=live.profile;
                if(size_t(end-src)<sizeof(pr))return false;
                memcpy(&pr,src,sizeof(pr));src+=sizeof(pr);
                for(const char* id:{pr.surface,pr.guides})
                    for(int j=0;j<32;++j)
                        if(id[0]? !((id[j]>='0'&&id[j]<='9')||(id[j]>='a'&&id[j]<='f')) : id[j]!=0)return false;
                if(!finite(pr.channels,sizeof(pr.channels)))return false;
                for(float v:pr.channels)if(fabsf(v)>32.f)return false;
            }
            pending.identity[i]=w.id;pending.quality[i]=w.quality;pending.outfit[i]=w.outfit;
            pending.actors[i]=w.actor;pending.extra[i]=w.extra;pending.rigs[i]=w.rig;
        }
        if(runtime)
        {
            const size_t length=sizeof(pending.runtime)+c*sizeof(Parameters::BodyRequest);
            if(size_t(end-src)<length || c>512)return false;
            memcpy(&pending.runtime,src,sizeof(pending.runtime));src+=sizeof(pending.runtime);
            if(pending.runtime.flags&~7u || pending.runtime.actor>=n)return false;
            const unsigned textures=pending.runtime.traceTextures;
            if(textures && textures!=128 && textures!=256 && textures!=512 && textures!=1024)return false;
            pending.bodies.resize(c);
            for(auto& body:pending.bodies)
            {
                memcpy(&body,src,sizeof(body));src+=sizeof(body);
                if(body.flags&~7u || !finite(&body.mass,sizeof(body)-4) || body.mass<.02f || body.mass>1000.f ||
                    body.friction<0.f || body.friction>1.f || body.bounce<0.f || body.bounce>1.f ||
                    body.stiffness<0.f || body.stiffness>2000.f || body.damping<0.f || body.damping>120.f ||
                    body.spin<0.f || body.spin>2000.f || body.angularDamping<0.f || body.angularDamping>120.f)return false;
            }
        }
        pending.trace.samples=0;
        pending.traceLive=false;
        if(size_t(end-src)==sizeof(Parameters::Object)*c+24)
        {
            pending.trace.stratifySoftwareCamera=true;
            unsigned mode;
            end-=4;
            memcpy(&mode,end,4);
            switch(mode)
            {
            case 1: pending.traceBackend=CryPathTracing::Backend::Auto; break;
            case 2: pending.traceBackend=CryPathTracing::Backend::CPU; break;
            case 6: pending.traceBackend=CryPathTracing::Backend::Compute; break;
            case 7: pending.traceBackend=CryPathTracing::Backend::Auto; pending.traceLive=true; break;
            case 8: pending.traceBackend=CryPathTracing::Backend::Compute; pending.traceLive=true; break;
            case 9: pending.traceBackend=CryPathTracing::Backend::Auto; pending.traceLive=pending.traceNative=true; break;
            case 10: pending.traceBackend=CryPathTracing::Backend::Compute; pending.traceLive=pending.traceNative=true; break;
            case 11: pending.traceBackend=CryPathTracing::Backend::Auto; pending.traceNative=true; break;
            case 12: pending.traceBackend=CryPathTracing::Backend::Compute; pending.traceNative=true; break;
            case 13: pending.traceBackend=CryPathTracing::Backend::CPU; pending.traceNative=true; break;
            default: return false;
            }
        }
        if(size_t(end-src)==sizeof(Parameters::Object)*c+20)
        {
            auto& t=pending.trace;
            memcpy(&t.width,end-20,4);memcpy(&t.height,end-16,4);memcpy(&t.samples,end-12,4);
            memcpy(&t.bounces,end-8,4);memcpy(&t.exposure,end-4,4);
            if ((pending.traceLive || pending.traceNative) && (!t.samples || t.samples>(pending.traceLive?4u:4096u) ||
                !t.bounces || t.bounces>(pending.traceLive?8u:24u) || !t.width || !t.height ||
                t.width>4096 || t.height>4096 || !std::isfinite(t.exposure) || fabsf(t.exposure)>16.f)) return false;
            end-=20;
        }
        if(size_t(end-src)!=sizeof(Parameters::Object)*c)return false;
        pending.objects.resize(c);
        if(c)memcpy(pending.objects.data(),src,sizeof(Parameters::Object)*c);
        for(const auto& p:pending.objects){
            if(!finite(&p.pos,84) || p.kind>6 || !p.id)return false;
            if(p.kind==5)for(char k:p.asset)if(!(k>='0'&&k<='9') && !(k>='a'&&k<='f'))return false;
        }
        MemoryBarrier();
        if(next!=page->serial)return false;
        const bool resized=data.actors.size()!=pending.actors.size();
        seen=next;data=std::move(pending);
        if(resized)
            for(size_t i=0;i<n;++i)
            {
                if(auto* slots=contact(int(i)))
                    for(unsigned p=0;p<4;++p)slots[p]={};
                if(auto* joints=jointContact(int(i)))*joints={};
                if(auto* pose=nativePose(int(i)))*pose={};
            }
        return true;
    }
};
}
