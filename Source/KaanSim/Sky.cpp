#include "KaanGame.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

void AKaanJet::AirEffects(float Dt){
 if(!Heat){
  auto CreateSheet=[this](bool Fixed){
   auto* Mesh=NewObject<UProceduralMeshComponent>(this);
   Mesh->SetupAttachment(RootComponent);Mesh->SetAbsolute(Fixed,Fixed,Fixed);
   Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);Mesh->SetCastShadow(false);
   Mesh->RegisterComponent();return Mesh;
  };
  Heat=CreateSheet(false);Ice=CreateSheet(true);
  HeatShader=UMaterialInstanceDynamic::Create(LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flight/HeatHaze.HeatHaze")),this);
  Heat->SetMaterial(0,HeatShader);
  Ice->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flight/CloudVeil.CloudVeil")));
 }
 FTransform Body=GetActorTransform();
 const FVector Eye=Cam->GetComponentLocation(),Local=Body.InverseTransformPosition(Eye);
 const double Time=S[11];
 const float Power=FMath::SmoothStep(.01f,.96f,float(S[9]));
 TArray<FVector> V,N;TArray<FVector2D> UV;TArray<FLinearColor> C;TArray<int32> Ind;
 auto Connect=[&](int Stride){
  int I=V.Num()-1;
  Ind.Append({I-Stride-1,I-Stride,I,I-Stride-1,I,I-1});
 };
 auto Commit=[&](UProceduralMeshComponent* Mesh){
  auto* Section=Mesh->GetProcMeshSection(0);
  if(!Section||Section->ProcVertexBuffer.Num()!=V.Num())Mesh->CreateMeshSection_LinearColor(0,V,Ind,N,UV,C,TArray<FProcMeshTangent>(),false);
  else Mesh->UpdateMeshSection_LinearColor(0,V,N,UV,C,TArray<FProcMeshTangent>());
  V.Reset();N.Reset();UV.Reset();Ind.Reset();C.Reset();
 };
 Heat->SetVisibility(Power>.01f&&!S[15]);
 if(Heat->IsVisible()&&HeatShader){
  HeatShader->SetScalarParameterValue(TEXT("FlowTime"),JetClock);
  for(int Side : {-1,1}){
   FVector Exit(-851,Side*104.7,-25.9);
   FVector Sight=(Local-Exit).GetSafeNormal();
   FVector Across=FVector::CrossProduct(Sight,FVector::ForwardVector).GetSafeNormal(1.e-5,FVector::UpVector);
   for(int J=0;J<=24;J++){
    double A=J/24.,U=A*(930+1020*Power);
    double Wave=FMath::Sin(U*.012-JetClock*10+Side)*11*A;
    FVector P=Exit+FVector(-U,Wave,A*A*87./(1.+S[6]*.05));
    double Mask=Power*FMath::SmoothStep(0.,.055,A)*(1.-FMath::SmoothStep(.065,1.,A))*FMath::SmoothStep(180.,770.,(Local-P).Length());
    for(int K=0;K<=2;K++){
     V.Add(P+Across*((K-1)*(59.+A*142.)));N.Add(Sight);
     UV.Add({A,K*.5});C.Add(FLinearColor(Mask,0,0,1));if(J&&K)Connect(3);
    }
   }
  }
  Commit(Heat);
 }
 // Shed samples stay in world coordinates. Temperature and preset moisture
 // form a visual approximation; this does not change aircraft performance.
 if(!Flying||S[15]||Time<LastTrailTime||Time>LastTrailTime+.65){
  IceSamples.Reset();LastTrailTime=-1;
 }
 float Wet[]={.88f,.51f,1.f,.94f};
 float Cold=FMath::SmoothStep(32.,48.,-S[25])*Wet[Weather]*Power;
 while(IceSamples.Num()&&Time-IceSamples[0].Time>17.)IceSamples.RemoveAt(0,1,EAllowShrinking::No);
 if(Flying&&!S[15]&&Time-LastTrailTime>=.039&&(Cold>.001||IceSamples.Num())){
  FWingSample Sample;Sample.Time=Time;Sample.Strength=Cold;
  for(int I=0;I<2;I++)Sample.Tips[I]=Body.TransformPosition(FVector(-864,I?104.7:-104.7,-26));
  IceSamples.Add(Sample);LastTrailTime=Time;
  if(Cold<=.001&&!IceSamples.ContainsByPredicate([](const FWingSample& Item){return Item.Strength>.001;}))IceSamples.Reset();
 }
 Ice->SetVisibility(IceSamples.Num()>2);
 if(!Ice->IsVisible())return;
 Ice->SetWorldLocation(Eye);
 for(int I=0;I<2;I++){
  FVector Last=FVector::ZeroVector;
  for(int J=0;J<IceSamples.Num();J++){
   const auto& Sample=IceSamples[J];double Age=Time-Sample.Time;
   double Phase=Sample.Time*6.7+I*2.;
   FVector P=Sample.Tips[I]+FVector(0,Age*(S[14]*24.+(I?24.:-24.)+17*FMath::Sin(Phase*.39)),Age*(-65.+14*FMath::Cos(Phase*.28)));
   FVector Along=IceSamples[FMath::Min(J+1,IceSamples.Num()-1)].Tips[I]-IceSamples[FMath::Max(0,J-1)].Tips[I];
   FVector Facing=(Eye-P).GetSafeNormal();
   FVector Across=FVector::CrossProduct(Facing,Along).GetSafeNormal();
   if(FVector::DotProduct(Last,Across)<0)Across=-Across;
   Last=Across;
   double Expand=FMath::Sqrt(Age);
   double Width=(54.+215.*Expand+110*Age)*(1.+.087*FMath::Sin(Phase)+.04*FMath::Sin(2.8*Phase));
   double Strength=Sample.Strength*FMath::SmoothStep(.024,.145,Age)*(1.-FMath::SmoothStep(3.,17.,Age))*(.81+.13*FMath::Cos(Phase*1.67)+.06*FMath::Sin(Phase*3.1));
   for(int K=0;K<7;K++){
    double Q=(K-3)/3.;
    V.Add(P-Eye+Across*(Width*Q));N.Add(Facing);
    UV.Add({.5+.185*FMath::Sin(Phase*.51),.5+.415*Q});
    float A=Strength*(1.-Q*Q)*.83;
    C.Add(FLinearColor(1.,.98-.14*SunMix,.99-.24*SunMix,A*(1.-.91*NightMix)));
    if(J&&K)Connect(7);
   }
  }
 }
 Commit(Ice);
}

