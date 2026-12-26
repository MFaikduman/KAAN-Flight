#include "KaanGame.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "Sound/SoundWave.h"
#include "AudioMixerBlueprintLibrary.h"
#include "UnrealClient.h"

void AKaanJet::InitPressure(){
 const TCHAR* Names[]={TEXT("LatchBass"),TEXT("PlumeBass"),TEXT("BurnerLight"),TEXT("PressureWave"),TEXT("AirBuffet")};
 for(int I=0;I<5;I++){
  auto* Wave=LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Flight/%s.%s"),Names[I],Names[I]));
  if(!Wave){UE_LOG(LogTemp,Error,TEXT("Missing pressure audio %s"),Names[I]);continue;}
  auto* A=NewObject<UAudioComponent>(this);
  A->bAutoActivate=false;A->SetupAttachment(RootComponent);A->bAllowSpatialization=false;
  A->SetSound(Wave);A->SetLowPassFilterEnabled(true);A->RegisterComponent();Pulses[I]=A;
 }
}
void AKaanJet::PressureCue(int Index,float Level,float Pitch){
 auto* A=Pulses[Index];
 if(!A||Muted||Freeze||!Flying||S[15]||Master<=0)return;
 if(Index==3&&View==1){if(SonicQA)UE_LOG(LogTemp,Display,TEXT("SONIC_CABIN M=%.5f filtered air only"),S[36]);return;}
 if(SonicQA||ReleaseQA)UE_LOG(LogTemp,Display,TEXT("PRESSURE_EVENT cue=%d sim=%.3f M=%.5f view=%d"),Index,S[11],S[36],View);
 PulseGains[Index]=Level;
 A->SetVolumeMultiplier(Level*Master*(View==1?(Index==0?.82f:.48f):1.f));
 A->SetLowPassFilterFrequency(View==1?580.f:14900.f);A->SetPitchMultiplier(Pitch);A->Play();
}
void AKaanJet::PressureMix(float Dt){
 const float Mach=S[36],Power=S[9];
 const bool Active=Flying&&Ready&&!Failed&&!S[15]&&!Resetting;
 if(!Active||PressureClock>S[11]){
  for(int I=0;I<5;I++)if(Pulses[I]&&PulseGains[I]>0){Pulses[I]->Stop();PulseGains[I]=0;}
  PressureReady=false;Compression=DuckTime=0;PassAge=BurnAge=ChaseAge=99;
  ChasePending=false;
  if(Shroud)Shroud->SetVisibility(false);
  return;
 }
 if(!PressureReady){
  PressureReady=true;PrevMach=Mach;LastThrust=Power;PressureClock=S[11];
  BoomArmed=Mach<1;BurnerArmed=Power<.86f;
 }
 const float StepSec=Freeze?0.f:FMath::Clamp(float(S[11]-PressureClock),0.f,.16f);
 PressureClock=S[11];PassAge+=StepSec;BurnAge+=StepSec;ChaseAge+=StepSec;
 // Optional remote microphone in exterior views. U uses FixedPass's own listener.
 const bool CanMonitor=ChaseAudio&&View!=1&&View!=10&&!Muted&&Master>0;
 if(!CanMonitor){
  ChasePending=false;
  if(ChaseAge<3&&Pulses[3]&&View!=10){Pulses[3]->Stop();PulseGains[3]=0;}
  ChaseAge=99;
 }
 const float Cabin=View==1?1-CanopyPhase:0.f;
 if(!Freeze){
  if(Mach<.998f)BoomArmed=true;
  if(Power<.76f&&BurnAge>2)BurnerArmed=true;
  if(BurnerArmed&&Power>=.865f&&LastThrust<.865f){
   BurnAge=0;BurnerArmed=false;PressureCue(2,.69f,.991f+.022f*FMath::Sin(float(S[11])));
  }
  if(BoomArmed&&PrevMach<1&&Mach>=1&&S[8]>1){
   PassAge=0;BoomArmed=false;++PassCount;
   ChasePending=CanMonitor;
   ChaseDelay=76.f/FMath::Sqrt(401.87f*float(S[25]+273.15));
   UE_LOG(LogTemp,Display,TEXT("SONIC_TRANSITION t=%.3f M=%.5f RH=%.3f mist=%.3f camera=%d monitor=%d muted=%d"),S[11],Mach,LocalRH,Condensed,View,int(CanMonitor),int(Muted));
  }
  if(ChasePending&&PassAge>=ChaseDelay){
   ChasePending=false;
   if(Pulses[3]){
    PressureCue(3,.99f,.98f);
    ChaseAge=0;++ChaseCount;
    UE_LOG(LogTemp,Display,TEXT("SONIC_MONITOR t=%.3f M=%.5f camera=%d count=%d"),S[11],Mach,View,ChaseCount);
   }
  }
  PrevMach=Mach;LastThrust=Power;
  Compression=Transonic*(.81f+.19f*AirLoad);
  DuckTime=.35f*FMath::Exp(-BurnAge*4);
  if(ChasePending||ChaseAge<1.25f)DuckTime=FMath::Max(DuckTime,1.32f*(1.f-FMath::SmoothStep(.14f,1.25f,ChaseAge<1.25f?ChaseAge:0.f)));
 }
 // In the cabin, briefly swell the low-frequency airflow, then let it settle.
 const float Surge=Cabin*FMath::SmoothStep(0.f,.07f,PassAge)*(1.f-FMath::SmoothStep(.12f,.60f,PassAge));
 const float Shake=.24f*Compression+.144f*AirRoar+.19f*FMath::Max(0.f,AirPush)+.114f*AirLoad+.11f*PassBy+.89f*Surge;
 auto* Loop=Pulses[4];
 if(Loop&&!Freeze&&!Muted){
  PulseGains[4]=FMath::FInterpTo(PulseGains[4],Shake,Dt,7.f+17.f*Surge);
  if(PulseGains[4]>.002f&&!Loop->IsPlaying()){Loop->SetVolumeMultiplier(.001f);Loop->Play();}
  if(PulseGains[4]<=.002f&&Loop->IsPlaying())Loop->Stop();
  Loop->SetPitchMultiplier(.73f+.22f*Compression+.21f*AirRoar+.085f*AirPush-.24f*Surge);
 }
 for(int I=0;I<5;I++){
  auto* A=Pulses[I];if(!A||PulseGains[I]<=0)continue;
  if(Muted||Master<=0||(I==3&&View==1)){A->Stop();PulseGains[I]=0;continue;}
  A->SetPaused(Freeze);if(Freeze)continue;
  if(I<4&&!A->IsPlaying()){PulseGains[I]=0;continue;}
  float Target=PulseGains[I]*Master*(I==3?1.f:ObserverGain)*(1-Cabin*(I==0?.18f:I==4?.26f:.52f));
  A->SetVolumeMultiplier(FMath::FInterpTo(A->VolumeMultiplier,Target,Dt,19.f));
  A->SetLowPassFilterFrequency(FMath::Lerp(14900.f,I==4?1090.f:580.f,Cabin));
 }
 Condensation(Condensed);
}

