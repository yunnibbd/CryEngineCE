// Linear RGB, solid-angle densities. This file is used verbatim by SM5,
// DXR, Vulkan and the CPU reference (CharacterTransport.h).
// Fiber lobes follow the Chiang longitudinal/azimuthal factorization.
// Textile sheen uses the Charlie distribution and directional albedo scaling.
#ifdef __cplusplus
#define CT_FN inline
#else
#define CT_FN
#define ctVec float3
#define ctUInt uint
#define ctV float3
#define ctDot dot
#define ctCross cross
#define ctMin min
#define ctMax max
#define ctClamp clamp
#define ctSqrt sqrt
#define ctExp exp
#define ctLog log
#define ctPow pow
#define ctSin sin
#define ctCos cos
#define ctAsin asin
#define ctAtan2 atan2
#define ctAbs abs
#define ctFloor floor
#endif

static const float ctPi=3.14159265358979323846f;
static const ctUInt ctHair=1, ctEye=2, ctIris=3, ctSclera=4, ctPupil=5;
static const ctUInt ctCornea=6, ctTearFilm=7, ctCotton=8, ctSatin=9, ctVelvet=10;
static const ctUInt ctLeather=11, ctSheer=12, ctKnit=13, ctDenim=14, ctEyelash=15;

struct CTMaterial
{
    ctUInt model;
    ctVec base, f0, absorption;
    float roughness, metal, anisotropy, azimuthRoughness, cuticleTilt;
    float ior, innerIor, outerIor, diameter, fiberScatter;
    float sheen, sheenRoughness, transmission, thickness, coatWeight, coatRoughness;
    float fiberOffset, scatter;
};

struct CTFrame { ctVec n, tangent, bitangent, coatNormal, wo; };
struct CTEvaluation { ctVec value; float pdf; };
struct CTSample { ctVec direction, weight; float pdf; bool glossy; };
struct CTInterface { ctVec direction, weight; float ior; bool reflected; };

CT_FN float ctSat(float x) { return ctClamp(x,0.f,1.f); }
CT_FN ctVec ctScalar(float x) { return ctV(x,x,x); }
CT_FN float ctLuma(ctVec v) { return ctDot(v,ctV(.2126f,.7152f,.0722f)); }
CT_FN float ctPeak(ctVec v) { return ctMax(v.x,ctMax(v.y,v.z)); }
CT_FN ctVec ctUnit(ctVec v,ctVec fallback)
{
    float length=ctDot(v,v);
    return length>1.e-16f?v*(1.f/ctSqrt(length)):fallback;
}
CT_FN ctVec ctExp3(ctVec a) { return ctV(ctExp(a.x),ctExp(a.y),ctExp(a.z)); }
CT_FN ctVec ctLog3(ctVec a)
{
    return ctV(ctLog(ctClamp(a.x,.001f,.999f)),ctLog(ctClamp(a.y,.001f,.999f)),ctLog(ctClamp(a.z,.001f,.999f)));
}
CT_FN ctVec ctSqrt3(ctVec a) { return ctV(ctSqrt(ctMax(0.f,a.x)),ctSqrt(ctMax(0.f,a.y)),ctSqrt(ctMax(0.f,a.z))); }
CT_FN ctVec ctMix(ctVec a,ctVec b,float t) { return a+(b-a)*t; }
CT_FN float ctMix1(float a,float b,float t) { return a+(b-a)*t; }
CT_FN bool ctIsHair(ctUInt m) { return m==ctHair || m==ctEyelash; }
CT_FN bool ctIsEye(ctUInt m) { return m>=ctEye && m<=ctPupil; }
CT_FN bool ctIsInterface(ctUInt m) { return m==ctCornea || m==ctTearFilm; }
CT_FN bool ctIsTextile(ctUInt m) { return m>=ctCotton && m<=ctDenim; }
CT_FN bool ctUsesBsdf(ctUInt m) { return ctIsHair(m) || ctIsEye(m) || ctIsTextile(m); }
CT_FN bool ctBacklights(CTMaterial m) { return ctIsHair(m.model) || (ctIsTextile(m.model) && m.transmission>0.f); }