void AKaanJet::FlyCam(float Dt){
 if(!Freeze&&Ready)ShotClock+=Dt;
 double T=ShotClock;
 FRotator Att=GetActorRotation();
 double Angle=165.+72.*FMath::Sin(.178*T)-13.*FMath::Cos(.22*T);
 double Wide=FMath::SmoothStep(30.,44.,-S[25]);
 Angle=FMath::Lerp(Angle,-34.-52.*FMath::Sin(.164*T),Wide);
 double Broadside=FMath::SmoothStep(.32,.84,FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Angle))))*(1.-Wide);
 FVector Center=GetActorLocation();
 FVector Offset=FRotator(Att.Pitch*(-.7+1.25*Wide)+9.+6.*Wide+6.*FMath::Sin(.42*T),Att.Yaw+Angle,0).Vector()*(3620.+445.*Broadside+270.*FMath::Sin(T*.31)+860.*FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Att.Roll))));
 Offset*=1.+.92*Wide;
 FVector Target=Center+GetActorForwardVector()*(125.-142.*Broadside)+FVector(0,0,84.-80.*FMath::Abs(FMath::Sin(FMath::DegreesToRadians(Att.Roll))));
 Target-=GetActorForwardVector()*(1080.*Wide);
 FRotator Aim=(Target-Center-Offset).Rotation();
 Aim.Roll=Att.Roll*.16+1.6*FMath::Sin(.69*T);
 // Track the body frame as heading becomes indeterminate at the top of a loop.
 double Vertical=FMath::SmoothStep(44.,74.,FMath::Abs(S[3]));
 if(Vertical>0){
  FQuat Axes=FQuat::Slerp(FRotator(0,Att.Yaw,0).Quaternion(),GetActorQuat(),Vertical);
  FVector Arm=Axes.RotateVector(FRotator(13,Angle,0).Vector())*Offset.Length();
  FVector Look=(Target-Center-Arm).GetSafeNormal();
  FQuat Stabilised=FRotationMatrix::MakeFromXZ(Look,Axes.GetUpVector()).ToQuat();
  FQuat Rotation=FQuat::Slerp(Aim.Quaternion(),Stabilised,Vertical);
  Cam->SetWorldLocationAndRotation(Target-Rotation.GetForwardVector()*(Center+Offset-Target).Length(),Rotation);
 }else Cam->SetWorldLocationAndRotation(Center+Offset,Aim);
 // A 36 mm gate with a slow zoom. Focus follows the aircraft, even during a loop.
 const float FocalMM=50.f-3.9f*FMath::Sin(.285*T);
 auto& Lens=Cam->PostProcessSettings;
 Lens.DepthOfFieldSensorWidth=36.f;
 Lens.DepthOfFieldFstop=4.f;
 Lens.DepthOfFieldFocalDistance=FVector::Dist(Center,Cam->GetComponentLocation());
 Cam->SetFieldOfView(FMath::RadiansToDegrees(2.f*FMath::Atan(18.f/FocalMM)));
}

