start_sources()
sources_platform(ALL)
add_sources("UQS_uber_shared.cpp"
	SOURCE_GROUP "Root"
		"SharedIncludes.h"
	SOURCE_GROUP "shared"
		"shared/UqsString.h"
		"shared/VariantDict.h"
		"shared/FactoryBase.h"
)

end_sources()

CryFileContainer(CryUQS_Shared_inline SOLUTION_FOLDER "CryPlugins/CryUQS")
