#pragma once

// Displacements are local metres in a reduced basis. The character rig and solver
// remain instance-local. No mesh state is written into the shared SKIN asset.
struct SurfacePose
{
	Vec3 root = ZERO, hip = ZERO, head = ZERO, torsoTranslation = ZERO;
	Quat yaw = IDENTITY, torso = IDENTITY, aim = IDENTITY;
	Vec3 arm[2][3] = {}, leg[2][3] = {};
	Vec3 Torso(Vec3 point) const
	{
		return torso * point + torsoTranslation;
	}
	Vec3 World(Vec3 local) const { return root + yaw*local; }
};

struct SurfaceSolver
{
	using Settings = Parameters::Details;
	static constexpr int Sectors = 8;
	static constexpr int Points = Sectors*3;
	static constexpr float Tick = 1.f/120.f;
	// Match the metre scale of VSGuide* in Tools/surface_basis.py.
	static constexpr float GuideRange = .225f;
	struct Field
	{
		float x[Points]={}, v[Points]={};
		void Step(int i,float push,float target,float stiffness,float damping)
		{
			x[i]-=push;
			v[i]+=Tick*stiffness*stiffness*(target-x[i]);
			v[i]*=expf(-Tick*damping);
			x[i]+=Tick*v[i];
		}
		void Smooth(float amount)
		{
			float start[Points];
			memcpy(start,x,sizeof(x));
			for (int i=0;i<Points;++i)
			{
				int base=i&~7;
				x[i]+=amount*(.5f*(start[base+((i+7)&7)]+start[base+((i+1)&7)])-start[i]);
			}
		}
	};
	struct Node
	{
		Vec3 x=ZERO,v=ZERO;
	};
	Field flesh, panel, coat;
	Node strand[Sectors][4];
	Vec3 directions[Sectors];
	Vec3 guideOutput[Points];
	float sleeve[2]={}, knee[2]={};
	float remaining=0, hairSpeed=0, clothSpeed=0;
	bool initialized=false, guidesReady=false;
	SurfacePose pose;
	Vec3 oldRoot=ZERO;
	float previousGain=0;
	int style=0;
	float previous[252]={};

	SurfaceSolver()
	{
		for (int i=0;i<Sectors;++i)
			directions[i]=Vec3(cosf(i*gf_PI*.25f),sinf(i*gf_PI*.25f),0);
		for (auto& point:guideOutput) point=ZERO;
	}
	static Vec3 Closest(Vec3 p,Vec3 a,Vec3 b)
	{
		Vec3 ab=b-a;
		return a + ab*clamp_tpl((p-a).Dot(ab)/max(1.e-9f,ab.GetLengthSquared()),0.f,1.f);
	}
	static float Distance(Vec3 p,Vec3 a,Vec3 b,float radius)
	{
		return (p-Closest(p,a,b)).GetLength()-radius;
	}
	static float Push(Vec3& point,Vec3 a,Vec3 b,float radius,bool apply)
	{
		const Vec3 delta=point-Closest(point,a,b);
		const float depth=max(0.f,radius-delta.GetLength());
		if (apply && depth>0) point+=delta.GetNormalizedSafe(Vec3(0,1,0))*depth;
		return depth;
	}

	Vec3 Rest(int i,int j) const
	{
		const Vec3 d=directions[i];
		const float t=j/3.f;
		const float lengths[]={.267f,.15f,.106f,.20f,.125f,.524f,.524f,.36f,.175f,.206f,.206f,.441f,.296f,.109f,.105f};
		const float length=lengths[clamp_tpl(style-1,0,14)];
		const float back=.38f+.62f*clamp_tpl(.65f+d.y,0.f,1.f);
		const float drop=length*t*back;
		const float drape=clamp_tpl((drop-.10f)/.156f,0.f,1.f);
		return Vec3(d.x*(.099f+.026f*t+.072f*drape),.016f+d.y*(.101f+.018f*t+.082f*drape)+.035f*t,1.692f-drop);
	}
	Vec3 Anchor(const SurfacePose& frame,int i,int j) const
	{
		return frame.World(frame.head+frame.aim*(Rest(i,j)-Vec3(0,.02f,1.622f)));
	}