CT_FN CTFrame ctFrame(ctVec n,ctVec tangent,ctVec coat,ctVec wo)
{
    CTFrame f;
    f.n=n; f.wo=wo; f.coatNormal=coat;
    f.tangent=ctUnit(tangent-n*ctDot(n,tangent),
        ctUnit(ctCross(n,ctAbs(n.z)<.99f?ctV(0,0,1):ctV(1,0,0)),ctV(1,0,0)));
    f.bitangent=ctCross(n,f.tangent);
    return f;
}
CT_FN float ctSchlick(float x)
{
    float a=1.f-ctSat(x), b=a*a;
    return b*b*a;
}
CT_FN float ctDielectricFresnel(float cosine,float etaI,float etaT)
{
    float c=ctSat(cosine), eta=etaI/etaT;
    float sinT2=eta*eta*(1.f-c*c);
    if (sinT2>=1.f) return 1.f;
    float t=ctSqrt(1.f-sinT2);
    float rs=(etaI*c-etaT*t)/ctMax(1.e-7f,etaI*c+etaT*t);
    float rp=(etaT*c-etaI*t)/ctMax(1.e-7f,etaT*c+etaI*t);
    return .5f*(rs*rs+rp*rp);
}
CT_FN ctVec ctFresnel(ctVec f0,float cosTheta) { return ctMix(f0,ctScalar(1),ctSchlick(cosTheta)); }
CT_FN ctVec ctReflect(ctVec wo,ctVec h) { return h*(2.f*ctDot(wo,h))-wo; }
CT_FN ctVec ctCosine(CTFrame f,float u,float v,float sign)
{
    float r=ctSqrt(u),phi=2.f*ctPi*v;
    return f.tangent*(r*ctCos(phi))+f.bitangent*(r*ctSin(phi))+f.n*(sign*ctSqrt(ctMax(0.f,1.f-u)));
}

// log(I0(x)) with a convergent small-x series and an asymptotic form.
// This avoids overflow at high fiber alignment / low longitudinal roughness.
CT_FN float ctLogI0(float x)
{
    if (x>10.f)
    {
        float inv=1.f/x;
        return x-.5f*ctLog(2.f*ctPi*x)+ctLog(1.f+inv*(.125f+inv*(.0703125f+.0732422f*inv)));
    }
    float term=1.f,sum=1.f,q=.25f*x*x;
    for (int k=1;k<=12;++k)
    {
        term*=q/float(k*k);
        sum+=term;
    }
    return ctLog(sum);
}

CT_FN float ctLongitudinal(float sinI,float sinO,float variance)
{
    float ci=ctSqrt(ctMax(0.f,1.f-sinI*sinI)),co=ctSqrt(ctMax(0.f,1.f-sinO*sinO));
    float inverse=1.f/variance;
    // M is a density in sin(theta_i), including the polar Jacobian.
    float logM=ctLogI0(ci*co*inverse)-(sinI*sinO+1.f)*inverse
               -ctLog(variance*ctMax(1.e-8f,1.f-ctExp(-2.f*inverse)));
    return ctExp(logM);
}
CT_FN float ctLogisticCdf(float x,float scale)
{
    return 1.f/(1.f+ctExp(-x/scale));
}
CT_FN float ctWrap(float phi)
{
    return phi-2.f*ctPi*ctFloor((phi+ctPi)/(2.f*ctPi));
}
CT_FN float ctAzimuthal(float phi,float scale)
{
    float e=ctExp(-ctAbs(ctWrap(phi))/scale);
    float normalizer=ctLogisticCdf(ctPi,scale)-ctLogisticCdf(-ctPi,scale);
    return e/(scale*(1.f+e)*(1.f+e)*normalizer);
}
CT_FN float ctSampleAzimuth(float u,float scale)
{
    float c=ctMix1(ctLogisticCdf(-ctPi,scale),ctLogisticCdf(ctPi,scale),u);
    c=ctClamp(c,1.e-7f,1.f-1.e-7f);
    return ctClamp(scale*ctLog(c/(1.f-c)),-ctPi,ctPi);
}