// Sparse billboards form a transient moisture veil around the wing roots.
void AKaanJet::Condensation(float Density){
 if(Density<.012f||View==1){
  if(Shroud)Shroud->SetVisibility(false);
  return;
 }
 if(!Shroud){
  Shroud=NewObject<UProceduralMeshComponent>(this);Shroud->SetupAttachment(RootComponent);
  Shroud->SetCollisionEnabled(ECollisionEnabled::NoCollision);Shroud->SetCastShadow(false);Shroud->RegisterComponent();
  Shroud->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flight/CloudVeil.CloudVeil")));
 }
 bool Build=Shroud->GetNumSections()==0;
 const auto L=GetActorTransform();
 FVector A=L.InverseTransformVectorNoScale(Cam->GetRightVector());
 FVector B=L.InverseTransformVectorNoScale(Cam->GetUpVector());
 FVector Normal=FVector::CrossProduct(B,A);
 TArray<FVector> V,N;TArray<FVector2D> UV;TArray<FLinearColor> Colors;TArray<int32> Tri;
 float Time=FMath::Fmod(float(S[11]),600.f);
 for(int I=0;I<276;I++){
  float Angle=I*2.399963f;
  float U=FMath::Frac(.75487767f*I+1.f);
  float R=(104+U*607)*(1+.062f*FMath::Sin(3*Angle+Time*8)+.04f*FMath::Sin(I*32.f+Time*12));
  float Size=(91+104*U)*(1+.17f*FMath::Cos(I*7.43f+Time*8));
  FVector P(160-621*U+23*FMath::Sin(Angle*6+Time*5)-59*FMath::Sin(PI*U),R*FMath::Sin(Angle),R*.64*FMath::Cos(Angle));
  FVector Right=A*Size,Up=B*Size;
  V.Append({P-Right-Up,P+Right-Up,P+Right+Up,P-Right+Up});UV.Append({{0,0},{1,0},{1,1},{0,1}});
  float Weight=Density*(.026f+.166f*FMath::Sin(PI*U))*(.83f+.17f*FMath::Cos(I+Time*7));
  float Exposure=1.f-.935f*NightMix;
  for(int J=0;J<4;J++){N.Add(Normal);Colors.Emplace((.99f+.18f*SunMix)*Exposure,(.994f-.10f*SunMix)*Exposure,(1.04f-.30f*SunMix)*Exposure,Weight*(1-.49f*NightMix));}
  int K=I*4;if(Build)Tri.Append({K,K+1,K+2,K,K+2,K+3});
 }
 if(Build)Shroud->CreateMeshSection_LinearColor(0,V,Tri,N,UV,Colors,TArray<FProcMeshTangent>(),false);
 else Shroud->UpdateMeshSection_LinearColor(0,V,N,UV,Colors,TArray<FProcMeshTangent>());
 Shroud->SetVisibility(true);
}

