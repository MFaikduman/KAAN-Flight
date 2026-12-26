using UnrealBuildTool;
public class KaanSimEditorTarget : TargetRules {
 public KaanSimEditorTarget(TargetInfo Target):base(Target) {
  Type=TargetType.Editor;
  DefaultBuildSettings=BuildSettingsVersion.V6;
  IncludeOrderVersion=EngineIncludeOrderVersion.Unreal5_7;
  ExtraModuleNames.Add("KaanSim");
 }
}
