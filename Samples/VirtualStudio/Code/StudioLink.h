#pragma once

// One process-local desktop session. Only numbers cross the boundary, never commands or paths.
namespace Studio
{
struct Parameters
{
	float yaw, distance, x, y, z, pitch, fov;
	float chairX, chairY, chairYaw, chairVisible, chairZ;
	float carX, carY, carYaw, carVisible, carScale;
	float capture, quit, outputStep;
	struct Light { float x, y, z, level, r, g, b, enabled; } lights[4];
	float reserved[3],quality[4],outfit[4],protocol;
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
	} actors[4];
	struct Details
	{
		float shapes[216];
		float pants, shoes;
		float trouser[3], footwear[3], hair[3], eyes[3];
		float eyeYaw, eyePitch, lookAt, wristR, wristL, gripL, lean, turn, balance, breath;
		float tissue, recovery, damping, volume, cloth, clothStiffness, friction, clearance;
		float hairGain, hairStiffness, hairDrag, gravity, windX, windY, collisions, separation;
	} extra[4];
};
static_assert(sizeof(Parameters) == 1248 * sizeof(float), "Desktop layout");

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
	struct Packet
	{
		volatile LONG serial;
		LONG ack, tick, errors, capture;
		float fps;
		float wrist[4][3], ankle[4][3], spare[2];
		Parameters scene;
		float joints[4][15][3];
		SurfaceStats stats[4];
		StudioMesh::Stats mesh[16];
		StudioMesh::Telemetry compute[16];
	};
	static_assert(offsetof(Packet, scene) == 128 && offsetof(Packet,joints) == 5120 && offsetof(Packet,stats) == 5840 && offsetof(Packet,mesh) == 6096 && sizeof(Packet) <= 8192, "Desktop layout");
	HANDLE handle = nullptr;
	Packet* page = nullptr;
	Parameters data = {};
	LONG seen = 0;
	int screenshot = 0;
	int captureAt = 0;
	~Link()
	{
		if (page) UnmapViewOfFile(page);
		if (handle) CloseHandle(handle);
	}

	bool Open()
	{
		char name[96] = {};
		DWORD len = GetEnvironmentVariableA("VIRTUALSTUDIO_LINK", name, sizeof(name));
		if (!len || len >= sizeof(name) || strncmp(name, "Local\\VirtualStudio_", 20) != 0)
			return false;
		handle = OpenFileMappingA(FILE_MAP_READ | FILE_MAP_WRITE, FALSE, name);
		if (handle)
			page = static_cast<Packet*>(MapViewOfFile(handle, FILE_MAP_READ | FILE_MAP_WRITE, 0, 0, sizeof(Packet)));
		return page != nullptr;
	}

	bool Read()
	{
		if (!page) return false;
		const LONG next = page->serial;
		if (next == seen || (next & 1)) return false;
		MemoryBarrier();
		Parameters pending;
		memcpy(&pending, &page->scene, sizeof(pending));
		MemoryBarrier();
		if (next != page->serial) return false;
		for (size_t i = 0; i < sizeof(pending); i += sizeof(float))
		{
			float v;
			memcpy(&v, (const char*)&pending + i, sizeof(v));
			if (!std::isfinite(v) || fabsf(v) > 1000000.f) return false;
		}
		seen = next;
		data = pending;
		return true;
	}
};
}
