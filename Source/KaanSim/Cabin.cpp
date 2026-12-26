#include "KaanGame.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/CanvasRenderTarget2D.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"
#include "AudioMixerBlueprintLibrary.h"

void AKaanJet::Windshield(){
 if(!GlassInside||!OuterGlass)return;
 if(View!=1){
  if(GlassInside->GetMaterial(GlassIndex)!=OuterGlass.Get())GlassInside->SetMaterial(GlassIndex,OuterGlass);
  return;
 }
 if(!InnerGlass){
  auto* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flight/CabinOptics.CabinOptics"));
  if(!Base)return;
  InnerGlass=UMaterialInstanceDynamic::Create(Base,this);
  if(Panel)InnerGlass->SetTextureParameterValue(TEXT("Mirror"),Panel);
  UE_LOG(LogTemp,Display,TEXT("CABIN_OPTICS mirror=%d"),Panel?1:0);
 }
 if(GlassInside->GetMaterial(GlassIndex)!=InnerGlass.Get())GlassInside->SetMaterial(GlassIndex,InnerGlass);
 auto Set=[&](FName Key,FVector P){InnerGlass->SetVectorParameterValue(Key,FLinearColor(P.X,P.Y,P.Z,1));};
 Set(TEXT("ForwardAxis"),GetActorForwardVector());Set(TEXT("SideAxis"),GetActorRightVector());
 Set(TEXT("OriginCm"),GetActorLocation());
 Set(TEXT("SunRay"),-Light->GetForwardVector());
 InnerGlass->SetScalarParameterValue(TEXT("GoldLight"),SunMix);
 InnerGlass->SetScalarParameterValue(TEXT("DriftTime"),SlipTime);
 InnerGlass->SetScalarParameterValue(TEXT("Stream"),FMath::SmoothStep(12.,298.,S[43]));
 InnerGlass->SetScalarParameterValue(TEXT("Slip"),FMath::Clamp(.01*S[14]-.002*S[5],-.24,.24));
 InnerGlass->SetScalarParameterValue(TEXT("Wetness"),WetGlass);
 InnerGlass->SetScalarParameterValue(TEXT("NightGlass"),NightMix);
}

void AKaanJet::FlightReview(float Dt){
 static int Shot=0;
 static float Wait=0,Duration=0;
 Duration+=Dt;
 if(Duration>105||Failed||S[15]){UE_LOG(LogTemp,Error,TEXT("FLIGHT_CHECK_FAIL shot=%d fail=%.1f"),Shot,S[15]);FPlatformMisc::RequestExit(false);return;}
 if(!Ready)return;
 Wait+=Dt;
 auto Snap=[&](const TCHAR* Name){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review")/(FString(Name)+TEXT(".png"))),false,false);
  UE_LOG(LogTemp,Display,TEXT("FLIGHT_CHECK %s X=%.0f alt=%.0f M=%.5f kmh=%.1f sector=%d loaded=%d"),Name,S[0],S[8],S[36],S[43]*3.6,LastSector,StreamLand.Num());
  Shot++;Wait=0;
 };
 if(LongQA){
  if(Shot==0){
   Hide=false;
   if(Wait>2.2&&LandSteps.FindRef(LastSector)==34&&LandSteps.FindRef(LastSector+1)==34)Snap(TEXT("LongValley"));
  }else if(Shot==1){View=1;if(Wait>1.3)Snap(TEXT("InsideGlass"));}
  else if(Shot==2){if(Weather!=2){Weather=2;Atmosphere();}if(Wait>2.)Snap(TEXT("RainOptics"));}
  else if(Shot==3){View=0;if(Weather!=3){Weather=3;Atmosphere();}if(Wait>1.9)Snap(TEXT("ValleyHaze"));}
  else if(Shot==4){if(Weather!=1){Weather=1;Atmosphere();}if(Wait>1.6)Snap(TEXT("ClearRange"));}
 }else{
  if(Shot==0){if(Wait>2.5)Snap(TEXT("Cruise40"));}
  else if(Shot==1){View=1;if(Wait>1.3)Snap(TEXT("CruiseGlass"));}
 }
 if(Shot==(LongQA?5:2)&&Wait>1.35){
  if((LongQA&&S[0]<60000)||(!LongQA&&(S[36]<1.76||S[36]>1.84))||!InnerGlass){UE_LOG(LogTemp,Error,TEXT("FLIGHT_CHECK_INVALID"));}
  else UE_LOG(LogTemp,Display,TEXT("FLIGHT_CHECK_OK"));
  FPlatformMisc::RequestExit(false);
 }
}