	void Fabric(const SurfacePose& f,const Parameters::Person& p,const Settings& s,float gain,SurfaceStats& stats)
	{
		Vec3 translation=f.World(f.hip)-oldRoot;
		oldRoot=f.World(f.hip);
		const Vec3 local=f.yaw.GetInverted()*translation;
		const Vec3 wind(s.windX,s.windY,0);
		const float soft=s.tissue*gain;
		const float clothing=s.cloth*gain;
		const float radiusX[3]={.184f+.023f*p.build+.018f*s.shapes[0],.125f+.026f*p.width+.022f*p.build,.151f+.021f*p.build+.014f*s.shapes[13]};
		const float radiusY[3]={.120f+.018f*p.build,.096f+.021f*p.build+.018f*s.shapes[7],.129f+.026f*p.build};
		const float height[3]={.944f,1.118f,1.321f};
		const float friction=s.friction;
		const bool layered=p.jumper>=5.f;
		const bool contact=s.collisions>.5f;
		float minimum[Points]={};
		stats.radiusMM=radiusX[1]*1000.f;
		for (int k=0;k<Points;++k)
		{
			const int r=k/8;
			const Vec3 d=directions[k&7];
			const Vec3 base(radiusX[r]*d.x,.015f+radiusY[r]*d.y,height[r]);
			const Vec3 center=r==2 ? f.Torso(base) : f.hip+base;
			float touch=0;
			for (auto& arm:f.arm)
				touch=max(touch,-Distance(center,arm[1],arm[2],.046f));
			touch=contact ? min(.014f,touch) : 0;
			const float push=clamp_tpl(local.Dot(d)+(r-1)*.28f*local.z,-.028f,.028f);
			const float bend=(r==1 ? -.008f : .004f)*p.crouch*max(0.f,-d.y);
			flesh.Step(k,push*.24f*soft,soft*(bend-.56f*touch),24.f+48.f*s.recovery,15.f+70.f*s.damping);
			if (!soft) flesh.x[k]=flesh.v[k]=0;
			float air=wind.Dot(d)*(.014f-.004f*r);
			float fold=(.007f*p.crouch+.002f*fabsf(p.step))*max(0.f,-d.y);
			panel.Step(k,push*.58f*clothing,clothing*(air-fold),22.f+40.f*s.clothStiffness,16.f+42.f*friction);
			coat.Step(k,push*.83f*clothing,clothing*(air*1.5f-.3f*fold),19.f+28.f*s.clothStiffness,14.f+36.f*friction);
			minimum[k]=clothing*(s.clearance*.010f-.002f+.35f*touch);
		}
		flesh.Smooth(.16f);
		panel.Smooth(.12f);
		coat.Smooth(.105f);
		for (int r=0;r<3;++r)
		{
			// Project the first-order change of each section's area toward zero.
			float mean=0;
			for (int i=8*r;i<8*r+8;++i) mean+=flesh.x[i]/8;
			float residual=0;
			for (int i=8*r;i<8*r+8;++i)
			{
				flesh.x[i]=clamp_tpl(flesh.x[i]-s.volume*mean,-.022f,.022f);
				residual+=flesh.x[i]/8;
				stats.softMM=max(stats.softMM,1000.f*fabsf(flesh.x[i]));
				if (!clothing) panel.x[i]=panel.v[i]=coat.x[i]=coat.v[i]=0;
				const float depth=max(0.f,minimum[i]-panel.x[i]);
				stats.clothBeforeMM=max(stats.clothBeforeMM,1000*depth);
				if (contact && depth>0)
				{
					panel.x[i]=minimum[i];
					panel.v[i]=max(0.f,panel.v[i])*(1-friction);
					++stats.contacts;
				}
				panel.x[i]=clamp_tpl(panel.x[i],-.03f,.036f);
				stats.clothAfterMM=max(stats.clothAfterMM,1000*max(0.f,minimum[i]-panel.x[i]));
				if (layered)
				{
					// Coat coordinates are relative to the moving shirt surface.
					const float gap=.002f*clothing;
					stats.layersBeforeMM=max(stats.layersBeforeMM,1000*max(0.f,gap-coat.x[i]));
					if (contact && coat.x[i]<gap)
					{
						coat.x[i]=gap;
						coat.v[i]=max(0.f,coat.v[i])*(1-friction);
						++stats.contacts;
					}
					coat.x[i]=clamp_tpl(coat.x[i],-.028f,.035f);
					stats.layersAfterMM=max(stats.layersAfterMM,1000*max(0.f,gap-coat.x[i]));
				}
				else coat.x[i]=coat.v[i]=0;
				stats.fabricMM=max(stats.fabricMM,1000*fabsf(panel.x[i]+coat.x[i]));
				clothSpeed=max(clothSpeed,fabsf(panel.v[i]));
			}
			stats.tissueMeanMM=max(stats.tissueMeanMM,1000*fabsf(residual));
		}
		for (int side=0;side<2;++side)
		{
			auto flex=[](const Vec3* joints) {
				const Vec3 a=(joints[1]-joints[0]).GetNormalizedSafe();
				const Vec3 b=(joints[2]-joints[1]).GetNormalizedSafe();
				return clamp_tpl(.5f*(1.f-a.Dot(b)),0.f,1.f);
			};
			sleeve[side]=contact?clothing*(.002f+.011f*flex(f.arm[side])):0;
			knee[side]=contact?clothing*(.002f+.015f*flex(f.leg[side])):0;
		}
	}

