#include "KaanGame.h"
#include "Components/AudioComponent.h"
#include "Camera/CameraComponent.h"
#include "Sound/SoundWave.h"
#include "Sound/SoundAttenuation.h"
#include "AudioMixerBlueprintLibrary.h"
#include "UnrealClient.h"

void AKaanJet::InitReleaseAudio(){
 const TCHAR* Names[]={TEXT("DoorDrive"),TEXT("Detach"),TEXT("SparkJet"),TEXT("FlyRush")};
 for(int I=0;I<4;I++){
  auto* Sound=LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Flight/%s.%s"),Names[I],Names[I]));
  if(!Sound){UE_LOG(LogTemp,Error,TEXT("Release sound missing: %s"),Names[I]);continue;}
  auto* Voice=NewObject<UAudioComponent>(this);
  Voice->bAutoActivate=false;Voice->SetupAttachment(RootComponent);
  Voice->SetSound(Sound);Voice->SetLowPassFilterEnabled(true);
  if(I==3){
   // Mono source follows the animated mesh. Distance and filtering are mixed below.
   FSoundAttenuationSettings Spatial;
   Spatial.bSpatialize=true;Spatial.bAttenuate=false;Spatial.bAttenuateWithLPF=false;
   Spatial.bEnableOcclusion=false;Spatial.bEnableReverbSend=false;
   Voice->bAllowSpatialization=true;Voice->AdjustAttenuation(Spatial);
  }else Voice->bAllowSpatialization=false;
  Voice->RegisterComponent();ReleaseVoices[I]=Voice;
 }
}
void AKaanJet::TriggerRelease(int Index,float Gain,float Pitch){
 auto* Voice=ReleaseVoices[Index];if(!Voice||Freeze||Muted)return;
 ReleaseGains[Index]=Gain;
 if(Index==3)Voice->SetRelativeLocation(ShowPos);
 Voice->SetPitchMultiplier(Pitch);
 Voice->SetLowPassFilterFrequency(View==1?2190.f:18000.f);
 Voice->SetVolumeMultiplier(Gain*Master*(View==1?.55f:1.f));Voice->Play();
 if(ReleaseQA)UE_LOG(LogTemp,Display,TEXT("RELEASE_EVENT cue=%d side=%d t=%.3f view=%d"),Index,Used,ShowTime,View);
}
void AKaanJet::MixRelease(float Delta){
 if(!Freeze){
  float Target=ShowTime>=0?FMath::SmoothStep(1.15f,1.44f,ShowTime)*(1.f-FMath::SmoothStep(2.88f,4.1f,ShowTime)):0.f;
  FocusMix=FMath::FInterpTo(FocusMix,Target,Delta,Target>FocusMix?17.f:5.f);
 }
 const float Cabin=View==1?1.f-CanopyPhase:0.f;
 for(int I=0;I<4;I++){
  auto* Voice=ReleaseVoices[I];if(!Voice||ReleaseGains[I]<=0)continue;
  if(!Flying||Muted||S[15]){Voice->Stop();ReleaseGains[I]=0;continue;}
  Voice->SetPaused(Freeze);if(Freeze)continue;
  float Gain=ReleaseGains[I]*Master*(1-Cabin*(I<2?.21f:.48f));
  float Filter=FMath::Lerp(17900.f,I<2?3620.f:1810.f,Cabin);
  if(I==3){
   if(ShowTime>=2.42f)Voice->SetRelativeLocation(ShowPos);
   float Distance=FVector::Distance(Cam->GetComponentLocation(),Voice->GetComponentLocation())*.01;
   float Far=FMath::SmoothStep(10.f,88.f,Distance);
   float Depart=ShowTime<0?1.f:FMath::SmoothStep(2.58f,4.23f,ShowTime);
   Gain*=(1-.58f*Far)*(1-.48f*Depart);
   Filter*=1-.58f*Far;
   Voice->SetPitchMultiplier(1.045f-.12f*Depart-.068f*Far);
  }
  Voice->SetLowPassFilterFrequency(Filter);
  Voice->SetVolumeMultiplier(FMath::FInterpTo(Voice->VolumeMultiplier,Gain,Delta,16.f));
 }
}
void AKaanJet::ToggleWide(){
 WideLens=!WideLens;Notice=1.7f;Alert=WideLens?TEXT("Geniş açı"):TEXT("Normal açı");
}
void AKaanJet::Panoramic(float Delta){
 WideAmount=FMath::FInterpConstantTo(WideAmount,WideLens?1.f:0.f,Delta,2.66f);
 if(WideAmount<=0)return;
 float Add=View==1?17.f*(1-ZoomPanel):View==8?26.f:View==9?20.f:View==0?30.f:23.f;
 float Base=Cam->FieldOfView;
 Cam->SetFieldOfView(FMath::Min(117.f,Base+Add*FMath::SmoothStep(0.f,1.f,WideAmount)));
}

void AKaanJet::ReviewRelease(float Delta){
 static float Elapsed=0,StageT=0;
 static int Phase=0;
 Elapsed+=Delta;
 if(Elapsed>34||Failed||S[15]){UE_LOG(LogTemp,Error,TEXT("RELEASE_REVIEW_FAIL stage=%d"),Phase);FPlatformMisc::RequestExit(false);return;}
 if(!Ready)return;
 StageT+=Delta;
 auto Next=[&](){Phase++;StageT=0;};
 auto Shot=[&](const TCHAR* Name){
  UE_LOG(LogTemp,Display,TEXT("RELEASE_SHOT %s camera=%d fov=%.1f"),Name,View,Cam->FieldOfView);
  FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review")/(FString(Name)+TEXT(".png"))),false,false);
  Next();
 };
 Hide=true;
 switch(Phase){
 case 0:if(StageT>1.65)Shot(TEXT("OriginalFov"));break;
 case 1:ToggleWide();Next();break;
 case 2:if(StageT>.78)Shot(TEXT("WideFov"));break;
 case 3:UAudioMixerBlueprintLibrary::StartRecordingOutput(this,13.f);Next();break;
 case 4:if(StageT>.45){PlayShow();Next();}break;
 case 5:if(ShowTime>1.9)Shot(TEXT("WideBay"));break;
 case 6:if(ShowTime>2.98)Shot(TEXT("WideRelease"));break;
 case 7:if(ShowTime>3.72)Shot(TEXT("WideFollow"));break;
 case 8:if(Used==1&&ShowTime<0){if(View!=0||!WideLens)UE_LOG(LogTemp,Error,TEXT("WideLens return failed"));View=1;ShowCam=false;Next();}break;
 case 9:if(StageT>1.1){PlayShow();Next();}break;
 case 10:if(ShowTime>1.02)Shot(TEXT("WidePit"));break;
 case 11:if(Used==2&&ShowTime<0){Next();}break;
 case 12:if(StageT>.72){
   UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,TEXT("ReleaseReview"),TEXT(""));
   ToggleWide();View=0;Next();
  }break;
 case 13:if(StageT>1.6){
   UE_LOG(LogTemp,Display,TEXT("RELEASE_REVIEW_OK count=%d FOV=%.1f"),Used,Cam->FieldOfView);
   FPlatformMisc::RequestExit(false);
  }break;
 }
}