struct CTHair
{
    float sinO, phiO, gammaO, gammaT, variance, azimuth, tilt, density;
    ctVec r,tt,trt,higher;
};
CT_FN CTHair ctHairData(CTMaterial m,CTFrame f)
{
    CTHair h;
    h.sinO=ctClamp(ctDot(f.tangent,f.wo),-.99999f,.99999f);
    h.phiO=ctAtan2(ctDot(f.bitangent,f.wo),ctDot(f.n,f.wo));
    float cosO=ctSqrt(1.f-h.sinO*h.sinO);
    float fiberH=ctClamp(m.fiberOffset,-.999f,.999f);
    h.gammaO=ctAsin(fiberH);
    float eta=ctClamp(m.ior,1.01f,3.f);
    float etaPrime=ctSqrt(eta*eta-h.sinO*h.sinO)/ctMax(.001f,cosO);
    h.gammaT=ctAsin(ctClamp(fiberH/etaPrime,-1.f,1.f));
    float cosT=ctSqrt(1.f-(h.sinO/eta)*(h.sinO/eta));
    float fDielectric=ctDielectricFresnel(cosO*ctCos(h.gammaO),1.f,eta);
    float beta=ctClamp(m.roughness*(1.f-.45f*m.anisotropy),.045f,1.f);
    float v=.726f*beta+.812f*beta*beta+3.7f*ctPow(beta,20.f);
    h.variance=ctMax(.001f,v*v);
    float az=ctClamp(m.azimuthRoughness,.035f,.99f);
    h.azimuth=ctMax(.008f,.626657f*(.265f*az+1.194f*az*az+5.372f*ctPow(az,22.f)));
    h.tilt=m.cuticleTilt; h.density=m.fiberScatter;
    float scale=5.969f+az*(-.215f+az*(2.532f+az*(-10.73f+az*(5.574f+.245f*az))));
    ctVec logColor=ctLog3(m.base)*(1.f/scale);
    ctVec sigma=ctPeak(m.absorption)>0.f ? m.absorption*(.5f*m.diameter) : logColor*logColor*(m.diameter/.00007f);
    // Beer absorption through a chord, expressed in units of the diameter.
    ctVec t=ctExp3(sigma*(-2.f*ctCos(h.gammaT)/ctMax(.001f,cosT)))*ctSat(m.transmission);
    h.r=ctScalar(fDielectric);
    h.tt=t*((1.f-fDielectric)*(1.f-fDielectric));
    h.trt=h.tt*t*fDielectric;
    ctVec internal=t*fDielectric;
    h.higher=ctV(h.trt.x*internal.x/ctMax(1.e-5f,1.f-internal.x),
                 h.trt.y*internal.y/ctMax(1.e-5f,1.f-internal.y),
                 h.trt.z*internal.z/ctMax(1.e-5f,1.f-internal.z));
    // Unresolved fibers can redistribute part of TT/TRT into a wide
    // azimuthal lobe. The spectral sum of the four lobes is unchanged.
    float broad=ctSat(h.density)*.25f;
    h.higher=h.higher+(h.tt+h.trt)*broad;
    h.tt=h.tt*(1.f-broad); h.trt=h.trt*(1.f-broad);
    return h;
}
CT_FN ctVec ctHairAmplitude(CTHair h,int order)
{
    if (order==0) return h.r;
    if (order==1) return h.tt;
    if (order==2) return h.trt;
    return h.higher;
}
CT_FN float ctHairSin(CTHair h,int order)
{
    float shift=order==0?-2.f*h.tilt:order==1?h.tilt:order==2?4.f*h.tilt:0.f;
    return ctSin(ctAsin(h.sinO)+shift);
}
CT_FN float ctHairVariance(CTHair h,int order) { return h.variance*(order==0?1.f:order==1?.25f:4.f); }
CT_FN float ctHairCenter(CTHair h,int order) { return 2.f*float(order)*h.gammaT-2.f*h.gammaO+float(order)*ctPi; }
CT_FN float ctHairDensity(CTHair h,int order,float sinI,float phiI)
{
    float az=order==3?1.f/(2.f*ctPi):ctAzimuthal(phiI-h.phiO-ctHairCenter(h,order),h.azimuth);
    return ctLongitudinal(sinI,ctHairSin(h,order),ctHairVariance(h,order))*az;
}
CT_FN CTEvaluation ctEvaluateHair(CTHair h,CTFrame f,ctVec wi)
{
    CTEvaluation result;
    result.value=ctScalar(0); result.pdf=0.f;
    float total=ctMax(1.e-7f,ctLuma(h.r+h.tt+h.trt+h.higher));
    float sinI=ctClamp(ctDot(f.tangent,wi),-1.f,1.f);
    float phiI=ctAtan2(ctDot(f.bitangent,wi),ctDot(f.n,wi));
    for (int order=0;order<4;++order)
    {
        ctVec a=ctHairAmplitude(h,order);
        float p=ctHairDensity(h,order,sinI,phiI);
        result.value=result.value+a*p;
        result.pdf+=ctLuma(a)*p/total;
    }
    return result;
}
CT_FN CTSample ctSampleHair(CTHair h,CTFrame f,float selector,float u,float v,float azimuthSample)
{
    float pick=selector*ctLuma(h.r+h.tt+h.trt+h.higher);
    int order=0;
    for (int i=0;i<3;++i)
    {
        float mass=ctLuma(ctHairAmplitude(h,i));
        if (pick<mass) break;
        pick-=mass; ++order;
    }
    float variance=ctHairVariance(h,order),sinO=ctHairSin(h,order);
    float z=1.f+variance*ctLog(ctMax(1.e-12f,u+(1.f-u)*ctExp(-2.f/variance)));
    z=ctClamp(z,-1.f,1.f);
    float sinI=ctClamp(-z*sinO+ctSqrt(ctMax(0.f,1.f-z*z))*ctCos(2.f*ctPi*v)*
        ctSqrt(ctMax(0.f,1.f-sinO*sinO)),-1.f,1.f);
    float cosI=ctSqrt(ctMax(0.f,1.f-sinI*sinI));
    float phi=h.phiO+(order==3?2.f*ctPi*azimuthSample-ctPi:
        ctHairCenter(h,order)+ctSampleAzimuth(azimuthSample,h.azimuth));
    CTSample s;
    s.direction=f.tangent*sinI+(f.n*ctCos(phi)+f.bitangent*ctSin(phi))*cosI;
    CTEvaluation e=ctEvaluateHair(h,f,s.direction);
    s.pdf=e.pdf; s.weight=e.value*(1.f/ctMax(1.e-12f,e.pdf)); s.glossy=order!=3;
    return s;
}