	void Hair(const SurfacePose& f,const Settings& s,float gain,SurfaceStats& stats,bool reset)
	{
		const float strength=s.hairGain*gain;
		if (!style || strength<=0)
		{
			guidesReady=false;
			for (auto& v:guideOutput) v=ZERO;
			return;
		}
		reset=reset || !guidesReady;
		guidesReady=true;
		Vec3 predicted[Sectors][4], old[Sectors][4];
		const float stiffness=21.f+59.f*s.hairStiffness;
		const float damping=expf(-Tick*(12.f+52.f*s.hairDrag));
		for (int i=0;i<Sectors;++i)
			for (int j=0;j<4;++j)
			{
				Vec3 target=Anchor(f,i,j);
				auto& node=strand[i][j];
				if (reset || !j) { node.x=target; node.v=ZERO; }
				old[i][j]=node.x;
				const Vec3 wind(6.f*s.windX,6.f*s.windY,-9.81f*s.gravity);
				node.v=(node.v+Tick*((target-node.x)*(stiffness*stiffness)+wind*strength))*damping;
				predicted[i][j]=j ? node.x+Tick*node.v : target;
			}

		const Vec3 origin=f.World(f.head);
		auto project=[&](Vec3& point,bool resolve)
		{
			const float margin=.003f+.006f*s.clearance;
			float depth=Push(point,origin,f.World(f.head+f.aim*Vec3(0,0,.072f)),.094f+margin,resolve);
			depth=max(depth,Push(point,f.World(f.Torso(Vec3(0,.03f,1.455f))),origin,.063f+margin,resolve));
			const float coat=panel.x[18]+this->coat.x[18];
			depth=max(depth,Push(point,f.World(f.arm[0][0]),f.World(f.arm[1][0]),.063f+margin+max(0.f,coat),resolve));
			depth=max(depth,Push(point,f.World(f.Torso(Vec3(0,.022f,1.27f))),f.World(f.Torso(Vec3(0,.022f,1.413f))),.132f+margin,resolve));
			for (auto& arm:f.arm)
			{
				depth=max(depth,Push(point,f.World(arm[0]),f.World(arm[1]),.052f+margin,resolve));
				depth=max(depth,Push(point,f.World(arm[1]),f.World(arm[2]),.042f+margin,resolve));
			}
			return depth;
		};
		float lambda[Sectors][4]={};
		const float compliance=(.000001f+.000035f*(1.f-s.hairStiffness))/(Tick*Tick);
		for (int pass=0;pass<5;++pass)
			for (int i=0;i<Sectors;++i)
				for (int j=1;j<=3;++j)
				{
					Vec3& p=predicted[i][j];
					Vec3& parent=predicted[i][j-1];
					const float w=j==1?0.f:1.f;
					const Vec3 between=p-parent;
					const float length=(Rest(i,j)-Rest(i,j-1)).GetLength();
					const float dl=(length-between.GetLength()-compliance*lambda[i][j])/(1+w+compliance);
					lambda[i][j]+=dl;
					const Vec3 correction=dl*between.GetNormalizedSafe(Vec3(0,0,-1));
					p+=correction;
					parent-=w*correction;
					if (s.collisions>.5f && s.separation>.5f)
						for (int k=0;k<i;++k)
						{
							Vec3& other=predicted[k][j];
							const Vec3 d=p-other;
							if (d.GetLengthSquared()<.0009f)
							{
								const Vec3 away=.5f*(.03f-d.GetLength())*d.GetNormalizedSafe(directions[i]);
								p+=away; other-=away; ++stats.selfContacts;
							}
						}
					const float depth=project(p,s.collisions>.5f);
					if (depth>0) ++stats.contacts;
					stats.hairBeforeMM=max(stats.hairBeforeMM,depth*1000);
				}

		const Quat inv=(f.yaw*f.aim).GetInverted();
		for (int i=0;i<Sectors;++i)
			for (int j=1;j<=3;++j)
			{
				Vec3& p=predicted[i][j];
				auto& node=strand[i][j];
				const Vec3 anchor=Anchor(f,i,j);
				if (s.collisions>.5f)
					for (int k=0;k<8;++k)
						if (project(p,true)<=.00005f) break;
				Vec3 delta=p-anchor;
				const float norm=delta.GetLength();
				if (norm>GuideRange) delta*=GuideRange/norm;
				node.x=anchor+delta;
				node.v=reset?Vec3(ZERO):(node.x-old[i][j])/Tick;
				node.v.ClampLength(3.5f);
				hairSpeed=max(hairSpeed,node.v.GetLength());
				stats.hairMM=max(stats.hairMM,delta.GetLength()*1000);
				stats.hairAfterMM=max(stats.hairAfterMM,project(node.x,false)*1000);
				guideOutput[3*i+j-1]=inv*delta;
			}
	}