void AKaanJet::ReviewSky(float Dt){
 static double Elapsed=0;Elapsed+=Dt;
 if(Failed||Elapsed>65){UE_LOG(LogTemp,Error,TEXT("SKY_TIMEOUT"));FPlatformMisc::RequestExit(false);return;}
 if(!Ready)return;
 Hide=true;
 double T=S[11]-(HighStart?292.:97.);
 if(FParse::Param(FCommandLine::Get(),TEXT("SkyFilm"))){
  View=9;
  if(T>=1.&&CaptureId<372){
   FString File=FString::Printf(TEXT("WingFilm/frame_%04d.png"),CaptureId++);
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/File),false,false);
  }else if(CaptureId>=372){UE_LOG(LogTemp,Display,TEXT("SKY_FILM_COMPLETE"));FPlatformMisc::RequestExit(false);}
  return;
 }
 struct FShot {double Time;int Camera;float Angle,Elev,Dist;const TCHAR* File;};
 const FShot Shots[]={
  {1.5,9,0,0,0,TEXT("Sun")},
  {2.3,2,0,0,0,TEXT("Heat")},
  {3.1,1,0,0,0,TEXT("Pilot")},
  {4.4,9,0,0,0,TEXT("Bank")},
  {5.6,4,57,26,2470,TEXT("Turn")},
  {6.5,5,0,0,0,TEXT("Wing")},
  {7.9,0,0,0,2630,TEXT("Flight")},
  {9.2,4,-32,17,HighStart?6200.f:2590.f,TEXT("Trail")},
  {11.8,9,0,0,2600,TEXT("Side")},
  {15.6,9,0,0,2600,TEXT("Daylight")},
  {16.5,1,0,0,2600,TEXT("DayPanel")}
 };
 if(CaptureId>=UE_ARRAY_COUNT(Shots)){UE_LOG(LogTemp,Display,TEXT("SKY_COMPLETE"));FPlatformMisc::RequestExit(false);return;}
 const FShot& Shot=Shots[CaptureId];
 if(CaptureId==8&&ShotClock<10.f)ShotClock=10.f;
 if(CaptureId>=9)Dusk=false;
 if(CaptureId==10)Hide=false;
 View=Shot.Camera;Orbit=Shot.Angle;Elevation=Shot.Elev;Range=Shot.Dist;
 if(HighStart&&CaptureId==4){Orbit=-69;Elevation=18;Range=6400;}
 if(T<Shot.Time)return;
 FString Name=FString(HighStart?TEXT("High"):TEXT(""))+Shot.File;
 UE_LOG(LogTemp,Display,TEXT("SKY_%s h=%.0f temp=%.1f ice=%d roll=%.2f ail=%.2f %.2f tail=%.2f %.2f"),*Name,S[8],S[25],IceSamples.Num(),S[5],S[26],S[27],S[28],S[29]);
 FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review")/(Name+TEXT(".png"))),false,false);
 CaptureId++;
}
