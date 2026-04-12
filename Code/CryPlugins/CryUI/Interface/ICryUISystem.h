#pragma once

namespace CryUI
{

class ICryUISystem
{
public:
	virtual ~ICryUISystem() = default;

	virtual void Initialize(int width, int height) = 0;
	virtual void Update(float deltaTime) = 0;
};

}