struct CTWidths { float x,y; };
CT_FN CTWidths ctWidths(float rough,float anisotropy)
{
    CTWidths w;
    float a=ctMax(.035f,rough); a*=a;
    float aspect=ctSqrt(1.f-.9f*ctSat(anisotropy));
    w.x=ctMax(.0012f,a/aspect); w.y=ctMax(.0012f,a*aspect);
    return w;
}
CT_FN float ctGGXD(CTFrame f,ctVec h,CTWidths a)
{
    float x=ctDot(h,f.tangent)/a.x,y=ctDot(h,f.bitangent)/a.y,z=ctDot(h,f.n);
    float d=x*x+y*y+z*z;
    return 1.f/(ctPi*a.x*a.y*d*d);
}
CT_FN float ctGGXLength(CTFrame f,ctVec l,CTWidths a)
{
    float x=ctDot(l,f.tangent)*a.x,y=ctDot(l,f.bitangent)*a.y,z=ctDot(l,f.n);
    return ctSqrt(x*x+y*y+z*z);
}
CT_FN CTEvaluation ctGloss(CTFrame f,ctVec wi,ctVec f0,CTWidths a)
{
    CTEvaluation e;
    e.value=ctScalar(0);e.pdf=0.f;
    float nl=ctDot(f.n,wi),nv=ctDot(f.n,f.wo);
    if (nl<=0.f || nv<=0.f) return e;
    ctVec h=ctUnit(wi+f.wo,f.n);
    float vh=ctDot(f.wo,h),nh=ctDot(f.n,h);
    if (vh<=0.f || nh<=0.f) return e;
    float d=ctGGXD(f,h,a);
    float visibility=.5f*nl/ctMax(1.e-8f,nl*ctGGXLength(f,f.wo,a)+nv*ctGGXLength(f,wi,a));
    e.value=ctFresnel(f0,vh)*(d*visibility);
    e.pdf=d*nh/(4.f*vh);
    return e;
}
CT_FN ctVec ctSampleHalf(CTFrame f,CTWidths a,float u,float v)
{
    float r=ctSqrt(u/ctMax(1.e-7f,1.f-u)),phi=2.f*ctPi*v;
    return ctUnit(f.n+f.tangent*(a.x*r*ctCos(phi))+f.bitangent*(a.y*r*ctSin(phi)),f.n);
}
CT_FN ctVec ctSampleGloss(CTFrame f,CTWidths a,float u,float v)
{
    return ctReflect(f.wo,ctSampleHalf(f,a,u,v));
}

