#include "KaanGame.h"
#include "Components/SkyLightComponent.h"
#include "UnrealClient.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/CanvasRenderTarget2D.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformProcess.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/FileHelper.h"
#include "ProceduralMeshComponent.h"
#include "Serialization/MemoryReader.h"
#include "Sound/SoundWave.h"
#include "Materials/MaterialInterface.h"

AKaanJet::AKaanJet(){
 PrimaryActorTick.bCanEverTick=true;
 SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Aircraft")));
 Cam=CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));Cam->SetupAttachment(RootComponent);
 Cam->SetAbsolute(true,true,false);Cam->bUsePawnControlRotation=false;
 Cam->PostProcessSettings.bOverride_AutoExposureBias=true;Cam->PostProcessSettings.AutoExposureBias=-.24f;
 auto& PP=Cam->PostProcessSettings;
 PP.bOverride_VignetteIntensity=true;PP.VignetteIntensity=.245;
 PP.bOverride_MotionBlurTargetFPS=true;PP.MotionBlurTargetFPS=60;
 PP.bOverride_MotionBlurMax=true;PP.MotionBlurMax=2.8f;
 PP.bOverride_FilmSlope=true;PP.FilmSlope=.86f;
 PP.bOverride_FilmToe=true;PP.FilmToe=.49f;
 PP.bOverride_FilmShoulder=true;PP.FilmShoulder=.315f;
 PP.bOverride_FilmGrainIntensity=true;PP.FilmGrainIntensity=.075f;
 PP.bOverride_MotionBlurAmount=true;PP.MotionBlurAmount=.19;
 PP.bOverride_BloomIntensity=true;PP.BloomIntensity=.27;
 PP.bOverride_ColorContrast=true;PP.ColorContrast=FVector4(1.035,1.038,1.04,1);
 PP.bOverride_ColorSaturation=true;PP.ColorSaturation=FVector4(.967,.96,.966,1);
 AutoPossessPlayer=EAutoReceiveInput::Player0;
}
void AKaanJet::Model(){
 TArray<uint8> Bytes;
 if(!FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("Airframe/Jet.bin")))){Failed=true;return;}
 FMemoryReader Ar(Bytes);
 auto I=[&](){int32 V;Ar<<V;return V;};
 auto F=[&](){float V;Ar<<V;return V;};
 auto V3=[&](){float X=F(),Y=F(),Z=F();return FVector(X,Y,Z);};
 if(I()!=5701){Failed=true;return;}
 int32 N=I(),Total=0;
 auto Control=[this](FVector Pivot){
  auto* Mesh=NewObject<UProceduralMeshComponent>(this);
  Mesh->SetupAttachment(RootComponent);Mesh->SetRelativeLocation(Pivot);
  Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->RegisterComponent();
  return Mesh;
 };
 Stick=Control({568,31,45.3});ThrustLever=Control({567,-32,40});
 TMap<int32,UMaterialInterface*> Mats;
 auto* Paint=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flight/PanelAlloy.PanelAlloy"));
 auto* HandGrip=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flight/Grip17.Grip17"));
 auto* Hardware=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flight/CabinMetal.CabinMetal"));
 auto Tint=[](int Id){
  if(Id==6)return FLinearColor(.183,.195,.193);
  if(Id==23)return FLinearColor(.39,.022,.009);
  if(Id==26)return FLinearColor(.372,.368,.324);
  if(Id==5)return FLinearColor(.046,.055,.059);
  if(Id==9)return FLinearColor(.048,.051,.052);
  return FLinearColor(.015,.019,.022);
 };
 // Cabin-only UVs in local space. Keep paint fixed on the moving controls.
 auto GrainUV=[](FVector P,FVector Normal){
  const FVector A=Normal.GetAbs();
  if(A.Z>A.X&&A.Z>A.Y)return FVector2D(P.X,P.Y)/8.;
  return FVector2D(A.X>A.Y?P.Y:P.X,-P.Z)/8.;
 };
 int Interior=0;
 for(int32 J=0;J<N;++J){
  int32 Parent=I();char Label[65]={};Ar.Serialize(Label,64);
  FVector Location=V3(),Axis=V3();float Travel=F();int32 Count=I();
  UProceduralMeshComponent* M=NewObject<UProceduralMeshComponent>(this);
  M->SetMobility(EComponentMobility::Movable);
  M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  M->SetupAttachment(Parent<0?RootComponent.Get():Parts[Parent].C);
  M->SetRelativeLocation(Location);M->RegisterComponent();
  Parts.Add({M,FString(UTF8_TO_TCHAR(Label)),Axis,Travel});
  for(int32 K=0;K<Count;++K){
   int32 Mat=I(),Num=I(),Ind=I();
   TArray<FVector> Pos,Norm;TArray<FVector2D> UV;TArray<FLinearColor> Col;
   TArray<FProcMeshTangent> Tan;TArray<int32> Tr;
   for(int32 L=0;L<Num;++L){
    Pos.Add(V3());Norm.Add(V3());float U=F(),V=F();UV.Emplace(U,V);
    FVector C=V3(),T=V3();Col.Emplace(C.X,C.Y,C.Z,1);Tan.Emplace(T,F()<0);
   }
   // Set the screen below the overhanging key strip and retain its original rake.
   if(Mat==28&&Pos.Num()==4){
    for(auto& Pt:Pos)if(Pt.Z>35){Pt.Z-=2.18;Pt.X-=.253;}
   }
   Tr.SetNumUninitialized(Ind);Ar.Serialize(Tr.GetData(),Ind*4);Total+=Ind/3;
   // Detach the two handles inside this GLB, preserving UVs and material splits.
   if(Parts.Last().Id==TEXT("Mesh_KAAN_P1")&&(Mat==1||Mat==5||Mat==6||Mat==23||Mat==26)){
    for(int Hand:{-1,1}){
     auto* Lever=Hand<0?Stick:ThrustLever;
     auto Inside=[&](FVector P){return P.X>564&&P.X<580&&Hand*P.Y>26.5&&Hand*P.Y<36.49&&P.Z>39&&P.Z<71;};
     TArray<int32> Keep,Sel;TArray<FVector> Pt,Nm;TArray<FProcMeshTangent> Tg;TArray<FVector2D> Tex;TArray<FLinearColor> Shade;
     for(int T=0;T<Tr.Num();T+=3){
      if(Inside(Pos[Tr[T]])&&Inside(Pos[Tr[T+1]])&&Inside(Pos[Tr[T+2]])){
       for(int Id:{Tr[T],Tr[T+2],Tr[T+1]}){
        FVector Flip(1,-1,1);
        Pt.Add(Pos[Id]*Flip-Lever->GetRelativeLocation());Nm.Add(Norm[Id]*Flip);
        Tex.Add(GrainUV(Pos[Id],Norm[Id]));Shade.Add(Tint(Mat));Tg.Emplace(Tan[Id].TangentX*Flip,!Tan[Id].bFlipTangentY);Sel.Add(Sel.Num());
       }
      }else Keep.Append({Tr[T],Tr[T+1],Tr[T+2]});
     }
     if(Pt.Num()){
      int Section=Lever->GetNumSections();
      Lever->CreateMeshSection_LinearColor(Section,Pt,Sel,Nm,Tex,Shade,Tg,false);
      Lever->SetMaterial(Section,Mat==6?Hardware:HandGrip);
      Tr=MoveTemp(Keep);
     }
    }
   }
   // These IDs are shared with the outer skin. Refinish only complete interior triangles.
   if(Parts.Last().Id==TEXT("Mesh_KAAN_P1")&&(Mat==1||Mat==5||Mat==6||Mat==9)){
    TArray<int32> Keep,Ids;TArray<FVector> P,NM;TArray<FVector2D> Tex;
    TArray<FLinearColor> Pigment;TArray<FProcMeshTangent> Tangents;
    auto Inside=[](FVector P0){return P0.X>524.&&P0.X<622.&&FMath::Abs(P0.Y)<44.5&&P0.Z>9.&&P0.Z<69.;};
    for(int Q=0;Q<Tr.Num();Q+=3){
     if(Inside(Pos[Tr[Q]])&&Inside(Pos[Tr[Q+1]])&&Inside(Pos[Tr[Q+2]])){
      for(int L=Q;L<Q+3;L++){
       int Id=Tr[L];Ids.Add(P.Num());P.Add(Pos[Id]);NM.Add(Norm[Id]);Tangents.Add(Tan[Id]);
       Tex.Add(GrainUV(Pos[Id],Norm[Id]));Pigment.Add(Tint(Mat)*Col[Id]);
      }
     }else Keep.Append({Tr[Q],Tr[Q+1],Tr[Q+2]});
    }
    if(Ids.Num()){
     M->CreateMeshSection_LinearColor(Count+K,P,Ids,NM,Tex,Pigment,Tangents,false);
     M->SetMaterial(Count+K,Mat==6?Hardware:Paint);Interior+=Ids.Num()/3;Tr=MoveTemp(Keep);
    }
   }
   if(!Tr.Num())continue;
   M->CreateMeshSection_LinearColor(K,Pos,Tr,Norm,UV,Col,Tan,false);
   if(Mat==100){M->SetMaterial(K,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flight/Lines.Lines")));M->SetCastShadow(false);continue;}
   if(!Mats.Contains(Mat))Mats.Add(Mat,LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Flight/M%d.M%d"),Mat,Mat)));
   if(Mat==28&&Mats[Mat]){
    Panel=UCanvasRenderTarget2D::CreateCanvasRenderTarget2D(this,UCanvasRenderTarget2D::StaticClass(),1280,448);
    if(Panel){
     Panel->ClearColor=FLinearColor(.002,.006,.011,1);
     Panel->OnCanvasRenderTargetUpdate.AddDynamic(this,&AKaanJet::PaintPanel);
     Panel->UpdateResource();
     PanelGlass=UMaterialInstanceDynamic::Create(Mats[Mat],M);
     PanelGlass->SetTextureParameterValue(TEXT("FlightDisplay"),Panel);M->SetMaterial(K,PanelGlass);continue;
    }
   }
   if(Mats[Mat])M->SetMaterial(K,Mats[Mat]);
   if(Mat==2&&Parts.Last().Id.Contains(TEXT("Canopy"))){GlassInside=M;GlassIndex=K;OuterGlass=Mats[Mat];}
  }
 }
 UE_LOG(LogTemp,Display,TEXT("KAAN V18 model nodes=%d tris=%d materials=%d cockpitTris=%d"),N,Total,Mats.Num(),Interior);
}
void AKaanJet::BeginPlay(){
 Super::BeginPlay();
 SetActorLocation(FVector(-17000,0,248.7));
 Valley=FParse::Param(FCommandLine::Get(),TEXT("Valley"));
 ScenicQA=FParse::Param(FCommandLine::Get(),TEXT("AlpineReview"));
 HighStart=FParse::Param(FCommandLine::Get(),TEXT("High"));
 SunStart=FParse::Param(FCommandLine::Get(),TEXT("Sunset"));
 Dusk=SunStart;SunMix=Dusk?1:0;
 DayCycle=FParse::Param(FCommandLine::Get(),TEXT("Dawn"));
 Storm=FParse::Param(FCommandLine::Get(),TEXT("Storm"));
 WorldQA=FParse::Param(FCommandLine::Get(),TEXT("WorldReview"));
 LightQA=FParse::Param(FCommandLine::Get(),TEXT("LightReview"));
 Night=FParse::Param(FCommandLine::Get(),TEXT("Night"))&&!Storm&&!DayCycle&&!Dusk;
 NightMix=Night?1.f:0.f;
 if(Storm)Weather=2;
 if(DayCycle)SunMix=1;
 ReleaseQA=FParse::Param(FCommandLine::Get(),TEXT("ReleaseReview"));
 WideLens=FParse::Param(FCommandLine::Get(),TEXT("WideLens"));WideAmount=WideLens?1.f:0.f;
 Reel=FParse::Param(FCommandLine::Get(),TEXT("SkyReview"));
 FieldAudio=!FParse::Param(FCommandLine::Get(),TEXT("SynthOnly"));
 Muted=FParse::Param(FCommandLine::Get(),TEXT("QuietStart"));
 // Resolve the new runtime-only surfaces before the first view, including on a cold DDC.
 TArray<UMaterialInterface*> Surfaces;
 for(const TCHAR* Name:{TEXT("Highlands"),TEXT("M28"),TEXT("PanelAlloy"),TEXT("CabinMetal"),TEXT("CabinOptics"),TEXT("Deck"),TEXT("Grip17"),TEXT("Projector"),TEXT("FallSpray"),TEXT("CascadeFoam"),TEXT("M_Spruce17"),TEXT("M_Pine17"),TEXT("M_Alder17"),TEXT("M_Scrub17"),TEXT("M_Meadow17")}){
  auto* Surface=LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Flight/%s.%s"),Name,Name));
  if(Surface)Surfaces.Add(Surface);
  else UE_LOG(LogTemp,Error,TEXT("SURFACE_MISSING %s"),Name);
 }
 for(auto* Surface:Surfaces){
  Surface->EnsureIsComplete();
  if(!Surface->IsComplete())UE_LOG(LogTemp,Error,TEXT("SURFACE_INCOMPLETE %s"),*Surface->GetName());
 }
 UE_LOG(LogTemp,Display,TEXT("SURFACES17 count=%d"),Surfaces.Num());
 Model();Cockpit();Airfield();Atmosphere();SetupShow();InitReleaseAudio();InitPressure();
 for(const TCHAR* Name:{TEXT("core"),TEXT("intake"),TEXT("wind"),TEXT("cabin"),TEXT("road"),TEXT("rain"),TEXT("hydraulic"),TEXT("air"),TEXT("latch"),TEXT("lock"),TEXT("blast"),TEXT("Turbine"),TEXT("Slipstream"),TEXT("JetField")}){
  auto* Sound=LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/Flight/%s.%s"),Name,Name));
  auto* A=NewObject<UAudioComponent>(this);A->bAutoActivate=false;A->SetupAttachment(RootComponent);A->RegisterComponent();
  A->SetSound(Sound);A->SetVolumeMultiplier(Muted?0.f:.001f);Audio.Add(A);if(!Muted&&(Audio.Num()<7||Audio.Num()==8||(Audio.Num()>=12&&Audio.Num()<14))&&Sound)A->Play();
  if(!Sound)UE_LOG(LogTemp,Error,TEXT("V13 Missing audio %s"),Name);
 }
 const FString Python=FPaths::ConvertRelativePathToFull(FPaths::EngineDir()/TEXT("Binaries/ThirdParty/Python3/Win64/python.exe"));
 const FString Script=FPaths::ConvertRelativePathToFull(FPaths::ProjectDir()/TEXT("Tools/flight.py"));
 if(!FPlatformProcess::CreatePipe(Read,ProcSend)||!FPlatformProcess::CreatePipe(ProcRead,Send,true)){Failed=true;return;}
 const bool CloudStart=FParse::Param(FCommandLine::Get(),TEXT("CloudStart"));
 SonicStart=FParse::Param(FCommandLine::Get(),TEXT("Sonic"));
 ChaseAudio=!FParse::Param(FCommandLine::Get(),TEXT("ObserverOnly"));
 ChaseQA=FParse::Param(FCommandLine::Get(),TEXT("ChaseReview"));
 CycleQA=FParse::Param(FCommandLine::Get(),TEXT("RepeatReview"));
 SonicQA=FParse::Param(FCommandLine::Get(),TEXT("SonicReview"));
 if(SonicStart||SonicQA){Flying=true;Auto=false;View=0;}
 if(Valley||CloudStart||SunStart||HighStart){Flying=true;View=Valley?0:HighStart||SunStart?9:1;Hide=Valley||SunStart||HighStart;}
 RangeQA=FParse::Param(FCommandLine::Get(),TEXT("RangeReview"));
 LongQA=FParse::Param(FCommandLine::Get(),TEXT("LongReview"));
 if(HighStart){Auto=false;View=0;Hide=false;}
 if(Flying){CanopyPhase=LastPhase=0;OpenRequested=false;}
 if(FParse::Param(FCommandLine::Get(),TEXT("Inspect")))View=6;
 Worker=FPlatformProcess::CreateProc(*Python,*FString::Printf(TEXT("-u \"%s\" --airmotion%s"),*Script,LongQA?TEXT(" --valley --long"):RangeQA?TEXT(" --high --range"):SonicStart?TEXT(" --sonic"):SonicQA?TEXT(" --sunset"):Valley?TEXT(" --valley"):HighStart?TEXT(" --high"):SunStart?TEXT(" --sunset"):CloudStart?TEXT(" --clouds"):TEXT("")),false,true,true,nullptr,0,nullptr,ProcSend,ProcRead);
 if(!Worker.IsValid()){Failed=true;return;}
 if(FParse::Param(FCommandLine::Get(),TEXT("Takeoff")))Flying=true;
 if(FParse::Param(FCommandLine::Get(),TEXT("Tail")))View=3;
 UpdateView(.016f);
}
void AKaanJet::EndPlay(const EEndPlayReason::Type Reason){
 if(Worker.IsValid()){
  if(FPlatformProcess::IsProcRunning(Worker))FPlatformProcess::WritePipe(Send,FString(TEXT("quit\n")));
  FPlatformProcess::CloseProc(Worker);
 }
 if(Read)FPlatformProcess::ClosePipe(Read,ProcSend);
 if(Send)FPlatformProcess::ClosePipe(ProcRead,Send);
 Super::EndPlay(Reason);
}
void AKaanJet::SetSkyMode(int Mode){
 Night=Mode==2;Dusk=Mode==3;Storm=DayCycle=false;Weather=Mode==4?2:0;
 Flash=0;ThunderDelay=0;ThunderAge=99;
 Notice=2;Alert=Night?TEXT("Yıldızlı gece"):Dusk?TEXT("Gün batımı"):Weather==2?TEXT("Yağmurlu"):TEXT("Bulutlu gündüz");
}
void AKaanJet::Step(float Dt){
 auto* PC=GetWorld()->GetFirstPlayerController();if(!PC)return;
 auto Hit=[&](FKey K){return PC->WasInputKeyJustPressed(K)||(ChaseQA&&K==EKeys::M&&Muted&&Ready&&ChaseStage==0);};
 auto Down=[&](FKey K){
  if(ChaseQA&&K==EKeys::SpaceBar)return int32(ChaseStage==2);
  if(ChaseQA&&K==EKeys::W)return int32(ChaseStage==3||(!SonicStart&&ChaseStage==1));
  return int32(PC->IsInputKeyDown(K));
 };
 const bool Menu=!Flying&&View==0&&!Hide&&!Help;
 if(PC->bShowMouseCursor!=Menu){
  PC->bShowMouseCursor=Menu;
  if(Menu)PC->SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
  else PC->SetInputMode(FInputModeGameOnly());
 }
 int32 Old=Weather;
 if(Menu&&Hit(EKeys::LeftMouseButton)){
  int32 W=0,H=0;PC->GetViewportSize(W,H);float MX,MY;
  float K=FMath::Min(W/1440.f,H/810.f);
  if(K>0&&PC->GetMousePosition(MX,MY)){
   MX=MX/K-68;MY=(MY-H*.5f)/K;
   if(MX>=0&&MX<153&&MY>=72&&MY<102){Night=Dusk=false;DayCycle=!DayCycle;DayPhase=0;}
   if(MX>=153&&MX<=313&&MY>=72&&MY<102){View=9;ShotClock=0;}
   if(MX>=0&&MX<208&&FMath::Fmod(MX,52.f)<46.f&&MY>=35&&MY<=64)SetSkyMode(1+int(MX/52));
   if(MX>=0&&MX<=313&&((MY>=109&&MY<164)||(MY>=172&&MY<226))){
    Flying=true;Auto=MY<164;Freeze=false;
   }
  }
 }
 if(Hit(EKeys::H)){Help=!Help;Hide=false;}
 if(Hit(EKeys::B)||Hit(EKeys::Gamepad_FaceButton_Left))PlayShow();
 if(Hit(EKeys::J)){ShowCam=!ShowCam;Notice=2;Alert=ShowCam?TEXT("Bırakma kamerası açık"):TEXT("Bırakma kamerası kapalı");}
 if(Hit(EKeys::PageUp)||Hit(EKeys::PageDown)){
  Master=FMath::Clamp(Master+(Hit(EKeys::PageUp)?.08f:-.08f),0.f,1.f);Muted=false;
  Notice=1.5;Alert=FString::Printf(TEXT("Ses   %.0f%%"),100*Master);
 }
 if(Hit(EKeys::Enter)||Hit(EKeys::Gamepad_Special_Right)){if(!Flying&&View>=6)View=0;Auto=Flying=true;Freeze=false;}
 if(Hit(EKeys::F)||Hit(EKeys::Gamepad_FaceButton_Bottom)){if(!Flying&&View>=6)View=0;Auto=Flying?!Auto:false;Flying=true;Freeze=false;}
 if(Hit(EKeys::P))Freeze=!Freeze;
 if(Hit(EKeys::N)){FieldAudio=!FieldAudio;Notice=2;Alert=FieldAudio?TEXT("Motor B   /   F-16 kayıt karışımı"):TEXT("Motor A   /   Sentez");}
 if(Hit(EKeys::M)){if(Master<=0){Master=.84f;Muted=false;}else Muted=!Muted;Notice=1.5;Alert=Muted?TEXT("Ses kapalı"):TEXT("Ses açık");}
 if(Hit(EKeys::T)){
  ChaseAudio=!ChaseAudio;
  Notice=2.5f;Alert=ChaseAudio?TEXT("Dış kamerada sonik patlama açık"):TEXT("Sonik patlama yalnızca U kamerasında");
 }
 if(Hit(EKeys::Tab))Hide=!Hide;
 if(Hit(EKeys::G)&&!S[24])Gear=true;
 if(Hit(EKeys::L)||Hit(EKeys::Gamepad_FaceButton_Top)){
  Notice=2.5;
  if(Flying&&!Freeze&&!S[15]&&S[8]>200&&S[10]>.99&&ShowTime<0){
   PanelFocus=false;
   Auto=false;ReverseCmd=true;Alert=S[24]?TEXT("Manuel kumanda"):TEXT("Yarım döngü    /    L   İptal");
  }else Alert=TEXT("200 m üzerinde, takımlar kapalıyken dene");
 }
 if(Hit(EKeys::C)||Hit(EKeys::Gamepad_FaceButton_Right))View=View>=5?0:(View+1)%5;
 if(Hit(EKeys::V))View=View==5?0:5;
 if(Hit(EKeys::Home)){View=1;PanelFocus=false;}
 if(Hit(EKeys::Z)){PanelFocus=View!=1||!PanelFocus;View=1;}
 if(Hit(EKeys::End))View=0;
 if(Hit(EKeys::K))View=View==3?7:View==7?0:3;
 if(Hit(EKeys::I))View=View==6?0:6;
 if(Hit(EKeys::O)&&!Flying&&S[7]<.1)OpenRequested=!OpenRequested;
 if(Hit(EKeys::R)){GroundHit=false;PanelFocus=ReverseCmd=Hide=Help=ShowFollow=false;Notice=0;OpenRequested=true;CanopyPhase=1;Flying=Freeze=Gear=false;Resetting=true;Auto=true;Accum=0;View=0;Orbit=145;Elevation=13;Range=2480;}
 if(Hit(EKeys::Five)||Hit(EKeys::Gamepad_RightShoulder)){
  SetSkyMode(Dusk?1:3);
 }
 if(Hit(EKeys::Six)&&!Flying){Valley=!Valley;Atmosphere();}
 if(Hit(EKeys::X)||Hit(EKeys::Gamepad_DPad_Up))ToggleWide();
 if(Hit(EKeys::U)&&Flying&&Ready&&!S[15]&&ShowTime<0&&S[8]>55&&S[7]>70)View=View==10?0:10;
 if(Hit(EKeys::Y)){View=View==9?0:9;ShotClock=0;}
 if(Hit(EKeys::One))SetSkyMode(1);
 if(Hit(EKeys::Two))SetSkyMode(2);
 if(Hit(EKeys::Three))SetSkyMode(3);
 if(Hit(EKeys::Four))SetSkyMode(4);
 if(Hit(EKeys::Seven)){
  Night=false;DayCycle=!DayCycle;DayPhase=0;Dusk=false;
  Notice=2.2;Alert=DayCycle?TEXT("Gün doğumundan gün batımına"):TEXT("Gündüz");
 }
 if(Hit(EKeys::Eight)){Night=false;Storm=!Storm;Weather=Storm?2:0;NextFlash=5;Notice=2;Alert=Storm?TEXT("Fırtına"):TEXT("Fırtına sona erdi");}
 if(Old!=Weather)Atmosphere();
 if(!Menu&&!Help&&(!Flying||S[11]>.2||View!=0)&&Down(EKeys::LeftMouseButton)&&!Hit(EKeys::LeftMouseButton)){
  float X,Y;PC->GetInputMouseDelta(X,Y);
  if(FMath::Abs(X)+FMath::Abs(Y)>.01)View=4;
  Orbit+=X*.26f;Elevation=FMath::Clamp(Elevation-Y*.24f,-3.f,78.f);
 }
 Range=FMath::Clamp(Range+150*(Down(EKeys::MouseScrollDown)-Down(EKeys::MouseScrollUp)),1250.f,6500.f);
 if(!Worker.IsValid()||!FPlatformProcess::IsProcRunning(Worker)){Failed=true;return;}
 Partial+=FPlatformProcess::ReadPipe(Read);
 FString Line,Rest;
 while(Partial.Split(TEXT("\n"),&Line,&Rest)){
  Partial=Rest;Line.TrimStartAndEndInline();
  if(!Line.StartsWith(TEXT("KS "))){if(!Line.IsEmpty())UE_LOG(LogTemp,Display,TEXT("Flight: %s"),*Line);continue;}
  TArray<FString> Items;Line.ParseIntoArrayWS(Items);
  if(Items.Num()!=46)continue;
  Answer=FCString::Atoi(*Items[1]);
  const double Previous=S[24];
  for(int32 J=0;J<44;++J)S[J]=FCString::Atod(*Items[J+2]);
  if(!Ready||((int32)(S[11]*.2)!=(int32)(Timer*.2))){UE_LOG(LogTemp,Display,TEXT("JSBSim live t=%.2f north=%.1f alt=%.1f speed=%.1f phase=%d TAS=%.2fkmh M=%.5f throttle=%.2f auto=%d"),S[11],S[0],S[8],S[6],int(S[16]),S[43]*3.6,S[36],S[9],int(Auto));}
  if(!Ready&&Flying){LastGear=S[10];LastAltitude=S[8];LastBrake=S[23];}
  Timer=S[11];Ready=true;
  if(Previous!=S[24]){
   Notice=2; Alert=S[24]==1?TEXT("Hızlanma"):S[24]==2?TEXT("Dikey tırmanış"):S[24]==3?TEXT("Doğrulma"):TEXT("Manevra sona erdi");
   UE_LOG(LogTemp,Display,TEXT("V13 ARC phase=%.0f pitch=%.1f bank=%.1f heading=%.1f"),S[24],S[3],S[5],S[4]);
  }
 }
 auto Axis=[&](FKey Key){
  float Val=PC->GetInputAnalogKeyState(Key),Mag=FMath::Max(0.f,(FMath::Abs(Val)-.11f)/.89f);
  return FMath::Sign(Val)*Mag*(.48f+.52f*Mag*Mag);
 };
 auto Limit=[](float X){return FMath::Clamp(X,-1.f,1.f);};
 float Turn=Limit(Down(EKeys::D)-Down(EKeys::A)+Axis(EKeys::Gamepad_LeftX));
 float Pull=Limit(Down(EKeys::Down)-Down(EKeys::Up)-Axis(EKeys::Gamepad_LeftY));
 float Gas=Limit(Down(EKeys::W)-Down(EKeys::S)+Axis(EKeys::Gamepad_RightTriggerAxis)-Axis(EKeys::Gamepad_LeftTriggerAxis));
 if(Flying&&Auto&&S[8]>60&&FMath::Abs(Gas)>.13f&&!Freeze){Auto=false;Notice=1.6f;Alert=TEXT("Manuel gaz ve kumanda");}
 if(CycleQA&&Ready){
  Gas=1;Turn=CycleStep==6?.62f:0.f;
  Pull=CycleStep==7?.55f:CycleStep==8?-.42f:0.f;
 }
 if(SonicQA&&Ready)Gas=S[11]>98.35?1:0;
 if(WorldQA&&!Valley&&Ready&&S[11]>77.){
  Auto=false;Gas=1;Turn=S[11]<79.?.68f:0.f;
  Pull=S[11]>79.&&S[11]<81.?.70f:0.f;
 }
 float Yaw=Limit(Down(EKeys::E)-Down(EKeys::Q)+Axis(EKeys::Gamepad_RightX));
 if(FParse::Param(FCommandLine::Get(),TEXT("Review"))&&S[11]>=126&&S[11]<134){
  Auto=false;Turn=S[11]<127?1:S[11]<130?0:S[11]<131?-1:0;
 }
 if(FParse::Param(FCommandLine::Get(),TEXT("MistReview"))&&S[11]>56.5){
  Auto=false;Gas=.9f;
  Turn=S[11]<59.9?1.f:(S[11]>62&&S[11]<65?-1.f:0.f);
  Pull=S[11]>67.5&&S[11]<69.2?.65f:0.f;
 }
 if(Reel&&Flying&&Ready){
  if(HighStart&&S[11]>294){Auto=false;Turn=S[11]<299?-.66:0;}
  if(SunStart&&!HighStart&&S[11]>100){Auto=false;Turn=S[11]<103.7?.95:0;}
 }
 if(View==1&&Down(EKeys::RightMouseButton)){
  float X,Y;PC->GetInputMouseDelta(X,Y);
  LookYaw=FMath::Clamp(LookYaw+X*.19f,-120.f,120.f);LookPitch=FMath::Clamp(LookPitch+Y*.19f,-42.f,78.f);
 }else{LookPitch=FMath::FInterpTo(LookPitch,0.f,Dt,7);LookYaw=FMath::FInterpTo(LookYaw,0.f,Dt,7);}
 if(Flying)OpenRequested=false;
 if(!Freeze)CanopyPhase=FMath::Clamp(CanopyPhase+(OpenRequested?1.f:-1.f)*FMath::Min(.1f,Dt)/2.85f,0.f,1.f);
 if(Flying&&CanopyPhase<=0&&!Freeze&&Ready&&!S[15])Accum+=FMath::Min(.1f,Dt);
 if(Request-Answer<2){
  int32 N=FMath::Min(60,FMath::FloorToInt(Accum*120));Accum-=N/120.f;
  if(N||!Request||Gear||Resetting||ReverseCmd){
   FString Msg=FString::Printf(TEXT("%d %d %d %.5f %.5f %.5f %.5f %d %d %d %d\n"),++Request,N,Auto,Gas,Turn,Pull,Yaw,int(CycleBrake||Down(EKeys::SpaceBar)||Down(EKeys::Gamepad_LeftShoulder)),Weather,int(Gear)+2*int(ReverseCmd)+4*int(Valley)+8*int(Storm),Resetting);
   FPlatformProcess::WritePipe(Send,Msg);ReverseCmd=Resetting=Gear=false;
  }
 }
}
void AKaanJet::Tick(float Dt){
 Super::Tick(Dt);
 if(WorldQA||LightQA||FParse::Param(FCommandLine::Get(),TEXT("Tune15")))CineMeter();
 const bool QA=FParse::Param(FCommandLine::Get(),TEXT("Review"));
 Step(ScenicQA&&Flying&&!FParse::Param(FCommandLine::Get(),TEXT("ValleyFilm"))?.097f:QA&&Flying?(S[11]>=124?.016667f:.099f):Dt);
 if(ScenicQA)ReviewAlpine(Dt);
 if(ReleaseQA)ReviewRelease(Dt);
 if(ChaseQA)ChaseReview(Dt);
 else if(CycleQA)RepeatFlight(Dt);
 else if(SonicQA)SonicReview(Dt);
 if(RangeQA||LongQA)FlightReview(Dt);
 if(WorldQA)WorldReview(Dt);
 if(LightQA)SkyCheck(Dt);
 if(!Resetting&&Ready&&Flying&&S[8]>2&&S[8]<5000&&S[11]>3&&!S[15]){
  float Height=RiverBed(S[0],S[1]);
  for(int Side:{-1,1}){
   FVector Tip=FRotator(S[3],S[4],S[5]).RotateVector(FVector(-3.2,Side*6.2,0));
   float Terrain=RiverBed(S[0]+Tip.X,S[1]+Tip.Y);
   if(Terrain>1&&S[2]+Tip.Z<Terrain+.24)GroundHit=true;
  }
  if(Height>1&&S[2]<Height+1.85)GroundHit=true;
 }
 if(GroundHit)S[15]=3;
 if(Reel)ReviewSky(Dt);
 if(QA){
  static float Elapsed=0;static int32 StepId=0;
  Elapsed+=Dt;
  if((Failed||Elapsed>150)&&StepId<32){
   UE_LOG(LogTemp,Error,TEXT("KAAN_REVIEW_FAIL t=%f"),S[11]);FPlatformMisc::RequestExit(false);return;
  }
  auto Snap=[&](const TCHAR* Name){
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review")/(FString(Name)+TEXT(".png"))),false,false);
   ++StepId;
  };
  switch(StepId){
   case 0: if(Ready&&Elapsed>8)Snap(TEXT("Apron"));break;
   case 1: if(Elapsed>8.4&&!Help&&Elapsed<8.8){Help=true;FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review/Controls.png")),false,false);}
    if(Elapsed>9){Help=false;View=3;}if(Elapsed>11)Snap(TEXT("Tail"));break;
   case 2:{
    static int Check=0;
    auto Shot=[&](const TCHAR* Name){
     FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review")/(FString(Name)+TEXT(".png"))),false,false);
     UE_LOG(LogTemp,Display,TEXT("Surface %s canopy=%.3f sim=%.2f"),Name,CanopyPhase,S[11]);Check++;
    };
    Hide=true;
    if(Check==0){View=7;if(Elapsed>12)Shot(TEXT("FinRoot"));}
    else if(Check==1){View=6;if(Elapsed>13)Shot(TEXT("Open"));}
    else if(Check==2){OpenRequested=false;if(CanopyPhase<=.51f)Shot(TEXT("Mid"));}
    else if(Check==3){if(CanopyPhase==0&&Elapsed>16.5)Shot(TEXT("Closed"));}
    else if(Check==4){OpenRequested=true;if(CanopyPhase==1)Shot(TEXT("Reopen"));}
    else{View=0;Hide=false;Flying=true;StepId++;}
    break;
   }
   case 3: if(S[11]>14)Snap(TEXT("Taxi"));break;
   case 4: {
    if(S[11]>18)View=1;
    if(S[11]>18.8&&S[11]<22)PanelFocus=true;
    if(S[11]>=22&&PanelFocus){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review/Panel.png")),false,false);}
    if(S[11]>22.01)PanelFocus=false;
    if(S[11]>26)Snap(TEXT("Cockpit"));break;
   }
   case 5: if(S[11]>29)View=0;if(S[8]>8)Snap(TEXT("Rotate"));break;
   case 6: if(S[8]>155){View=4;Orbit=148;Elevation=18;Range=2820;}if(S[8]>315)Snap(TEXT("Climb"));break;
   case 7: if(S[8]>335)View=1;if(S[8]>440)Snap(TEXT("FlightDeck"));break;
   case 8: if(S[8]>465){View=4;Orbit=160;Elevation=7;Range=2260;Hide=true;}if(S[8]>660)Snap(TEXT("CloudBase"));break;
   case 9: if(S[8]>725)View=0;if(S[8]>905)Snap(TEXT("Clouds"));break;
   case 10: {
    static bool Seen=false;
    if(S[8]>950){View=1;Hide=false;}
    if(S[8]>990&&S[8]<1050){PanelFocus=true;ZoomPanel=1;}
    if(S[8]>1020&&!Seen){FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review/AirbornePanel.png")),false,false);Seen=true;}
    if(S[8]>1050)PanelFocus=false;
    if(S[8]>1160)Snap(TEXT("Mist"));break;
   }
   case 11: if(S[8]>1140){View=4;Orbit=42;Elevation=10;Range=2490;Hide=true;}if(S[8]>1570)Snap(TEXT("Sky"));break;
   case 12: if(S[11]>124){View=0;Range=1920;}if(S[11]>126.74)Snap(TEXT("RightBank"));break;
   case 13: if(S[11]>129){View=1;Hide=false;}if(S[11]>130.72)Snap(TEXT("LeftBank"));break;
   case 14: if(S[11]>132){View=5;Hide=true;}if(S[11]>133.5)Snap(TEXT("Wing"));break;
   case 15: if(S[11]>134){View=0;Hide=false;Auto=true;PlayShow();StepId++;}break;
   case 16: if(ShowTime>1.15)Snap(TEXT("Bay"));break;
   case 17: if(ShowTime>2.31)Snap(TEXT("Drop"));break;
   case 18: if(ShowTime>2.96)Snap(TEXT("Plume"));break;
   case 19: if(Used==1&&ShowTime<0){PlayShow();StepId++;}break;
   case 20: if(ShowTime>2.68)Snap(TEXT("Port"));break;
   case 21: if(Used==2&&ShowTime<0){View=0;Snap(TEXT("Return"));}break;
   case 22: if(Used==2&&ShowTime<0){PlayShow();Auto=false;ReverseCmd=true;View=0;Hide=false;StepId++;}break;
   case 23: if(S[24]==2&&S[3]>69)Snap(TEXT("Vertical"));break;
   case 24: if(S[24]==2&&FMath::Abs(S[5])>150){View=1;if(S[3]<21)Snap(TEXT("Inverted"));}break;
   case 25: if(S[24]==3){View=0;if(FMath::Abs(S[5])<95)Snap(TEXT("RollOut"));}break;
   case 26: if(S[24]==0&&S[11]>172)Snap(TEXT("Reversal"));break;
   case 27: Hide=true;Weather=2;Atmosphere();StepId++;break;
   case 28: if(S[11]>173&&ShowTime<0)Snap(TEXT("Rain"));break;
   case 29: if(Used==2&&ShowTime<0){Flying=false;Resetting=true;CanopyPhase=1;OpenRequested=true;StepId++;}break;
   case 30: if(S[11]<.01&&Used==0&&ShowTime<0){PlayShow();StepId++;}break;
   case 31: if(!Flying&&Used==0&&ShowTime<0){UE_LOG(LogTemp,Display,TEXT("KAAN_REVIEW_OK"));StepId++;FPlatformMisc::RequestExit(false);}break;
  }
 }
 SetActorLocationAndRotation(FVector(S[0],S[1],S[2])*100,FRotator(S[3],S[4],S[5]));
 for(const auto& P:Parts){
  double D=0;
  if(P.Id.StartsWith(TEXT("Wheel.")))D=FMath::RadiansToDegrees(S[12]/(P.Id.Contains(TEXT("Nose"))?.32:.48));
  else if(P.Id.StartsWith(TEXT("CTRL "))){
   if(P.Id.Contains(TEXT("Gear")))D=P.Travel*S[10];
   if(P.Id.Contains(TEXT("Canopy")))D=P.Travel*FMath::SmoothStep(0.f,1.f,CanopyPhase);
   const int Side=P.Id.EndsWith(TEXT(".R"))?1:0;
   int Start=P.Id.Contains(TEXT("Aileron"))?26:P.Id.Contains(TEXT("Stabilator"))?28:P.Id.Contains(TEXT("Rudder"))?30:P.Id.Contains(TEXT("Flap"))?32:P.Id.Contains(TEXT("Slat"))?34:-1;
   if(Start>=0)D=P.Travel*S[Start+Side];
  }else continue;
  P.C->SetRelativeRotation(FQuat(P.Axis,FMath::DegreesToRadians(D)));
 }
 if(Stick)Stick->SetRelativeRotation(FRotator(S[18]*6.4,0,7.2*S[17]));
 if(ThrustLever)ThrustLever->SetRelativeRotation(FRotator(11-19*S[9],0,0));
 ContactShadows();RunShow(Dt);
 if(Weather==2)Rain->SetVisibility(S[0]>-133&&S[8]<1650);
 if(Weather==2&&!Freeze)Rain->SetRelativeLocation(FVector(-FMath::Fmod(S[11]*170,30),0,-FMath::Fmod(S[11]*550,90)));
 PanelTime+=Dt;
 if(Panel&&PanelTime>(View==1?.016:.25)){
  if(PanelGlass)PanelGlass->SetScalarParameterValue(TEXT("ScreenGain"),FMath::Lerp(.55f-.18f*SunMix-.09f*StormBlend,.085f,NightMix));
  Panel->FastUpdateResource();PanelTime=0;
 }
 if(!Freeze){
  JetClock+=FMath::Min(Dt,.1f);
  Climate(Dt);
 }
 ExtendValley();UpdateView(Dt);if(View!=10)Panoramic(Dt);FlyThrough(Dt);AirMotion(Dt);SpeedCamera();Windshield();WingMist();PressureMix(Dt);MixRelease(Dt);AudioMix(Dt);AirEffects(Dt);EngineLight(Dt);
 Soundscape(Dt);
 if(FParse::Param(FCommandLine::Get(),TEXT("WildReview"))&&Ready)ReviewShore(Dt);
 if(FParse::Param(FCommandLine::Get(),TEXT("MistReview")))MistReview(Dt);
}
void AKaanJet::UpdateView(float Dt){
 const FTransform T=GetActorTransform();FVector Eye,At;float Lens=65;
 if(LastView!=View){
  if(auto* Manager=UGameplayStatics::GetPlayerCameraManager(this,0))Manager->SetGameCameraCutThisFrame();
  LastView=View;
 }
 auto& Optics=Cam->PostProcessSettings;
 Optics.MotionBlurAmount=View==1?.068f:View==9?.42f:.216f;
 Optics.bOverride_DepthOfFieldFstop=Optics.bOverride_DepthOfFieldSensorWidth=Optics.bOverride_DepthOfFieldFocalDistance=(View==9);
 ZoomPanel=FMath::FInterpTo(ZoomPanel,PanelFocus&&View==1?1.f:0.f,Dt,10.f);
 if(FParse::Param(FCommandLine::Get(),TEXT("Review")))ZoomPanel=View==1&&((S[11]>=18.8&&S[11]<22.5)||PanelFocus)?1:0;
 if(View==1){
  const double Run=FMath::SmoothStep(2.,62.,S[7])*(1.-FMath::SmoothStep(.06,1.4,S[8]));
  const double Wind=FMath::SmoothStep(100.,440.,S[6])*((Weather==1?.10:.045)+.068*PassBy+.015*FMath::Abs(S[22]-1));
  if(!Freeze)HeadKick=FMath::FInterpTo(HeadKick,FMath::Clamp(float(S[22]-1),-2.f,5.f),Dt,4.25);
  const double Bob=(.19*Run+Wind)*(FMath::Sin(S[11]*39)+.42*FMath::Cos(S[11]*73));
  Cam->SetWorldLocationAndRotation(T.TransformPosition(FVector(530+9*ZoomPanel-.35*S[18]-.055*HeadKick,-.59*S[17],94.5-22*ZoomPanel+Bob-.22*HeadKick)),T.TransformRotation(FRotator(-17.25-21.45*ZoomPanel+LookPitch+Bob*.22+.22*HeadKick,LookYaw,0).Quaternion()));
  Cam->SetFieldOfView(91-28*ZoomPanel+1.4*FMath::SmoothStep(160.,510.,S[6]));return;
 }
 if(View==10){FixedPass();return;}
 if(View==9){FlyCam(Dt);return;}
 if(View==8){
  double Side=Used==0?1.:-1.,Follow=FMath::SmoothStep(2.45f,3.65f,ShowTime);
  double Zoom=FMath::SmoothStep(1.1f,2.7f,ShowTime);
  At=FMath::Lerp(FVector(30,0,-105),ShowPos,.65+.35*Follow);
  Eye=At+FVector(-425-480*Follow,Side*(946-289*Zoom+606*Follow),-392+168*Zoom+242*Follow);
  // Keep the aircraft and the departing object in one frame for longer.
  double Track=FMath::SmoothStep(2.94f,4.17f,ShowTime);
  FVector Mid=FMath::Lerp(FVector(0,0,-54),ShowPos,.38+.62*Track);
  FVector Broad=Mid+FVector(-987.-453.*Track,Side*(1850.+535.*Track),-536.+152.*Track);
  Eye=FMath::Lerp(Eye,Broad,double(WideAmount));At=FMath::Lerp(At,Mid,double(WideAmount));
  Lens=52+Follow*10;
 }
 else if(View==6){Eye={522,-972,178};At={568,0,82};Lens=31;}
 else if(View==7){Eye={-377,897,201};At={-482,163,51};Lens=38;}
 else if(View==5){Eye={-70,146,127};At={-412,415,-23};Lens=77;}
 else if(View==2){Eye={-1320,510,140};At={-660,0,-20};Lens=55;}
 else if(View==3){Eye={-1070,1950,741};At={-625,115,88};Lens=33;}
 else if(!Flying&&View==0){Eye={-1680,-2120,378};At={262,-202,29};Lens=58;}
 else if(View==4){Eye=FRotator(Elevation,Orbit,0).Vector()*Range;At={0,0,0};Lens=62;}
 else{
  double Blend=FMath::SmoothStep(0.,3.2,S[11]);
  Eye=FMath::Lerp(FRotator(Elevation,Orbit,0).Vector()*Range,FVector(-Range*1.20,0,Range*.22),Blend);
  At={0,0,75*Blend};
  if(S[11]<3.2&&Range>=2400){
   Eye=FMath::Lerp(FVector(-1680,-2120,378),FVector(-Range*1.20,0,Range*.22),Blend);
   At=FMath::Lerp(FVector(262,-202,29),At,Blend);
  }
  if(S[24]>0||FMath::Abs(S[3])>55){
   // Follow using the body frame in vertical flight, never a discontinuous Euler heading.
   FQuat Base=T.GetRotation();
   FQuat BodyAim=Base*FRotator(-9,0,0).Quaternion();
   double Mix=S[24]>0?1.:FMath::SmoothStep(55.,76.,FMath::Abs(S[3]));
   FQuat Normal=FRotator(S[3]*.48-9,S[4],S[5]*.17).Quaternion();
   FQuat Heading=FQuat::Slerp(Normal,BodyAim,Mix);
   FVector Center=GetActorLocation()+Heading.RotateVector(FVector(0,0,82));
   Cam->SetWorldLocationAndRotation(Center-Heading.GetForwardVector()*Range*1.21,Heading);
   Cam->SetFieldOfView(57);return;
  }
  if(!Freeze){
   float DYaw=FMath::FindDeltaAngleDegrees(float(LastAngles.Y),float(S[4]));
   ChasePan=FMath::FInterpTo(ChasePan,FMath::Clamp(DYaw/FMath::Max(Dt,.01f)*.32f,-7.f,7.f),Dt,3.7f);
   ChaseBank=FMath::FInterpTo(ChaseBank,float(S[5])*.28f,Dt,5.9f);
   LastAngles.Y=S[4];
  }
  FRotator Follow(GetActorRotation().Pitch*.60,GetActorRotation().Yaw-ChasePan,0);
  const double Run=FMath::SmoothStep(60.,195.,S[43]);
  const double Force=FMath::Clamp(S[22]-1.,-1.7,4.8);
  Eye.X-=Run*328.;
  Eye.Z+=Run*(98.+Force*10.);
  Eye.Y+=Run*(ChaseBank*2.28+37.*FMath::Sin(S[11]*.43));
  At.Z+=Run*(125.+16.*Force);
  Eye=GetActorLocation()+Follow.RotateVector(Eye);
  At=GetActorLocation()+At;
  FRotator Aim=(At-Eye).Rotation();Aim.Roll=ChaseBank;Cam->SetWorldLocationAndRotation(Eye,Aim);Cam->SetFieldOfView(58-Blend-5.3*Run+2.4*FMath::SmoothStep(230.,550.,S[6]));return;
 }
 Eye=T.TransformPosition(Eye);At=T.TransformPosition(At);
 Cam->SetWorldLocationAndRotation(Eye,(At-Eye).Rotation());Cam->SetFieldOfView(Lens);
}
