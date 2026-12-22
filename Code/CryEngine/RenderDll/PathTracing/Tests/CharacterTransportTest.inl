// The numerical checks use the exact C++/HLSL shared BRDF. Scene tests in
// this file additionally exercise the selected physical rendering device.
bool CharacterTransportNumerics()
{
    using namespace CryPathTracing::CharacterTransport;
    const Float3 n{0,0,1},t{1,0,0};
    const auto frame=ctFrame(n,t,n,ctUnit({.28f,.22f,.92f},n));
    for (auto model : {CharacterModel::Hair,CharacterModel::Cotton,CharacterModel::Satin,
                       CharacterModel::Velvet,CharacterModel::Leather,CharacterModel::Sheer,CharacterModel::Eye})
    {
        const auto surface=CharacterSurface(model,Surface::Opaque);
        const auto optics=DefaultCharacterOptics(model);
        auto m=Make(surface,optics,{.46f,.22f,.09f},{.04f,.04f,.04f},.48f,0,.24f);
        double energy[3]={},pdf=0;
        // The wet eye coat is much narrower than the fiber distribution.
        const unsigned rows=model==CharacterModel::Eye?768u:192u,cols=model==CharacterModel::Eye?1024u:256u;
        const float cell=4.f*ctPi/(rows*cols);
        for (unsigned i=0;i<rows;++i)
        {
            float z=2.f*(i+.5f)/rows-1.f;
            float radius=std::sqrt(1-z*z);
            for (unsigned j=0;j<cols;++j)
            {
                float phi=2.f*ctPi*(j+.5f)/cols;
                auto e=ctEvaluate(m,frame,{radius*std::cos(phi),radius*std::sin(phi),z});
                if (!(e.pdf>=0.f) || !std::isfinite(e.pdf) || !std::isfinite(ctLuma(e.value))) return false;
                pdf+=e.pdf*cell;
                for (int c=0;c<3;++c) energy[c]+=e.value[c]*cell;
            }
        }
        double mc[3]={};
        constexpr unsigned samples=32768;
        for (unsigned i=0;i<samples;++i)
        {
            auto uniform=[](uint32_t x) { return float(x>>8)*(1.f/16777216.f); };
            const auto s=ctSample(m,frame,(i+.5f)/samples,uniform(i*2654435761u),uniform(i*2246822519u),uniform(i*3266489917u));
            if (!(s.pdf>=0.f) || !std::isfinite(s.pdf) || !std::isfinite(ctLuma(s.weight))) return false;
            if (s.pdf>0)
            {
                auto e=ctEvaluate(m,frame,s.direction);
                if (std::abs(e.pdf-s.pdf)>std::max(.0001f,s.pdf*.005f)) return false;
            }
            for (int c=0;c<3;++c) mc[c]+=s.weight[c]/samples;
        }
        std::fprintf(stderr,"Optical model %u pdf %.4f energy %.4f %.4f %.4f sampled %.4f %.4f %.4f\n",
            unsigned(model),pdf,energy[0],energy[1],energy[2],mc[0],mc[1],mc[2]);
        if (pdf>1.02 || pdf<.25 || (model==CharacterModel::Hair && std::abs(pdf-1)>.025)) return false;
        for (int c=0;c<3;++c)
            if (energy[c]>1.03 || std::abs(energy[c]-mc[c])>.045) return false;
    }
    auto cornea=Make(Surface::Cornea,DefaultCharacterOptics(CharacterModel::Cornea),{1,1,1},{.04f,.04f,.04f},.06f,0);
    const auto enter=ctInterface(cornea,n,{.6f,0,-.8f},true,1.f,.99f);
    const auto leave=ctInterface(cornea,n,enter.direction,false,enter.ior,.99f);
    if (enter.reflected || leave.reflected || std::abs(enter.direction.x-.6f/1.336f)>.001f ||
        std::abs(leave.direction.x-.6f)>.001f || std::abs(enter.weight.x*leave.weight.x-1.f)>.001f) return false;
    const auto eyeFrame=ctFrame(n,t,n,{.6f,0,.8f});
    double interfaceEnergy=0;
    unsigned reflected=0;
    for (unsigned i=0;i<16384;++i)
    {
        const float a=float((i*2654435761u)>>8)*(1.f/16777216.f);
        const float b=float((i*2246822519u)>>8)*(1.f/16777216.f);
        const auto s=ctSampleInterface(cornea,eyeFrame,true,1.f,(i+.5f)/16384.f,a,b);
        if (!std::isfinite(s.weight.x)) return false;
        reflected+=s.reflected;
        interfaceEnergy+=s.weight.x*(s.reflected?1.f:1.336f*1.336f)/16384;
    }
    std::fprintf(stderr,"Wet interface R fraction %.4f, flux %.4f\n",reflected/16384.,interfaceEnergy);
    if (reflected==0 || std::abs(interfaceEnergy-1.)>.04) return false;
    auto clear=ctShadowTransmission(cornea,-.7f);
    cornea.absorption={20,300,1800};
    auto tint=ctShadowTransmission(cornea,-.7f);
    if (!(clear.x>.85f && tint.x>tint.y && tint.y>tint.z && tint.z<clear.z*.5f)) return false;
    return true;
}