// Directional albedo of the Charlie NDF with the Neubelt visibility term.
// Values integrated under its projected-normal PDF; the slightly
// super-unit grazing endpoint is normalized symmetrically in ctSheen.
static const float ctSheenAlbedos[64]={
    1.19376f,.62703f,.37313f,.21908f,.12142f,.06022f,.02381f,.00449f,
    .90837f,.56269f,.39129f,.27348f,.18625f,.11983f,.06891f,.03023f,
    .79225f,.52579f,.38983f,.29240f,.21625f,.15420f,.10246f,.05877f,
    .72761f,.50213f,.38602f,.30129f,.23338f,.17624f,.12669f,.08284f,
    .68605f,.48566f,.38228f,.30621f,.24443f,.19157f,.14475f,.10226f,
    .65694f,.47352f,.37902f,.30923f,.25216f,.20285f,.15866f,.11796f,
    .63538f,.46419f,.37624f,.31122f,.25786f,.21151f,.16967f,.13078f,
    .61875f,.45679f,.37388f,.31260f,.26225f,.21837f,.17860f,.14142f
};
CT_FN float ctSheenAlbedo(float rough,float cosTheta)
{
    float x=ctSat((cosTheta-.005f)/.995f)*7.f,y=ctSat((rough-.12f)/.88f)*7.f;
    int i=int(ctMin(6.f,ctFloor(x))),j=int(ctMin(6.f,ctFloor(y)));
    float a=ctMix1(ctSheenAlbedos[j*8+i],ctSheenAlbedos[j*8+i+1],x-float(i));
    float b=ctMix1(ctSheenAlbedos[(j+1)*8+i],ctSheenAlbedos[(j+1)*8+i+1],x-float(i));
    return ctMix1(a,b,y-float(j));
}
CT_FN CTEvaluation ctSheen(CTFrame f,ctVec wi,float rough,ctVec color)
{
    CTEvaluation e;e.value=ctScalar(0);e.pdf=0.f;
    float nv=ctDot(f.n,f.wo),nl=ctDot(f.n,wi);
    if (nv<=0.f || nl<=0.f) return e;
    ctVec h=ctUnit(f.wo+wi,f.n);
    float nh=ctSat(ctDot(f.n,h)),vh=ctDot(f.wo,h);
    if (vh<=0.f) return e;
    float inverse=1.f/ctMax(.12f,rough);
    float d=(2.f+inverse)*ctPow(ctMax(0.f,1.f-nh*nh),.5f*inverse)/(2.f*ctPi);
    float scale=ctMax(1.f,ctMax(ctSheenAlbedo(rough,nl),ctSheenAlbedo(rough,nv)));
    e.value=color*(d*nl/ctMax(1.e-7f,4.f*(nl+nv-nl*nv)*scale));
    e.pdf=d*nh/(4.f*vh);
    return e;
}
CT_FN ctVec ctSampleSheen(CTFrame f,float rough,float u,float v)
{
    float sn=ctPow(u,1.f/(2.f+1.f/ctMax(.12f,rough))),phi=2.f*ctPi*v;
    ctVec h=f.tangent*(sn*ctCos(phi))+f.bitangent*(sn*ctSin(phi))+f.n*ctSqrt(ctMax(0.f,1.f-sn*sn));
    return ctReflect(f.wo,h);
}

