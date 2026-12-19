from pathlib import Path
import subprocess, sys, shutil, xml.etree.ElementTree as ET
# Generate only a private QA project in the caller's build tree.
if len(sys.argv)!=2: raise SystemExit("Usage: python build_probe.py <configured Win64 VS build directory>")
build=Path(sys.argv[1]).resolve()
qa=build/"Realtime60Probe"
qa.mkdir(exist_ok=True)
shutil.copyfile(Path(__file__).with_name("ProbeBench.cpp"),qa/"ProbeBench.cpp")
ns='http://schemas.microsoft.com/developer/msbuild/2003'
ET.register_namespace('', ns)
reference=build/'Code/CryPlugins/CrySensorSystem/Module/CrySensorSystem.vcxproj'
doc=ET.parse(reference)
def key(s):return '{'+ns+'}'+s
for parent in list(doc.getroot()):
    if parent.tag==key('ItemGroup') and parent.get('Label')!='ProjectConfigurations':
        doc.getroot().remove(parent)
    for child in list(parent):
        label=child.tag.rpartition('}')[2]
        if label=='ProjectGuid':child.text='{cf1aeb86-9dea-466b-8551-031b2c03dd1e}'
        if label in ('ProjectName','RootNamespace','TargetName'):child.text='ProbeBench'
        if label=='IntDir':child.text=str(qa/'bench-obj')+'\\'
        if label=='OutDir':child.text=str(qa)+'\\'
        if label=='LinkIncremental':child.text='false'
        if label in ('PreLinkEvent','PreBuildEvent','PostBuildEvent'):parent.remove(child)
        if label=='Link':
            for sub in child:
                if sub.tag==key('ProgramDataBaseFile'):sub.text=str(qa/'ProbeBench.pdb')
                if sub.tag==key('ImportLibrary'):sub.text=str(qa/'ProbeBench.lib')
group=ET.Element(key('ItemGroup'))
ET.SubElement(group,key('ClCompile'),{'Include':str(qa/'ProbeBench.cpp')})
doc.getroot().insert(-1,group)
target=qa/'ProbeBench.vcxproj'
doc.write(target,encoding='utf-8',xml_declaration=True)
msbuild=shutil.which("MSBuild.exe")
if not msbuild: raise SystemExit("Use the Visual Studio x64 developer shell.")
r=subprocess.run([msbuild,target,'/p:Configuration=Profile','/p:Platform=x64','/v:minimal','/nologo'],cwd=qa)
raise SystemExit(r.returncode)