// Leave the default view untouched and use the same input path as W and Space.
void AKaanJet::ChaseReview(float Dt){
 static float Duration=0;
 static const bool Inside=FParse::Param(FCommandLine::Get(),TEXT("CabinReview"));
 if(Inside&&ChaseStage==0)View=1;
 Duration+=Dt;
 if(Duration>186||Failed||S[15]||View!=(Inside?1:0)){
  UE_LOG(LogTemp,Error,TEXT("CHASE_FAIL stage=%d view=%d m=%.3f"),ChaseStage,View,S[36]);
  FPlatformMisc::RequestExit(false);return;
 }
 if(!Ready)return;
 switch(ChaseStage){
 case 0:
  if(S[11]<97||Muted)break;
  UAudioMixerBlueprintLibrary::StartRecordingOutput(this,62.f);
  UE_LOG(LogTemp,Display,TEXT("CHASE_RECORD t=%.3f"),S[11]);
  ChaseStage++;break;
 case 1:
  if(PassCount==1&&PassAge>.6){
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(Inside?TEXT("Review/CabinMach.png"):TEXT("Review/ChaseMach.png"))),false,false);
   ChaseStage++;
  }break;
 case 2:if(PassAge>1.6&&S[36]<.94)ChaseStage++;break;
 case 3:if(PassCount==2&&PassAge>3.2){
  UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("ChaseTest"),TEXT(""));
  ChaseStage++;
 }break;
 case 4:if(PassAge>4.5){
  if(PassCount==2&&ChaseCount==(ChaseAudio&&!Inside?2:0)&&!ArrivalCount){UE_LOG(LogTemp,Display,TEXT("CHASE_OK passes=%d monitor=%d fixed=%d"),PassCount,ChaseCount,ArrivalCount);}
  else{UE_LOG(LogTemp,Error,TEXT("CHASE_FAIL passes=%d monitor=%d fixed=%d"),PassCount,ChaseCount,ArrivalCount);}
  FPlatformMisc::RequestExit(false);
 }break;
 }
}

void AKaanJet::SkyCheck(float Dt){
 static float Wait=0;
 static int Phase=0;
 if(!Ready)return;
 Wait+=Dt;
 if(FParse::Param(FCommandLine::Get(),TEXT("RainReview"))){
  if(Phase==0){
   SetSkyMode(4);Atmosphere();Hide=false;View=0;Phase=1;
  }else if(Phase==1&&Wait>4.6f){
   UE_LOG(LogTemp,Display,TEXT("RAIN_CHECK preset=%d storm=%d flash=%.2f thunder=%.2f wet=%.2f"),Weather,int(Storm),Flash,ThunderDelay,WetGlass);
   if(Weather!=2||Storm||Night||Dusk||Flash>0||ThunderDelay>0||ThunderAge<4.8f||(Flying&&S[8]<1400&&WetGlass<.3f)){
    UE_LOG(LogTemp,Error,TEXT("RAIN_FAILED"));
   }
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(Flying?TEXT("Review/RainFlight14.png"):TEXT("Review/RainMenu14.png"))),false,false);
   Phase=2;
  }else if(Phase==2&&Wait>5.f){if(Flying)View=1;Phase=3;}
  else if(Phase==3&&Wait>6.6f&&Flying){
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review/RainGlass14.png")),false,false);Phase=4;
  }
  if(Wait>7.2f)FPlatformMisc::RequestExit(false);
  return;
 }
 if(Wait<3.85f){
  if(Wait>.12f){
   if(Phase==1&&!Night)SetSkyMode(2);
   if(Phase==2)View=1;
   if(Phase==3&&!Dusk){View=0;SetSkyMode(3);}
   if(Phase==4&&Dusk)SetSkyMode(1);
  }
  return;
 }
 Wait=0;
 const TCHAR* Names[]={TEXT("Day14"),TEXT("Night14"),TEXT("NightCabin14"),TEXT("Dusk14"),TEXT("DayReturn14")};
 if(Phase==5){FPlatformMisc::RequestExit(false);return;}
 auto File=FPaths::ProjectSavedDir()/TEXT("Review")/(FString(Names[Phase])+TEXT(".png"));
 FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(File),false,false);
 UE_LOG(LogTemp,Display,TEXT("LIGHT_CHECK %s night=%.2f sun=%.2f sky=%d"),Names[Phase],NightMix,SunMix,int(StarShader!=nullptr));
 if((Phase==1&&(!StarShader||NightMix<.99f))||(Phase==3&&SunMix<.99f)||(Phase==4&&(SunMix>.01||NightMix>.01))){
  UE_LOG(LogTemp,Error,TEXT("LIGHT_FAILED"));
 }
 Phase++;
}