CT_FN ctVec ctThinTransmission(CTMaterial m,float cosine)
{
    // With no measured coefficient, use the color's unit transmittance
    // through one millimetre of textile. Thin silk/lace remains colored.
    ctVec sigma=ctPeak(m.absorption)>0.f?m.absorption:ctLog3(m.base)*(-1000.f);
    return ctExp3(sigma*(-m.thickness/ctMax(.12f,ctAbs(cosine))))*ctSat(m.transmission);
}
CT_FN float ctCoatF0(CTMaterial m)
{
    float r=(m.ior-1.f)/(m.ior+1.f);
    return r*r;
}
struct CTWeights { float gloss,sheen,coat,transmit,diffuse; };
CT_FN CTWeights ctWeights(CTMaterial m,CTFrame f)
{
    CTWeights w;
    float nv=ctSat(ctDot(f.n,f.wo)),coatCos=ctSat(ctDot(f.coatNormal,f.wo));
    float spec=ctLuma(ctFresnel(m.f0,nv));
    w.coat=m.coatWeight*ctMix1(ctCoatF0(m),1.f,ctSchlick(coatCos));
    w.sheen=ctIsTextile(m.model)?ctSat(m.sheen*ctSheenAlbedo(m.sheenRoughness,nv)):0.f;
    w.gloss=ctIsEye(m.model)?0.f:ctClamp(spec+.35f*m.metal,.02f,.85f);
    w.transmit=ctIsTextile(m.model)?ctLuma(ctThinTransmission(m,nv)):0.f;
    w.diffuse=ctMax(.02f,ctLuma(m.base)*(1.f-m.metal)*(1.f-w.transmit)*(1.f-w.gloss));
    float inv=1.f/ctMax(1.e-5f,w.coat+w.sheen+w.gloss+w.transmit+w.diffuse);
    w.coat*=inv;w.sheen*=inv;w.gloss*=inv;w.transmit*=inv;w.diffuse*=inv;
    return w;
}