	SurfacePose last;
	void Advance(const Parameters::Person& p,const Settings& s,float gain,float dt,bool reset,SurfaceStats& stats)
	{
		const int preset=clamp_tpl(int(p.hair),0,15);
		const bool discontinuity=!initialized || dt>.16f || style!=preset ||
			(pose.root-last.root).GetLengthSquared()>1.44f || (gain>0)!=(previousGain>0);
		reset=reset || discontinuity;
		style=preset;
		stats=SurfaceStats();
		previousGain=gain;
		if (reset)
		{
			initialized=true;
			flesh=panel=coat=Field();
			remaining=0;
			oldRoot=pose.World(pose.hip);
			last=pose;
			stats.reset=1;
		}
		const float carry=remaining;
		remaining+=reset ? Tick : max(dt,0.f);
		int steps=0;
		while (remaining>=Tick-1.e-7f && steps<20)
		{
			hairSpeed=clothSpeed=0;
			const float t=reset ? 1.f : clamp_tpl(((steps+1)*Tick-carry)/max(dt,1.e-6f),0.f,1.f);
			SurfacePose f;
			f.root=last.root+(pose.root-last.root)*t;
			f.hip=last.hip+(pose.hip-last.hip)*t;
			f.torsoTranslation=last.torsoTranslation+(pose.torsoTranslation-last.torsoTranslation)*t;
			f.head=last.head+(pose.head-last.head)*t;
			f.aim=Quat::CreateNlerp(last.aim,pose.aim,t);
			f.torso=Quat::CreateNlerp(last.torso,pose.torso,t);
			f.yaw=Quat::CreateNlerp(last.yaw,pose.yaw,t);
			for (int i=0;i<2;++i)
				for (int j=0;j<3;++j)
				{
					f.arm[i][j]=last.arm[i][j]+(pose.arm[i][j]-last.arm[i][j])*t;
					f.leg[i][j]=last.leg[i][j]+(pose.leg[i][j]-last.leg[i][j])*t;
				}
			Fabric(f,p,s,gain,stats);
			Hair(f,s,gain,stats,reset);
			remaining-=Tick;
			++steps;
		}
		stats.steps=float(steps);
		last=pose;
	}
};