void AKaanJet::WorldReview(float Dt){
 static float Elapsed=0,Peak=0,Wing=0,CloudPeak=0,Breath=0,Wind=0;
 static int Phase=0;
 static double Initial=0;
 Elapsed+=Dt;
 if(Elapsed>93||Failed||S[15]){
  UE_LOG(LogTemp,Error,TEXT("WORLD_FAIL phase=%d fail=%.0f x=%.0f"),Phase,S[15],S[0]);
  FPlatformMisc::RequestExit(false);return;
 }
 if(!Ready)return;
 float Age=S[11]-Initial;
 auto Shot=[&](const TCHAR* Name){
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review")/(FString(Name)+TEXT(".png"))),false,false);
  UE_LOG(LogTemp,Display,TEXT("WORLD_%s x=%.0f alt=%.0f cloud=%.2f glass=%.2f delay=%.2f/%.2f Hz=%.0f wind=%.2f load=%.2f breath=%.3f"),Name,S[0],S[8],CloudDepth,WetGlass,EchoDelay[0],EchoDelay[1],WhineHz,ValleyWind,S[22],BreathLevel);
  ++Phase;
 };
 if(FParse::Param(FCommandLine::Get(),TEXT("DetailReview"))){
  if(!Phase){Initial=S[11];Hide=true;View=1;Phase=1;return;}
  if(Phase==1&&Age>2.45)Shot(TEXT("Cockpit18"));
  else if(Phase==2){PanelFocus=true;Phase++;}
  else if(Phase==3&&Age>4.1)Shot(TEXT("Panel18"));
  else if(Phase==4){PanelFocus=false;View=4;Orbit=-129;Elevation=3;Range=2440;Phase++;}
  else if(Phase==5&&S[0]>6080)Shot(TEXT("Cascade18"));
  else if(Phase==6){Orbit=-98;Elevation=9;Range=2730;Phase++;}
  else if(Phase==7&&S[0]>6460)Shot(TEXT("Plunge18"));
  else if(Phase==8&&S[0]>6550){UE_LOG(LogTemp,Display,TEXT("DETAIL18_OK"));FPlatformMisc::RequestExit(false);}
  return;
 }
 if(!Phase){
  Initial=S[11];Hide=true;View=0;
  UAudioMixerBlueprintLibrary::StartRecordingOutput(this,66.f);Phase=1;return;
 }
 Peak=FMath::Max(Peak,float(S[22]));Wing=FMath::Max(Wing,WingDensity);
 CloudPeak=FMath::Max(CloudPeak,CloudDepth);Wind=FMath::Max(Wind,ValleyWind);
 Breath=FMath::Max(Breath,BreathLevel);
 if(Valley){
  if(Phase==1&&S[0]>5750)Shot(TEXT("FirstLight"));
  else if(Phase==2&&S[0]>6150)Shot(TEXT("PineFalls"));
  else if(Phase==3){View=1;Storm=true;Weather=2;NextFlash=4;Atmosphere();Phase++;}
  else if(Phase==4&&S[0]>7650)Shot(TEXT("StormGlass"));
  else if(Phase==5){View=0;Phase++;}
  else if(Phase==6&&S[0]>8620)Shot(TEXT("StormRun"));
  else if(Phase==7){Weather=0;Storm=DayCycle=false;Dusk=false;Atmosphere();Phase++;}
  else if(Phase==8&&S[0]>10900)Shot(TEXT("Falls14"));
  else if(Phase==9&&S[0]>12650)Shot(TEXT("Lake14"));
  else if(Phase==10&&S[0]>13900)Shot(TEXT("Basin14"));
 }else{
  if(Phase==1&&CloudDepth>.65)Shot(TEXT("Cloud14"));
  else if(Phase==2&&Age>18)View=1;
  if(Phase==2&&Age>25.4)Shot(TEXT("Climb14"));
  if(Phase==3&&Age>30)Phase=11;
 }
 if(Phase==11){
  UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,Valley?TEXT("Valley14"):TEXT("Cloud14"),TEXT(""));
  UE_LOG(LogTemp,Display,TEXT("WORLD_REPORT valley=%d load=%.2f wing=%.2f cloud=%.2f breath=%.2f echo=%.2f"),int(Valley),Peak,Wing,CloudPeak,Breath,Wind);
  Phase++;Initial=S[11];return;
 }
 if(Phase==12&&Age>1.8){
  if(Breath<.2f||WhineHz<500||(Valley?Wind<.15f:CloudPeak<.6f)){UE_LOG(LogTemp,Error,TEXT("WORLD_INVALID"));}
  else{UE_LOG(LogTemp,Display,TEXT("WORLD_OK"));}
  FPlatformMisc::RequestExit(false);
 }
}