CT_FN CTEvaluation ctEvaluateSurface(CTMaterial m,CTFrame f,ctVec wi,CTWeights w)
{
    CTEvaluation e;e.value=ctScalar(0);e.pdf=0.f;
    float signedNL=ctDot(f.n,wi),nl=ctSat(signedNL),nv=ctSat(ctDot(f.n,f.wo));
    if (nv<=0.f) return e;
    float coatNL=ctDot(f.coatNormal,wi),coatNV=ctSat(ctDot(f.coatNormal,f.wo));
    float coatF=ctCoatF0(m);
    float coatLayer=1.f-m.coatWeight*ctMax(ctMix1(coatF,1.f,ctSchlick(coatNV)),
                                          ctMix1(coatF,1.f,ctSchlick(ctAbs(coatNL))));
    float sheenLayer=1.f;
    if (ctIsTextile(m.model))
        sheenLayer=1.f-m.sheen*ctSat(ctMax(ctSheenAlbedo(m.sheenRoughness,ctAbs(signedNL)),ctSheenAlbedo(m.sheenRoughness,nv)));
    ctVec diffuse=m.base*(1.f-m.metal);
    // Iris and sclera lie beneath the corneal reflection. A pupil absorbs
    // rather than creating a separate dielectric lobe.
    if (ctIsEye(m.model))
    {
        if (m.model==ctPupil) diffuse=diffuse*.08f;
        else if (m.model==ctSclera || m.model==ctEye)
            diffuse=ctMix(diffuse,ctSqrt3(diffuse),.12f*ctSat(m.scatter));
    }
    else
    {
        diffuse=diffuse*(ctScalar(1)-ctFresnel(m.f0,nv))*(ctScalar(1)-ctFresnel(m.f0,ctAbs(signedNL)));
    }
    ctVec t=ctIsTextile(m.model)?ctThinTransmission(m,ctMin(nv,ctAbs(signedNL))):ctScalar(0);
    if (signedNL<0.f)
    {
        ctVec boundary=(ctScalar(1)-ctFresnel(m.f0,nv))*(ctScalar(1)-ctFresnel(m.f0,-signedNL));
        e.value=t*boundary*(coatLayer*sheenLayer*(-signedNL)/ctPi);
        e.pdf=w.transmit*(-signedNL)/ctPi;
        return e;
    }
    e.value=diffuse*(ctScalar(1)-t)*(nl*coatLayer*sheenLayer/ctPi);
    e.pdf=w.diffuse*nl/ctPi;
    if (w.gloss>0.f)
    {
        CTEvaluation spec=ctGloss(f,wi,m.f0,ctWidths(m.roughness,m.anisotropy));
        e.value=e.value+spec.value*(coatLayer*sheenLayer);
        e.pdf+=w.gloss*spec.pdf;
    }
    if (w.sheen>0.f)
    {
        CTEvaluation sheen=ctSheen(f,wi,m.sheenRoughness,ctMix(ctScalar(1),ctSqrt3(m.base),.8f));
        e.value=e.value+sheen.value*(m.sheen*coatLayer);
        e.pdf+=w.sheen*sheen.pdf;
    }
    if (w.coat>0.f)
    {
        CTFrame coat=ctFrame(f.coatNormal,f.tangent,f.coatNormal,f.wo);
        CTEvaluation reflection=ctGloss(coat,wi,ctScalar(coatF),ctWidths(m.coatRoughness,0.f));
        e.value=e.value+reflection.value*m.coatWeight;
        e.pdf+=w.coat*reflection.pdf;
    }
    return e;
}
CT_FN CTEvaluation ctEvaluate(CTMaterial m,CTFrame f,ctVec wi)
{
    CTEvaluation e;
    if (ctIsHair(m.model)) e=ctEvaluateHair(ctHairData(m,f),f,wi);
    else e=ctEvaluateSurface(m,f,wi,ctWeights(m,f));
    return e;
}
CT_FN CTSample ctSample(CTMaterial m,CTFrame f,float selector,float u,float v,float extra)
{
    CTSample s;
    if (ctIsHair(m.model)) s=ctSampleHair(ctHairData(m,f),f,selector,u,v,extra);
    else
    {
        CTWeights w=ctWeights(m,f);
        s.glossy=true;
        if (selector<w.coat)
            s.direction=ctSampleGloss(ctFrame(f.coatNormal,f.tangent,f.coatNormal,f.wo),ctWidths(m.coatRoughness,0.f),u,v);
        else if (selector<w.coat+w.sheen)
            s.direction=ctSampleSheen(f,m.sheenRoughness,u,v);
        else if (selector<w.coat+w.sheen+w.gloss)
            s.direction=ctSampleGloss(f,ctWidths(m.roughness,m.anisotropy),u,v);
        else
        {
            s.glossy=false;
            s.direction=ctCosine(f,u,v,selector<w.coat+w.sheen+w.gloss+w.transmit?-1.f:1.f);
        }
        // Reflective proposals below the sheet are rejected. Retain the
        // mixture density for all valid directions.
        CTEvaluation e=ctEvaluateSurface(m,f,s.direction,w);
        if (s.glossy && ctDot(f.n,s.direction)<=0.f) { e.value=ctScalar(0);e.pdf=0.f; }
        s.pdf=e.pdf;s.weight=e.value*(1.f/ctMax(1.e-12f,e.pdf));
    }
    return s;
}

