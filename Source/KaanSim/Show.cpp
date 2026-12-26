#include "KaanGame.h"
#include "Components/AudioComponent.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInterface.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"

// Local animation player. The curves are authored in the GLB and played once per side.
void AKaanJet::SetupShow(){
 TArray<uint8> Bytes;
 if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Airframe/Show.bin")))||Bytes.Num()<72||Bytes.Num()%36)return;
 Frames.SetNumUninitialized(Bytes.Num()/4);FMemory::Memcpy(Frames.GetData(),Bytes.GetData(),Bytes.Num());
 for(auto& P:Parts)for(int I=0;I<2;I++){
  const FString Side=I==0?TEXT("R"):TEXT("L");
  if(P.Id==FString(TEXT("BAY_Door_"))+Side)Door[I]=P.C;
  if(P.Id==FString(TEXT("BAY_Gokdogan_"))+Side)StoreMesh[I]=P.C;
 }
 for(int I=0;I<2;I++)if(!Door[I]||!StoreMesh[I]){Frames.Reset();return;}
 auto NewFX=[this](const TCHAR* Path){
  auto* Obj=NewObject<UProceduralMeshComponent>(this);
  Obj->SetupAttachment(RootComponent);Obj->SetCastShadow(false);
  Obj->SetCollisionEnabled(ECollisionEnabled::NoCollision);Obj->RegisterComponent();
  Obj->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,Path));
  Obj->SetVisibility(false);return Obj;
 };
 Exhaust=NewFX(TEXT("/Game/Flight/Lights.Lights"));Trail=NewFX(TEXT("/Game/Flight/Vapor.Vapor"));
 TArray<FVector> Vert,N;TArray<int32> Tr;TArray<FLinearColor> Col;
 for(int I=0;I<=20;I++)for(int J=0;J<18;J++){
  float U=I/20.f,A=J*PI/9,Rad=(1-U)*(7+3*FMath::Sin(5*PI*U)+.65f*FMath::Cos(7*A));
  N.Emplace(0,FMath::Sin(A),FMath::Cos(A));Vert.Add(N.Last()*Rad+FVector(-183*U,0,0));
  Col.Add(FMath::Lerp(FLinearColor(1,.57,.22),FLinearColor(.14,.021,.001),U));
  if(I){int K=18*(I-1)+J,L=18*(I-1)+(J+1)%18;Tr.Append({K,K+18,L,L,K+18,L+18});}
 }
 Exhaust->CreateMeshSection_LinearColor(0,Vert,Tr,N,TArray<FVector2D>(),Col,TArray<FProcMeshTangent>(),false);
 UE_LOG(LogTemp,Display,TEXT("V12 SHOW frames=%d"),Frames.Num()/9);
}
void AKaanJet::PlayShow(){
 if(ShowTime>=0)return;
 Notice=2.2f;
 if(Frames.IsEmpty()){Alert=TEXT("Animasyon yüklenemedi");return;}
 if(S[24]||!Flying||S[8]<60||S[10]<.99||S[15]||Freeze){
  Alert=TEXT("Uçuşta, 60 m üzerinde ve takımlar kapalıyken kullan");return;
 }
 if(Used>=2){Alert=TEXT("Gösterim tamamlandı   /   R   Yeniden başlat");return;}
 ShowTime=0;ShowFollow=ShowCam;ReturnView=View;
 if(ShowFollow)View=8;
 Alert=Used==0?TEXT("Sağ bölme açılıyor"):TEXT("Sol bölme açılıyor");
 TriggerRelease(0,.7f,Used?.975f:1.f);
}
void AKaanJet::RunShow(float Dt){
 if(Frames.IsEmpty())return;
 if(Resetting||(!Flying&&(Used||ShowTime>=0))){
  if(ShowFollow)View=ReturnView;
  Used=0;ShowTime=-1;ShowFollow=false;
  for(int I=0;I<2;I++){
   Door[I]->SetRelativeRotation(FQuat::Identity);StoreMesh[I]->SetVisibility(true);
   int K=2+4*I;StoreMesh[I]->SetRelativeLocation(FVector(Frames[K],Frames[K+1],Frames[K+2]));
  }
  Exhaust->SetVisibility(false);Trail->SetVisibility(false);return;
 }
 if(ShowTime<0||Freeze)return;
 if(View!=8)ShowFollow=false;
 float Prev=ShowTime;
 ShowTime=FMath::Min(ShowTime+FMath::Min(.1f,Dt),Frames[Frames.Num()-9]);
 auto Sample=[&](float Time,int Col){
  int Last=Frames.Num()/9-1;
  int K=FMath::Clamp(int(Time/Frames[Last*9]*Last),0,Last-1)*9;
  while(K>0&&Frames[K]>Time)K-=9;
  while(K<(Last-1)*9&&Frames[K+9]<Time)K+=9;
  float A=FMath::Clamp((Time-Frames[K])/(Frames[K+9]-Frames[K]),0.f,1.f);
  return FMath::Lerp(Frames[K+Col],Frames[K+9+Col],A);
 };
 for(int I=0;I<2;I++)Door[I]->SetRelativeRotation(FQuat(FVector::ForwardVector,Sample(ShowTime,1+4*I)));
 auto Pos=[&](float T){int J=2+4*Used;return FVector(Sample(T,J),Sample(T,J+1),Sample(T,J+2));};
 ShowPos=Pos(ShowTime);StoreMesh[Used]->SetRelativeLocation(ShowPos);
 if(Prev<1.43&&ShowTime>=1.43){TriggerRelease(1,.79f,Used?.96f:1.f);PressureCue(0,.67f,Used?.965f:1.f);}
 if(Prev<2.42&&ShowTime>=2.42){PressureCue(1,.85f,Used?1.025f:1.f);TriggerRelease(2,.87f,Used?1.02f:1.f);TriggerRelease(3,.98f,1.f);Alert=TEXT("Gökdoğan   /   Ayrılma");Notice=1.55f;}
 if(Prev<2.82&&ShowTime>=2.82)TriggerRelease(0,.36f,1.14f);
 if(Prev<3.78&&ShowTime>=3.78)Cue(9,.21f,1.06f);
 bool Lit=ShowTime>=2.42;
 Exhaust->SetVisibility(Lit);Trail->SetVisibility(Lit);
 if(Lit){
  Exhaust->SetRelativeLocation(ShowPos-FVector(175,0,0));
  Exhaust->SetRelativeScale3D(FVector((1.1+.09*FMath::Sin(ShowTime*89))*FMath::SmoothStep(2.42f,2.56f,ShowTime),1,1));
  TArray<FVector> V,N;TArray<FLinearColor> C;TArray<int32> Idx;
  for(int I=0;I<=46;I++){
   float U=I/46.f,T=FMath::Lerp(ShowTime,FMath::Max(2.42f,ShowTime-.84f),U);
   FVector Center=Pos(T)-FVector(222+U*311,4*U*FMath::Cos(6*T),6*U*FMath::Sin(21*T));
   for(int J=0;J<10;J++){
    float A=J*PI/5;N.Emplace(0,FMath::Cos(A),FMath::Sin(A));
    V.Add(Center+N.Last()*(4+26*U)*(1+.24*FMath::Cos(34*T+3*A)+.18*FMath::Sin(42*T+A)));
    C.Emplace(.68f,.72f,.77f,.125f*FMath::Square(1-U)*FMath::SmoothStep(2.42f,2.8f,ShowTime));
    if(I){int K=10*(I-1)+J,L=10*(I-1)+(J+1)%10;Idx.Append({K,K+10,L,L,K+10,L+10});}
   }
  }
  if(!Trail->GetNumSections())Trail->CreateMeshSection_LinearColor(0,V,Idx,N,TArray<FVector2D>(),C,TArray<FProcMeshTangent>(),false);
  else Trail->UpdateMeshSection_LinearColor(0,V,N,TArray<FVector2D>(),C,TArray<FProcMeshTangent>());
 }
 if(ShowTime>=Frames[Frames.Num()-9]){
  Exhaust->SetVisibility(false);Trail->SetVisibility(false);
  StoreMesh[Used++]->SetVisibility(false);ShowTime=-1;
  if(ShowFollow)View=ReturnView;
  ShowFollow=false;
  UE_LOG(LogTemp,Display,TEXT("V12 SHOW completed %d closed=%.4f"),Used,Door[0]->GetRelativeRotation().Roll);
 }
}
void AKaanJet::Cue(int32 Index,float Volume,float Pitch){
 if(!Audio.IsValidIndex(Index)||Muted||Freeze)return;
 UE_LOG(LogTemp,Display,TEXT("V12 FX index=%d time=%.2f gear=%.2f"),Index,S[11],S[10]);
 auto* A=Audio[Index];A->SetVolumeMultiplier(Volume*Master*(View==1?.65:1.));A->SetPitchMultiplier(Pitch);A->Play();
}
void AKaanJet::AudioMix(float Dt){
 if(!Freeze)Notice=FMath::Max(0.f,Notice-Dt);
 float P=S[9],Flow=FMath::Clamp(float(S[6])/270.f,0.f,1.35f);
 float Cabin=View==1?1:0,Sealed=Cabin*(1-CanopyPhase);
 float Roll=FMath::SmoothStep(0.,20.,S[7])*(1-FMath::SmoothStep(.05,.55,S[8]));
 if(!Freeze)Spool=FMath::FInterpTo(Spool,P,Dt,P>Spool?2.4:1.8);
 float Buffet=.095f*FMath::SmoothStep(8.,18.,FMath::Abs(S[21]))*Flow;
 float Hot=FMath::SmoothStep(.3f,1.f,Spool),Outside=1-.55f*Sealed;
 float Rush=.37f*FMath::SmoothStep(100.,562.,S[6])+.63f*AirRoar;
 float Push=FMath::Max(0.f,AirPush);
 float GForce=FMath::SmoothStep(1.6,6.8,FMath::Abs(S[22]));
 const float Vertical=FMath::Clamp(float(S[13]/FMath::Max(90.,S[43])),-1.f,1.f);
 const float Down=FMath::Max(-Vertical,0.f),Up=FMath::Max(Vertical,0.f);
 const float Slip=FMath::Min(1.f,float(FMath::Abs(S[17])+.64*FMath::Abs(S[19])));
 const float Strain=.68f*AirLoad+.32f*FMath::SmoothStep(4.f,15.f,float(FMath::Abs(S[21])));
 const float Thin=1.f-.27f*UpperAir;
 float Slice=Rush*(.32f+.15f*Down+.096f*Slip+.15f*Strain+.20f*Compression+.108f*GForce+.39f*PassBy+.095f*VaporMix+.21f*Push+.052f*FMath::Sin(S[11]*4.24)*Compression)*(1-.42f*Sealed)*Thin;
 FieldBlend=FMath::FInterpConstantTo(FieldBlend,FieldAudio?1.f:0.f,Dt,2.1f);
 const float RealMix=FieldBlend*FMath::SmoothStep(.33f,.96f,Spool);
 float Gains[]={.10f+.28f*Spool,.086f+.26f*Spool,.019f+.119f*Flow+.187f*AirRoar,.035f+.29f*Cabin,Roll*.38f,Weather==2?float(.19*(.22+.78*FMath::SmoothStep(-147.,-125.,S[0]))*(1-FMath::SmoothStep(1280.,1650.,S[8]))):0.f,0,Buffet+.135f*float(S[23])+.06f*Flow+.12f*FMath::Clamp(float(FMath::Abs(S[22]-1)),0.f,1.f),0,0,0,.05f+.55f*Hot+.126f*Push,Slice,RealMix*(.44f+.06f*Push+.048f*Compression)};
 if(SonicQA&&FieldAudio&&FieldBlend>=1.f){static bool Logged=false;if(!Logged){Logged=true;UE_LOG(LogTemp,Display,TEXT("SONIC_FIELD blend=%.2f gain=%.3f"),FieldBlend,Gains[13]);}}
 for(int I=0;I<Audio.Num();I++){
  auto* A=Audio[I];
  if(I==6||(I>=8&&I<=10)){if(Muted)A->Stop();else A->SetPaused(Freeze);continue;}
  bool Engine=I<2||I==11||I==13;
  if(I==2)Gains[I]*=Thin*(1+.23f*Down+.14f*Strain+.38f*ValleyWind+.17f*StormBlend);
  if(I==7)Gains[I]+=.09f*Strain+.065f*Slip;
  if(Engine)Gains[I]*=(1.f+.095f*Up*Hot-.06f*Down);
  if(I==13&&RealMix<.0001f&&A->VolumeMultiplier<=.0015f){if(A->IsPlaying())A->Stop();continue;}
  if(I<2||I==11)Gains[I]*=1.f-RealMix*(I==1?.76f:I==0?.50f:.29f);
  float Goal=Muted||Freeze?0:Master*ObserverGain*(1.f-.32f*FocusMix)*(1.f-.38f*DuckTime)*Gains[I]*(Engine?Outside:I==2?1-.48f*Sealed:1);
  if(I==2&&View==10&&!Muted&&!Freeze)Goal=FMath::Max(Goal,.075f*Master);
  if(Goal>.003f&&!A->IsPlaying())A->Play();
  A->SetVolumeMultiplier(FMath::FInterpTo(A->VolumeMultiplier,Goal,Dt,Muted?42:View==10?(WaveHeard?31:11):7));
  if(Engine){
   if(I==13)A->SetPitchMultiplier(ObserverPitch*(.946f+.058f*Spool+.02f*Push));
   else A->SetPitchMultiplier(ObserverPitch*(I==11?.88+.17*Spool+.047*Push:(I==1?.73+.64*Spool:.81+.37*Spool)));
   A->SetLowPassFilterEnabled(true);A->SetLowPassFilterFrequency(FMath::Lerp(16200.f,1320.f,Sealed));
  }
  if(I==12){
   A->SetPitchMultiplier(ObserverPitch*(.68f+.56f*Rush+.141f*PassBy+.067f*GForce+.085f*Push+.086f*Down+.063f*Slip+.09f*Compression));
   A->SetLowPassFilterEnabled(true);A->SetLowPassFilterFrequency((7400.f+9100.f*AirRoar)*(1-.68f*Sealed));
  }
  if(I==4)A->SetPitchMultiplier(.7+.53*Flow);
  if(I==2)A->SetPitchMultiplier(View==10?.78:ObserverPitch*(.72+.24*Flow+.21*AirRoar+.09*Down-.045*Up));
 }
 if(!Freeze&&Flying){
  if((LastGear==0&&S[10]>0)||(LastGear==1&&S[10]<1))Cue(6,.36,.75);
  if(LastGear>0&&LastGear<1&&(S[10]==1||S[10]==0)){Cue(9,.39,.77);PressureCue(0,.215f,.805f);}
  if(LastBrake==0&&S[23]>0)Cue(8,.17,.89);
 }
 LastGear=S[10];LastBrake=S[23];
 bool Moving=LastPhase!=CanopyPhase;
 if(Moving&&!WasMoving)Cue(6,.32,.83);
 if(Moving&&(CanopyPhase==0||CanopyPhase==1))Cue(9,.35,.92);
 LastPhase=CanopyPhase;WasMoving=Moving;
 if(LastAltitude>.06&&S[8]<=.06&&S[10]<.05&&Flying&&!S[15]){Cue(8,.31,.69);PressureCue(0,.18f+.24f*FMath::SmoothStep(.4f,4.f,float(-S[13])),.74f);}
 LastAltitude=S[8];
}
