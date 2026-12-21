// Validate the material contract on the actual selected integrator. Constant
// relative/absolute maps use exactly representable UNORM multipliers.
Scene SkinBall(bool relative, bool incorrectlyAbsolute = false)
{
    Scene s;
    s.camera.eye = {0,-.65f,.12f};
    s.camera.verticalFov = 36;
    s.sky = {.075f,.07f,.065f};
    s.materials.resize(1);
    auto& m = s.materials[0];
    m.surface = Surface::Skin;
    m.albedo = {.59f,.32f,.19f};
    m.roughness = .36f;
    m.specular = 1.f/16;
    m.optics.enabled = true;
    m.optics.transmission = .04f;
    m.optics.thickness = .001f;
    auto& map = m.Map(CharacterMapSlot::Specular);
    map.width = 2; map.height = 1;
    map.channel = relative ? 4u|CharacterMapSpecularMultiplier : 4u;
    map.rgba = relative || incorrectlyAbsolute ? std::vector<uint8_t>{64,128,192,255,192,128,64,255} :
                                                 std::vector<uint8_t>{4,8,12,255,12,8,4,255};
    Sphere(s,0,{0,0,.12f},.14f);
    s.lights.push_back({{-.16f,-.38f,.31f},{1.2f,1.1f,1.f},.075f});
    return s;
}

Scene SkinSlab(float thickness, bool oppositeMaterial)
{
    Scene s;
    s.camera.verticalFov = 36;
    s.sky = {};
    s.materials.resize(2);
    auto& m = s.materials[0];
    m.surface = Surface::Skin;
    m.albedo = {.65f,.46f,.31f};
    m.roughness = .4f;
    m.scattering = 0;
    m.optics.enabled = true;
    m.optics.scatteringDistance = {.003f,.0015f,.00075f};
    m.optics.thickness = 0;
    m.optics.transmission = 1;
    s.materials[1] = m;
    // Front and back surfaces have opposing outward normals.
    Quad(s,0,{-.45f,1,-.45f},{.45f,1,-.45f},{.45f,1,.45f},{-.45f,1,.45f});
    const float y = 1+thickness;
    Quad(s,oppositeMaterial?1u:0u,{.45f,y,-.45f},{-.45f,y,-.45f},{-.45f,y,.45f},{.45f,y,.45f});
    s.lights.push_back({{0,1.4f,0},{1,1,1},.03f});
    return s;
}

bool RenderSkin(Backend backend, Device expected, Scene&& scene, const Settings& s, Image& image)
{
    auto tracer = CreatePathTracer(backend);
    if (!tracer->Start(std::move(scene),s) || !Finish(*tracer,image) || tracer->GetDevice()!=expected || image.samples!=s.samples)
        return false;
    if (expected==Device::Vulkan)
    {
        const auto stats=tracer->GetVulkanStats();
        std::fprintf(stderr,"Skin Vulkan adapter: %s, dispatches=%u\n",stats.adapter,stats.dispatches);
    }
    return !image.rgba.empty();
}

std::array<double,3> SkinCenterMean(const Image& image, U width, U height)
{
    std::array<double,3> mean{};
    unsigned count=0;
    for (U y=height/4;y<3*height/4;++y)
        for (U x=width/4;x<3*width/4;++x)
        {
            for (U c=0;c<3;++c) mean[c]+=image.rgba[4*(y*width+x)+c];
            ++count;
        }
    for (auto& value:mean) value/=count;
    return mean;
}

bool SkinProfileTest()
{
    constexpr Float3 d{.0018f,.0008f,.00035f};
    for (unsigned c=0;c<3;++c)
    {
        double integral=0;
        constexpr double step=.000005;
        for (int j=0;j<20000;++j)
            integral+=SkinOptics::RadialDensity(float((j+.5)*step),d[c])*step;
        if (std::abs(integral-1)>1.e-4) return false;
    }
    std::array<double,3> weight{};
    double radius=0;
    constexpr U count=16384;
    for(U i=0;i<count;++i)
    {
        const float u=float((i*2654435761u)>>8)*(1.f/16777216.f);
        const auto sample=SkinOptics::SampleDiffusion(d,(i+.5f)/count,u);
        if (!std::isfinite(sample.radius) || !std::isfinite(sample.weight.x+sample.weight.y+sample.weight.z)) return false;
        radius+=sample.radius;
        for (U c=0;c<3;++c) weight[c]+=sample.weight[c];
    }
    for(auto& value:weight) value/=count;
    radius/=count;
    std::fprintf(stderr,"Skin diffusion mean radius %.6f m, RGB PDF weights %.5f %.5f %.5f\n",radius,weight[0],weight[1],weight[2]);
    const double expected=2.5*(d.x+d.y+d.z)/3.;
    return std::abs(radius-expected)<expected*.05 &&
           std::all_of(weight.begin(),weight.end(),[](double value){return std::abs(value-1)<.03;});
}

int TestSkinMaterial(Backend backend,Device expected)
{
    if (!SkinProfileTest()) return 90;
    Settings s{64,48,48,3,2};s.filterCPU=false;
    Image relative,absolute,incorrect;
    if (!RenderSkin(backend,expected,SkinBall(true),s,relative) ||
        !RenderSkin(backend,expected,SkinBall(false),s,absolute) ||
        !RenderSkin(backend,expected,SkinBall(false,true),s,incorrect)) return 91;
    if (!Match(relative,absolute,.05)) return 92;
    double difference=0;
    for (size_t i=0;i<relative.rgba.size();++i)
        if ((i&3u)!=3u) difference+=std::abs(int(relative.rgba[i])-int(incorrect.rgba[i]));
    difference/=relative.rgba.size()/4*3;
    std::fprintf(stderr,"Skin relative versus absolute mask MAE %.4f\n",difference);
    if (difference<2.) return 93;
    auto invalid=SkinBall(true);
    invalid.materials[0].Map(CharacterMapSlot::Normal).channel=4u|CharacterMapSpecularMultiplier;
    if (CreatePathTracer(backend)->Start(std::move(invalid),s)) return 94;

    Settings slab{32,32,24,1,2};slab.filterCPU=false;
    Image thin,thick,unrelated;
    if (!RenderSkin(backend,expected,SkinSlab(.001f,false),slab,thin) ||
        !RenderSkin(backend,expected,SkinSlab(.012f,false),slab,thick) ||
        !RenderSkin(backend,expected,SkinSlab(.001f,true),slab,unrelated)) return 95;
    const auto t=SkinCenterMean(thin,slab.width,slab.height),b=SkinCenterMean(thick,slab.width,slab.height),u=SkinCenterMean(unrelated,slab.width,slab.height);
    std::fprintf(stderr,"Skin thin RGB %.2f %.2f %.2f, thick RGB %.2f %.2f %.2f, unrelated RGB %.2f %.2f %.2f\n",
        t[0],t[1],t[2],b[0],b[1],b[2],u[0],u[1],u[2]);
    if (!(t[0]>20 && t[0]>t[1] && t[1]>t[2] && b[0]<t[0]*.65 && u[0]<2 && u[1]<2 && u[2]<2)) return 96;
    std::fprintf(stderr,"PASS skin reflectance encoding, normalized diffusion and measured thickness transmission\n");
    return 0;
}
