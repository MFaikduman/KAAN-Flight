#include "KaanGame.h"
#include "HAL/IConsoleManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/VolumetricCloudComponent.h"
#include "UnrealClient.h"
void AKaanJet::CineMeter(){
 static int Frame=0;
 static double Last=0;
 static TArray<double> Samples;
 double Now=FPlatformTime::Seconds();
 if(!Ready||!Flying){Last=Now;return;}
 if(Frame==0){
  for(const TCHAR* Name:{TEXT("r.Nanite"),TEXT("r.Shadow.Virtual.Enable"),TEXT("r.DynamicGlobalIlluminationMethod"),TEXT("r.ReflectionMethod"),TEXT("r.ScreenPercentage"),TEXT("r.AntiAliasingMethod")}){
   if(auto* V=IConsoleManager::Get().FindConsoleVariable(Name))UE_LOG(LogTemp,Display,TEXT("CINE_MODE %s=%s"),Name,*V->GetString());
  }
 }
 ++Frame;
 if(FParse::Param(FCommandLine::Get(),TEXT("Tune15"))){
  if(Frame>=86)Freeze=true;
  if(Frame>=122){
   int Stage=(Frame-122)/58;
   int Within=(Frame-122)%58;
   auto Set=[](const TCHAR* Name,float V){if(auto* C=IConsoleManager::Get().FindConsoleVariable(Name))C->Set(V,ECVF_SetByCode);};
   if(Within==0){
    if(Stage==0)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review/CineStart.png")),false,false);
    if(Stage==1)for(auto& Pair:RockTiles)for(auto* C:Pair.Value)if(C->GetStaticMesh()->GetName().StartsWith(TEXT("Fir")))C->SetCastShadow(false);
    if(Stage==2)Set(TEXT("r.ScreenPercentage"),66);
    if(Stage==3)Cloud->SetVisibility(false);
    if(Stage==4)Set(TEXT("r.Lumen.Reflections.Allow"),0);
    if(Stage==5)Set(TEXT("r.Lumen.DiffuseIndirect.Allow"),0);
    if(Stage==6)Set(TEXT("r.Shadow.Virtual.Enable"),0);
    if(Stage==7)for(auto& Pair:RockTiles)for(auto* C:Pair.Value)C->SetVisibility(false);
   }
   if(Within>=18)Samples.Add((Now-Last)*1000.);
   if(Within==57){
    Samples.Sort();UE_LOG(LogTemp,Display,TEXT("CINE_PROFILE stage=%d ms=%.2f"),Stage,Samples[20]);Samples.Reset();
    if(Stage==7)FPlatformMisc::RequestExit(false);
   }
  }
  Last=Now;return;
 }
 if(Frame>96)Samples.Add((Now-Last)*1000.);
 Last=Now;
 if(Samples.Num()==174){
  Samples.Sort();
  UE_LOG(LogTemp,Display,TEXT("CINE_TIMING f=%d median_ms=%.2f p95_ms=%.2f"),Frame,Samples[87],Samples[165]);
  Samples.Reset();
 }
}
