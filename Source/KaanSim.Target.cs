using UnrealBuildTool;
public class KaanSimTarget : TargetRules {
 public KaanSimTarget(TargetInfo Target):base(Target) {
  Type=TargetType.Game;
  DefaultBuildSettings=BuildSettingsVersion.V6;
  IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_7;
  ExtraModuleNames.Add("KaanSim");
 }
}