Scene OpticalFixture(bool advanced,bool alternateFlow)
{
    Scene s;
    s.camera.eye={0,-2,.22f};s.camera.verticalFov=32;
    s.sky={.17f,.19f,.23f};
    s.materials.resize(7);
    for (unsigned i=0;i<6;++i)
    {
        static const CharacterModel models[]={CharacterModel::Hair,CharacterModel::Eye,CharacterModel::Satin,
                                              CharacterModel::Velvet,CharacterModel::Leather,CharacterModel::Sheer};
        auto& m=s.materials[i];
        m.surface=CharacterSurface(models[i],Surface::Opaque);
        m.optics=DefaultCharacterOptics(models[i]);
        m.optics.enabled=advanced;
        m.albedo={.45f,.22f,.12f};m.roughness=.43f;m.specular=.043f;
        if (i==1) { m.albedo={.31f,.48f,.26f};m.roughness=.22f; }
        if (i==0 || i==2)
        {
            auto& map=m.Map(CharacterMapSlot::Flow);
            map.width=map.height=1;map.rgba=alternateFlow?std::vector<uint8_t>{255,128,128,255}:
                                                       std::vector<uint8_t>{128,255,128,255};
        }
        Sphere(s,i,{-.53f+.53f*float(i%3),0,.02f+.49f*float(i/3)},.219f);
    }
    auto& film=s.materials[6];
    film.surface=Surface::Cornea;film.optics=DefaultCharacterOptics(CharacterModel::Cornea);
    film.optics.enabled=advanced;film.roughness=.045f;film.optics.absorption={1,15,60};
    Sphere(s,6,{0,0,.02f},.232f);
    s.lights.push_back({{-.75f,-.8f,1.15f},{2.8f,2.7f,2.5f},.18f});
    s.lights.push_back({{.65f,.5f,.65f},{1.5f,1.7f,2.f},.14f});
    return s;
}

Scene TextileShadow(bool sheer,bool panel)
{
    Scene s;
    s.camera.verticalFov=20;
    s.sky={};
    s.materials.resize(2);
    s.materials[0].albedo={.7f,.7f,.7f};
    s.materials[1].surface=Surface::Textile;
    s.materials[1].albedo={.85f,.35f,.07f};
    auto& optics=s.materials[1].optics;
    optics=DefaultCharacterOptics(CharacterModel::Sheer);
    optics.transmission=sheer?.85f:0.f;optics.thickness=.001f;
    Quad(s,0,{-.5f,1,-.5f},{.5f,1,-.5f},{.5f,1,.5f},{-.5f,1,.5f});
    if (panel) Quad(s,1,{.28f,.35f,-.5f},{.87f,.35f,-.5f},{.87f,.35f,.5f},{.28f,.35f,.5f});
    s.lights.push_back({{1,-.3f,0},{3,3,3},.02f});
    return s;
}

int TestCharacterTransport(Backend backend,Device expected)
{
    if (!CharacterTransportNumerics()) return 101;
    Settings s{112,80,24,5,2};s.filterCPU=false;
    Image legacy,enhanced,rotated;
    if (!RenderSkin(backend,expected,OpticalFixture(false,false),s,legacy) ||
        !RenderSkin(backend,expected,OpticalFixture(true,false),s,enhanced) ||
        !RenderSkin(backend,expected,OpticalFixture(true,true),s,rotated)) return 102;
    double changed=0,flow=0;
    for (size_t i=0;i<legacy.rgba.size();++i)
        if ((i&3u)!=3u)
        {
            changed+=std::abs(int(legacy.rgba[i])-int(enhanced.rgba[i]));
            flow+=std::abs(int(enhanced.rgba[i])-int(rotated.rgba[i]));
        }
    changed/=legacy.rgba.size()/4*3;flow/=legacy.rgba.size()/4*3;
    std::fprintf(stderr,"Optical materials difference %.4f, flow rotation difference %.4f\n",changed,flow);
    auto invalid=OpticalFixture(true,false);
    invalid.materials[0].optics.azimuthRoughness=0;
    if (CreatePathTracer(backend)->Start(std::move(invalid),s)) return 103;
    if (changed<1 || flow<.2) return 104;
    Settings shadow{32,32,24,1,2};shadow.filterCPU=false;
    Image clear,opaque,sheer;
    if (!RenderSkin(backend,expected,TextileShadow(false,false),shadow,clear) ||
        !RenderSkin(backend,expected,TextileShadow(false,true),shadow,opaque) ||
        !RenderSkin(backend,expected,TextileShadow(true,true),shadow,sheer)) return 105;
    auto c=SkinCenterMean(clear,32,32),o=SkinCenterMean(opaque,32,32),t=SkinCenterMean(sheer,32,32);
    std::fprintf(stderr,"Textile shadow RGB clear %.1f %.1f %.1f, opaque %.1f %.1f %.1f, sheer %.1f %.1f %.1f\n",
                 c[0],c[1],c[2],o[0],o[1],o[2],t[0],t[1],t[2]);
    if (!(c[0]>30 && o[0]<2 && t[0]>t[1]+8 && t[1]>t[2]+8 && t[0]<c[0])) return 106;
    std::fprintf(stderr,"PASS fiber scattering, layered iris/cornea, textile and flow transport\n");
    return 0;
}
