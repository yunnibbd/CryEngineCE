#pragma once

#include <CryPhysics/physinterface.h>

namespace CryPhysics
{
// Builds a reusable native collision proxy when an imported mesh has no
// collision geometry. Registration ownership is transferred to AddGeometry.
inline bool AddRuntimePrimitive(IPhysicalWorld& world,IPhysicalEntity& body,int type,
	const primitives::primitive& primitive,const pe_geomparams& parameters,int part=-1)
{
	auto& manager=*world.GetGeomManager();
	auto* geometry=manager.CreatePrimitive(type,&primitive);
	if(!geometry)return false;
	auto* registered=manager.RegisterGeometry(geometry);
	geometry->Release();
	if(!registered)return false;
	auto params=parameters;
	const int result=body.AddGeometry(registered,&params,part);
	manager.UnregisterGeometry(registered);
	return result>=0;
}

// A compliant world-space drag constraint. Feed bounded spring/damper impulses
// to the rigid body so creation/release never changes the solver's constraint
// graph during an asynchronous physics step.
struct SRuntimeGrabConstraint
{
	bool active=false;
	void Release() {active=false;}
	bool Drive(IPhysicalEntity& body,const Vec3& origin,const Quat& rotation,
		const Vec3& goal,const Quat& goalRotation,float mass,float stiffness,float damping,float spin,float angularDamping,float dt)
	{
		pe_status_dynamics state;
		if(!body.GetStatus(&state))return false;
		dt=clamp_tpl(dt,0.f,1.f/30.f);
		Vec3 delta=goal-origin;
		const float length=delta.GetLength();
		if(length>.40f)delta*=.40f/length;
		const float k=clamp_tpl(stiffness,0.f,500.f),d=clamp_tpl(damping,0.f,120.f);
		Vec3 acceleration=(delta*k-state.v*d)/(1.f+d*dt+k*dt*dt)+Vec3(0,0,9.81f);
		const float speed=acceleration.GetLength();
		if(speed>90.f)acceleration*=90.f/speed;
		Quat difference=goalRotation*rotation.GetInverted();
		if(difference.w<0.f)difference=-difference;
		const float sine=difference.v.GetLength();
		const Vec3 error=sine>1.e-5f?difference.v*(2.f*atan2f(sine,difference.w)/sine):Vec3(ZERO);
		const float ak=clamp_tpl(spin,0.f,300.f),ad=clamp_tpl(angularDamping,0.f,120.f);
		Vec3 angular=(error*ak-state.w*ad)/(1.f+ad*dt+ak*dt*dt);
		const float angularLength=angular.GetLength();
		if(angularLength>90.f)angular*=90.f/angularLength;
		pe_status_pos bounds;
		float inertia=mass*.04f;
		if(body.GetStatus(&bounds))inertia=mass*max(.002f,(bounds.BBox[1]-bounds.BBox[0]).GetLengthSquared()/18.f);
		pe_action_impulse impulse;
		impulse.impulse=acceleration*(mass*dt);impulse.angImpulse=angular*(inertia*dt);impulse.iApplyTime=1;
		active=body.Action(&impulse)!=0;
		return active;
	}
};
}
