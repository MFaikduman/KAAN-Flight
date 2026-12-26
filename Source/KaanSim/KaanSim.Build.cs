using UnrealBuildTool;
public class KaanSim : ModuleRules {
 public KaanSim(ReadOnlyTargetRules Target):base(Target) {
  PCHUsage=PCHUsageMode.UseExplicitOrSharedPCHs;
  PublicDependencyModuleNames.AddRange(new[]{"Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent","AudioMixer"});
 }
}
