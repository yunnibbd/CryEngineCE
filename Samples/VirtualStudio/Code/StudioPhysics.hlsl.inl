R"STUDIO(
cbuffer Scene:register(b0) {
 uint N,kind,steps,reset;
 float bounce,drag,strength,gap;
 float4 wind;
 uint collision,faces,reduced,iteration;
 float4 capsules[16];
};
StructuredBuffer<float4> goal:register(t0);
StructuredBuffer<float4> rest:register(t1);
StructuredBuffer<uint4> ranges:register(t2);
StructuredBuffer<uint4> links:register(t3);
struct State { float4 anchor; float4 delta; float4 speed; };
RWStructuredBuffer<State> history:register(u0);
RWStructuredBuffer<float4> a:register(u1);
RWStructuredBuffer<float4> b:register(u2);
RWStructuredBuffer<uint> result:register(u3);
RWStructuredBuffer<uint> heads:register(u4);
RWStructuredBuffer<uint> chain:register(u5);
float3 trim3(float3 p,float maxLen){return p*min(1.0,maxLen*rsqrt(max(dot(p,p),1.e-16)));}
float3 deltaAt(uint i){return iteration%2 ? b[i].xyz : a[i].xyz;}
float3 current(uint i){return goal[i].xyz+deltaAt(i);}
float3 previous(uint i){return history[i].anchor.xyz+history[i].delta.xyz;}
float3 collide(float3 p,float scale,out float depth){
 depth=0;
 if((collision&1)==0)return p;
 [loop]for(uint j=0;j<8;j++){
  float4 base=capsules[2*j];float3 axis=capsules[2*j+1].xyz;
  float3 v=p-base.xyz;
  v-=axis*saturate(dot(v,axis)*capsules[2*j+1].w);
  float dist=max(length(v),.000001);
  float d=max(0,scale*base.w-dist);
  p+=v*(d/dist);depth=max(depth,d);
 }
 return p;
}
[numthreads(128,1,1)]
void Predict(uint i:SV_DispatchThreadID) {
 if(i>=N)return;
 float4 target=goal[i];
 State h=history[i];
 if(reset){h.anchor=target;h.speed=h.delta=0;history[i]=h;}
 float3 d=h.delta.xyz,vel=h.speed.xyz;
 float3 move=(target.xyz-h.anchor.xyz)/max(1,steps);
 float stiff=kind==1?rest[i].w:1;
 float rate=kind==1?(20+36*bounce)*sqrt(stiff):kind==3?(12+54*bounce):sqrt(750+2050*bounce);
 float friction=exp(-(7+35*drag)*stiff/120.0);
 bool pinned=kind==3?(i%11==0):target.w==0;
 float3 force=wind.xyz;
 if(kind==1)force=-trim3(move*120,4)*1.2;
 float amount=kind==3?float(i%11)*.10:1;
 [loop] for(uint s=0;s<steps;s++){
  vel=friction*(vel+(force*(strength*amount)-d*rate*rate)/120);
  d=trim3(d+vel/120-move*(kind==1?.015:kind==2?.045:.16)*strength*amount,kind==3?.09:kind==1?.019:.014);
 }
 // Kinematic transport and separation impulses must not become inertial velocity.
 if(kind==2)history[i].speed=pinned?0:float4(vel,0);
 a[i]=pinned?0:float4(d,0);
}
float volume(float3 p,float3 q,float3 r,float3 s){return dot(q-p,cross(r-p,s-p));}
uint bucket(int3 c){return ((asuint(c.x)*73856093u)^(asuint(c.y)*19349663u)^(asuint(c.z)*83492791u))&131071u;}
[numthreads(128,1,1)]
void Bin(uint k:SV_DispatchThreadID){
 if(k>=faces)return;
 uint3 tri=links[k].xyz;
 float3 c=(current(tri.x)+current(tri.y)+current(tri.z))/3;
 uint ignored;
 InterlockedExchange(heads[bucket((int3)floor(c*(reduced?105.0:80.0)))],k,ignored);
 chain[k]=ignored;
}
// Signed distance to a moving triangle. Interpolate all endpoints at the
// crossing, reject a plane crossing outside the triangle, restore the entry side.
float3 crossFace(uint i,uint3 tri,float3 p,inout uint count,inout uint swept,inout float peak){
 if(any(tri==i))return 0;
 float3 u=current(tri.x),v=current(tri.y),w=current(tri.z),e=v-u,f=w-u,n=cross(e,f);
 float l=length(n); if(l<1.e-9)return 0;n/=l;
 float dist=dot(n,p-u);
 if(abs(dist)>.014)return 0;
 float old=dist;
 bool crossing=false;
 float3 rel=p-u;
 if(!reset && (collision&4)){
  float3 au=previous(tri.x),av=previous(tri.y),aw=previous(tri.z);
  float3 on=cross(av-au,aw-au);
  old=dot(on,previous(i)-au)/max(1.e-9,length(on));
  crossing=old*dist<0 && dot(on,n)>0 && abs(old)>.00001;
  if(crossing){
   float t=saturate(old/(old-dist));
   e=lerp(av-au,e,t);f=lerp(aw-au,f,t);
   rel=lerp(previous(i)-au,rel,t);
  }
 }
 if(!crossing && abs(dist)>gap)return 0;
 float3 normal=cross(e,f);
 float ar=dot(normal,normal),x=dot(normal,cross(rel,f)),y=dot(normal,cross(e,rel));
 if(ar<1.e-18||x<=0||y<=0||x+y>=ar)return 0;
 float side=(old<0?-1:1);
 float depth=max(0,gap-dist*side);
 count++;swept+=crossing?1:0;peak=max(peak,depth);
 return n*(side*depth);
}
[numthreads(128,1,1)]
void Project(uint i:SV_DispatchThreadID){
 if(i>=N)return;
 float3 d=deltaAt(i),adj=0;
 float w=0;
 uint2 bounds=ranges[i].xy;
 uint hits=0,tests=0,sweeps=0;float peak=0;
 if(kind==1){
  float3 p=rest[i].xyz+d;
  [loop]for(uint j=bounds.x;j<bounds.y;j++){
   uint3 ids=links[j].xyz;
   float3 q=rest[ids.x].xyz+deltaAt(ids.x),r=rest[ids.y].xyz+deltaAt(ids.y),s=rest[ids.z].xyz+deltaAt(ids.z);
   float3 g=cross(r-q,s-q);
   float den=dot(g,g);
   float v0=volume(rest[i].xyz,rest[ids.x].xyz,rest[ids.y].xyz,rest[ids.z].xyz);
   float diff=volume(p,q,r,s)-v0;
   adj+=g*(diff/(den+1.e-9));
   adj+=.05*((q-rest[ids.x].xyz)+(r-rest[ids.y].xyz)+(s-rest[ids.z].xyz)-3*d);
   w+=1;
  }
  d+=adj*(.55/max(1,w));
 } else if(kind==2 && goal[i].w>0){
  float3 pos=goal[i].xyz+d;
  [loop]for(uint j=bounds.x;j<bounds.y;j++){
   uint k=links[j].x;float3 rel=current(k)-pos;
   float r=length(goal[k].xyz-goal[i].xyz);
   adj+=rel*(1-r/max(.000001,length(rel)));w+=1;
  }
  d+=adj*(.34/max(1,w));
  if(collision&1){
   int3 home=(int3)floor(pos*(reduced?105.0:80.0)+(reduced?.5:0));
   int hi=reduced?0:1;
   // Bucket insertion order depends on wave scheduling. Fixed captures
   // visit the full chain and sum integer micrometres, independent of order.
   int3 fix=0;
   [loop]for(int z=-1;z<=hi;z++)[loop]for(int y=-1;y<=hi;y++)[loop]for(int x=-1;x<=hi;x++){
    uint k=heads[bucket(home+int3(x,y,z))];
    [loop]for(int m=0;k<faces && m<(reduced?48:2048);m++){
     uint3 t=links[k].xyz;
     fix+=(int3)round(1000000*crossFace(i,t,pos,hits,sweeps,peak));tests++;
     k=chain[k];
    }
    if(!reduced && k<faces)InterlockedOr(result[N+4],2);
   }
   d+=trim3(float3(fix)*(.00000082/max(1,hits)),.006);
  }
  d=trim3(d,.018);
 } else if(kind==3 && i%11!=0){
  float3 p=current(i);
  [unroll]for(int k=-1;k<=1;k+=2){
   if(k==1 && i%11==10)continue;
   uint j=(uint)((int)i+k);
   float3 bind=goal[j].xyz-goal[i].xyz,rel=current(j)-p;
   adj+=rel*(1-length(bind)/max(1.e-7,length(rel)))+(rel-bind)*(.025+.18*bounce);
  }
  d+=adj*.42;
  if((collision&3)==3){
   uint j=ranges[i].z;
   if(j!=i){
    float3 v=current(j)-p;
    float l=max(.00001,length(v));
    d-=v*(.43*max(0,.0013-l)/l);
   }
  }
  float err;
  [unroll]for(int c=0;c<2;c++){
   d=collide(goal[i].xyz+d,1,err)-goal[i].xyz;
   peak=max(peak,err);hits+=err>0?1:0;
  }
 }
 if(iteration%2)a[i]=float4(d,0);else b[i]=float4(d,0);
 if(hits){InterlockedAdd(result[N],hits);InterlockedMax(result[N+3],(uint)(peak*1000000));}
 if(tests)InterlockedAdd(result[N+1],tests);
 if(sweeps)InterlockedAdd(result[N+2],sweeps);
}
[numthreads(128,1,1)]
void Finish(uint i:SV_DispatchThreadID){
 if(i>=N)return;
 float3 d=deltaAt(i);
 State h=history[i];
 float3 velocity=trim3((d-h.delta.xyz)*120/max(1,steps),kind==3?3:.75);
 h.anchor=goal[i];if(kind!=2)h.speed=float4(velocity,0);h.delta=float4(d,0);
 history[i]=h;
 float unit=kind==3?.00023:kind==2?.00004:.000008;
 uint3 q=(uint3)clamp(round(d/unit)+512,0,1023);
 result[i]=q.x|(q.y<<10)|(q.z<<20);
 if(!all(isfinite(d)))InterlockedOr(result[N+4],1);
}
)STUDIO"
