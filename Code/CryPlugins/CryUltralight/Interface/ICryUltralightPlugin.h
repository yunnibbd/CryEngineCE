#pragma once

namespace CryUltralight
{

class ICryUltralightSystem;

class ICryUltralightPlugin
{
public:
	virtual ICryUltralightSystem* GetCryUltralightSystem() = 0;
};

}