void AKaanJet::SonicReview(float Dt){
 static float Elapsed=0,Wait=0;
 static int Stage=0;
 Elapsed+=Dt;
 if(Elapsed>64||Failed||S[15]){
  UE_LOG(LogTemp,Error,TEXT("SONIC_FAIL stage=%d Mach=%.3f"),Stage,S[36]);FPlatformMisc::RequestExit(false);return;
 }
 if(!Ready)return;
 const bool Record=!FParse::Param(FCommandLine::Get(),TEXT("nosound"));
 const bool Film=FParse::Param(FCommandLine::Get(),TEXT("SonicFilm"));
 if(Film){
  static int Shot=0;
  Hide=true;
  if(S[11]<108.5)View=1;
  else if(S[11]<115.2)View=0;
  else if(Stage<=3){View=4;Orbit=125;Elevation=10;Range=2420;}
  if((S[11]>=103&&S[11]<111)||(S[11]>116.2&&Stage<6)){
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("SonicCapture")/FString::Printf(TEXT("frame_%04d.png"),Shot++)),false,false);
  }
 }
 switch(Stage){
 case 0:
  if(SonicStart)View=1;
  if(FParse::Param(FCommandLine::Get(),TEXT("DryAir")))Weather=1;
  if(Record)UAudioMixerBlueprintLibrary::StartRecordingOutput(this,48.f);
  Stage=SonicStart||Film?2:1;break;
 case 1:if(S[11]>101.5){PlayShow();Stage++;}break;
 case 2:if(S[36]>.9985){
  if(!Film)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/(SonicStart?TEXT("Review/MachCabin.png"):TEXT("Review/Mach.png"))),false,false);
  Stage++;
 }break;
 case 3:if(PassAge>1.5&&PassAge<4){
  if(!SonicStart)View=10;
  Stage++;}break;
 case 4:if(!SonicStart&&!Passed&&PreviousEye==10&&FVector::Distance(WatchPoint,GetActorLocation())<10200){
  if(!Film)FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review/Flyby.png")),false,false);
  Stage++;
 }else if(SonicStart||Passed)Stage++;break;
 case 5:if((SonicStart&&PassAge>3)||(!SonicStart&&PassAge>7.3)){
  if(!SonicStart&&!WaveHeard)UE_LOG(LogTemp,Error,TEXT("SONIC_MISSED"));
  if(Record)UAudioMixerBlueprintLibrary::StopRecordingOutput(this,EAudioRecordingExportType::WavFile,SonicStart?TEXT("SonicCabin"):TEXT("SonicTest"),TEXT(""));
  Stage++;
 }break;
 case 6:Wait+=Dt;if(Wait>2){
  UE_LOG(LogTemp,Display,TEXT("SONIC_OK sim=%.2f M=%.4f"),S[11],S[36]);FPlatformMisc::RequestExit(false);
 }break;
 }
}