CT_FN float ctLayerFresnel(float cosine,float outer,float layer,float inner)
{
    float c=ctSat(cosine),eta=outer/layer;
    float sinLayer2=eta*eta*(1.f-c*c);
    float f1=ctDielectricFresnel(c,outer,layer);
    float f2=ctDielectricFresnel(ctSqrt(ctMax(0.f,1.f-sinLayer2)),layer,inner);
    // Incoherent internal reflections in a thin dielectric layer.
    return ctSat(f1+(1.f-f1)*(1.f-f1)*f2/ctMax(1.e-6f,1.f-f1*f2));
}
CT_FN CTInterface ctInterface(CTMaterial m,ctVec n,ctVec incident,bool front,float medium,float pick)
{
    CTInterface s;
    // The two interfaces may occupy one mesh when their separation is
    // subpixel. Authors of separate interfaces set layer and interior to
    // the same IOR and specify the actual exterior medium.
    float other=front?m.innerIor:m.outerIor;
    float c=ctSat(-ctDot(n,incident)), eta=medium/other;
    float k=1.f-eta*eta*(1.f-c*c);
    float fresnel=ctLayerFresnel(c,medium,m.ior,other);
    s.reflected=k<=0.f || pick<fresnel;
    s.direction=s.reflected?ctReflect(-incident,n):incident*eta+n*(eta*c-ctSqrt(ctMax(0.f,k)));
    s.ior=s.reflected?medium:other;
    s.weight=s.reflected?ctScalar(1):ctExp3(m.absorption*(-m.thickness/ctMax(.15f,c)))*(eta*eta);
    return s;
}
CT_FN ctVec ctInterfaceReflection(CTMaterial m,CTFrame f,ctVec wi,bool front,float medium)
{
    ctVec h=ctUnit(wi+f.wo,f.n);
    float other=front?m.innerIor:m.outerIor;
    float fresnel=ctLayerFresnel(ctDot(f.wo,h),medium,m.ior,other);
    return ctGloss(f,wi,ctScalar(1),ctWidths(m.coatRoughness,0.f)).value*fresnel;
}
CT_FN CTInterface ctSampleInterface(CTMaterial m,CTFrame f,bool front,float medium,float pick,float u,float v)
{
    CTWidths a=ctWidths(m.coatRoughness,0.f);
    ctVec h=ctSampleHalf(f,a,u,v);
    CTInterface s=ctInterface(m,h,-f.wo,front,medium,pick);
    float vh=ctDot(f.wo,h),nh=ctDot(f.n,h);
    float nv=ctDot(f.n,f.wo),nl=ctDot(f.n,s.direction);
    bool valid=vh>0.f && nh>0.f && nv>0.f && (s.reflected?nl>0.f:nl<0.f);
    // NDF half-vector density, Fresnel lobe probability and the reflection
    // or refraction Jacobian cancel analytically against the BSDF. The
    // remaining Smith weight applies to both directions.
    float absNL=ctAbs(nl);
    float smith=2.f*nv*absNL/ctMax(1.e-8f,absNL*ctGGXLength(f,f.wo,a)+nv*ctGGXLength(f,s.direction,a));
    s.weight=s.weight*(valid?smith*vh/ctMax(1.e-8f,nv*nh):0.f);
    return s;
}
CT_FN ctVec ctShadowTransmission(CTMaterial m,float cosine)
{
    ctVec t=ctScalar(0);
    if (ctIsInterface(m.model))
    {
        float incident=cosine<0.f?m.outerIor:m.innerIor,other=cosine<0.f?m.innerIor:m.outerIor;
        float f=ctLayerFresnel(ctAbs(cosine),incident,m.ior,other);
        t=ctExp3(m.absorption*(-m.thickness/ctMax(.15f,ctAbs(cosine))))*(1.f-f);
    }
    else if (ctIsTextile(m.model))
    {
        ctVec boundary=ctScalar(1)-ctFresnel(m.f0,ctAbs(cosine));
        t=ctThinTransmission(m,cosine)*boundary*boundary;
    }
    return t;
}

#undef CT_FN