void AKaanJet::RepeatFlight(float Dt){
 static float Duration=0;
 Duration+=Dt;
 if(Duration>110||Failed||S[15]){UE_LOG(LogTemp,Error,TEXT("CYCLE_FAILED step=%d m=%.3f"),CycleStep,S[36]);FPlatformMisc::RequestExit(false);return;}
 if(!Ready)return;
 auto Next=[&](){
  UE_LOG(LogTemp,Display,TEXT("CYCLE_STEP %d t=%.2f M=%.4f TAS=%.1f alt=%.0f roll=%.1f vs=%.1f"),CycleStep,S[11],S[36],S[43]*3.6,S[8],S[5],S[13]);
  CycleAt=S[11];CycleStep++;
 };
 double Age=S[11]-CycleAt;
 switch(CycleStep){
 case 0:UAudioMixerBlueprintLibrary::StartRecordingOutput(this,64.f);Next();break;
 case 1:if(S[36]>1.017){View=10;Next();}break;
 case 2:if(Age>6.6){CycleBrake=true;Next();}break;
 case 3:if(S[36]<.935){CycleBrake=false;Next();}break;
 case 4:if(S[36]>1.017){View=10;Next();}break;
 case 5:if(Age>6.6){View=0;Next();}break;
 case 6:if(Age>2.8)Next();break;
 case 7:if(Age>2.4)Next();break;
 case 8:if(Age>6.4){Next();}break;
 case 9:if(Age>3.5){
  UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("CycleTest"),TEXT(""));
  Next();
 }break;
 case 10:if(Age>1.6){
  if(PassCount==2&&ArrivalCount==2){UE_LOG(LogTemp,Display,TEXT("CYCLE_OK passes=2 arrivals=2"));}
  else{UE_LOG(LogTemp,Error,TEXT("CYCLE_COUNTS %d %d"),PassCount,ArrivalCount);}
  FPlatformMisc::RequestExit(false);
 }break;
 }
}
