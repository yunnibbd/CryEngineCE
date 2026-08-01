#include "Format/PackageDump.h"
#include "Format/PackageParser.h"
#include "Format/ComponentBlueprintParser.h"
#include "Runtime/Foundation/UIContext.h"
#include "Runtime/Package/ObjectFactory.h"
#include "Runtime/Package/PackageRegistry.h"

#include <fstream>
#include <filesystem>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

int main(int argc, char** argv)
{
	using namespace Cry::FairyGUI::Format;
	if (argc < 2 || argc > 3)
	{
		std::cerr << "Usage: FairyGUIPackageValidator <package.fui> [dump.json|--dump-only]\n";
		return 2;
	}

	const std::string inputPath = argv[1];
	std::ifstream input(inputPath, std::ios::binary);
	if (!input)
	{
		std::cerr << "Could not open " << inputPath << '\n';
		return 2;
	}
	std::vector<uint8_t> bytes(
		(std::istreambuf_iterator<char>(input)),
		std::istreambuf_iterator<char>());
	FOwnedBuffer buffer(std::move(bytes));
	FPackageParserOptions options;
	options.sourcePath = inputPath;
	auto package = CPackageParser::Parse(buffer, options);
	if (!package)
	{
		const FFuiError& error = package.Error();
		std::cerr << inputPath << ':' << error.offset << ": " << error.message
			<< " (code " << static_cast<unsigned>(error.code) << ", block " << error.block << ")\n";
		return 1;
	}
	for (const FPackageItem& item : package.Value().items)
	{
		if (item.type != EWirePackageItemType::Component)
		{
			continue;
		}
		auto blueprint = CComponentBlueprintParser::Parse(package.Value(), item);
		if (!blueprint)
		{
			const FFuiError& error = blueprint.Error();
			std::cerr << inputPath << ':' << error.offset << ": component " << item.id
				<< ": " << error.message << " (code " << static_cast<unsigned>(error.code) << ")\n";
			return 1;
		}
	}

	const std::string dump = DumpPackageAsJson(package.Value());
	const bool dumpOnly = argc == 3 && std::string(argv[2]) == "--dump-only";
	if (dumpOnly)
	{
		std::cout << dump;
		return 0;
	}
	Cry::FairyGUI::CUIContext context({});
	Cry::FairyGUI::CPackageRegistry registry;
	const std::filesystem::path inputFile(inputPath);
	const std::string logicalPath = "ui/validator/" + inputFile.filename().generic_string();
	const Cry::FairyGUI::SFairyGuiPackageHandle packageHandle = registry.Add(logicalPath, package.TakeValue());
	Cry::FairyGUI::CUIPackage* pRuntimePackage = registry.Resolve(packageHandle);
	if (pRuntimePackage == nullptr)
	{
		std::cerr << inputPath << ": package could not be registered\n";
		return 1;
	}
	Cry::FairyGUI::CObjectFactory objectFactory(context, registry);
	for (const FPackageItem& item : pRuntimePackage->Data().items)
	{
		if (item.type != EWirePackageItemType::Component)
		{
			continue;
		}
		auto object = objectFactory.Create(*pRuntimePackage, item);
		if (!object)
		{
			const FFuiError& error = object.Error();
			std::cerr << inputPath << ':' << error.offset << ": construct " << item.id
				<< ": " << error.message << " (code " << static_cast<unsigned>(error.code) << ")\n";
			for (const std::string& context : error.context)
				std::cerr << "  while " << context << '\n';
			return 1;
		}
	}
	if (argc == 3)
	{
		std::ofstream output(argv[2], std::ios::binary | std::ios::trunc);
		if (!output)
		{
			std::cerr << "Could not create " << argv[2] << '\n';
			return 2;
		}
		output.write(dump.data(), static_cast<std::streamsize>(dump.size()));
	}
	else
	{
		std::cout << dump;
	}
	return 0;
}
