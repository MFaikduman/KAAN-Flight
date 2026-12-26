#include "KaanGame.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

void AKaanJet::EngineLight(float Dt){
 if(!GasMesh){
  auto Sheet=[this](const TCHAR* Asset){
   auto* Mesh=NewObject<UProceduralMeshComponent>(this);
   Mesh->SetupAttachment(RootComponent);Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   Mesh->SetCastShadow(false);Mesh->RegisterComponent();
   Mesh->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,Asset));return Mesh;
  };
  GasMesh=Sheet(TEXT("/Game/Flight/JetGas.JetGas"));GasShader=GasMesh->CreateDynamicMaterialInstance(0);
  for(int I=0;I<2;I++){
   auto* Pipe=Sheet(TEXT("/Game/Flight/CoreLiner.CoreLiner"));
   Liner[I]=Pipe->CreateDynamicMaterialInstance(0);
   Pipe->SetRelativeLocation(FVector(-784.,I?104.7:-104.7,-25.9));
   TArray<FVector> V,N;TArray<FVector2D> UV;TArray<int32> Ind;
   for(int J=0;J<=8;J++)for(int K=0;K<64;K++){
    double A=K*PI/32.,Q=J/8.,Y=Q*FMath::Cos(A),Z=Q*FMath::Sin(A);
    V.Add({4.-Q*Q*9.,Y*39.,Z*39.});N.Add({-1,0,0});UV.Add({.5+Y*.5,.5+Z*.5});
    if(J){int P=(J-1)*64+K,B=(J-1)*64+(K+1)%64;Ind.Append({P,B,P+64,P+64,B,B+64});}
   }
   Pipe->CreateMeshSection_LinearColor(0,V,Ind,N,UV,TArray<FLinearColor>(),TArray<FProcMeshTangent>(),false);
  }
 }
 float Flow=JetClock;
 if(FallShader)FallShader->SetScalarParameterValue(TEXT("FlowTime"),Flow);
 const float WaterLight=(1-.966f*NightMix)*(1-.58f*StormBlend)*(1-.24f*SunMix);
 for(auto* M:{FallShader,SprayShader})if(M)M->SetScalarParameterValue(TEXT("Warmth"),.68f*SunMix*(1.f-NightMix));
 if(FallShader)FallShader->SetScalarParameterValue(TEXT("WaterLight"),WaterLight);
 if(SprayShader)SprayShader->SetScalarParameterValue(TEXT("WaterLight"),WaterLight);
 if(RiverShader){RiverShader->SetScalarParameterValue(TEXT("FlowTime"),Flow);RiverShader->SetScalarParameterValue(TEXT("SkyPower"),(1-.4*SunMix)*(1-.89*NightMix)*(1-.45*StormBlend));}
 float Thrust=S[15]?0:float(S[9]);
 float Fire=FMath::SmoothStep(.879f,.995f,Thrust);
 for(int I=0;I<2;I++)if(Liner[I]){
  Liner[I]->SetScalarParameterValue(TEXT("FlowTime"),Flow+I*1.715f);
  Liner[I]->SetScalarParameterValue(TEXT("Incandescence"),.011f*FMath::SmoothStep(.48f,.89f,Thrust)+Fire*.79f);
 }
 GasMesh->SetVisibility(Fire>.01f);
 if(Fire<=.01f||!GasShader)return;
 GasShader->SetScalarParameterValue(TEXT("FlowTime"),Flow);
 FVector Local=GetActorTransform().InverseTransformPosition(Cam->GetComponentLocation());
 TArray<FVector> V,N;TArray<FVector2D> UV;TArray<int32> Ind;TArray<FLinearColor> C;
 for(int I=0;I<2;I++){
  FVector Exit(-826,I?104.7:-104.7,-25.9);
  FVector Sight=(Local-Exit).GetSafeNormal(),Across=(Sight^FVector::ForwardVector).GetSafeNormal(1.e-6,FVector::UpVector);
  float Angle=FMath::SmoothStep(.003,.11,1.-FMath::Abs(Sight.X));
  for(int J=0;J<=36;J++){
   double A=J/36.,Pulse=FMath::Sin(21*A-Flow*25+I*4.1);
   double Width=40.+8.*FMath::Sin(22*A)+A*36.+Pulse*3.;
   FVector P=Exit+FVector(-A*(170.+365.*Fire+19.*Pulse),A*Pulse*4.,A*FMath::Cos(A*18.-Flow*15)*6.);
   for(int K=0;K<3;K++){
    int B=V.Add(P+Across*((K-1)*Width));UV.Add({A,K*.5});N.Add(Sight);
    float Intensity=Fire*Angle*(.42+.038*Pulse);
    C.Add(FLinearColor(Intensity,Intensity,Intensity,1.));
    if(J&&K)Ind.Append({B-4,B-3,B,B-4,B,B-1});
   }
  }
 }
 if(GasMesh->GetProcMeshSection(0))GasMesh->UpdateMeshSection_LinearColor(0,V,N,UV,C,TArray<FProcMeshTangent>());
 else GasMesh->CreateMeshSection_LinearColor(0,V,Ind,N,UV,C,TArray<FProcMeshTangent>(),false);
}

void AKaanJet::ReviewAlpine(float Dt){
 static float TimerQA=0;TimerQA+=Dt;
 if(Failed||TimerQA>155||S[15]){UE_LOG(LogTemp,Error,TEXT("ALPINE_FAIL time=%.1f h=%.1f"),S[11],S[8]);FPlatformMisc::RequestExit(false);return;}
 if(!Ready)return;
 Hide=true;
 if(Valley&&FParse::Param(FCommandLine::Get(),TEXT("ValleyFilm"))){
  double T=S[11]-66.;
  View=0;Range=2570;
  if(FParse::Param(FCommandLine::Get(),TEXT("GlassFilm"))){
   if(T<5.4)View=1;
   else if(T<9.7){View=4;Orbit=-136.+(T-5.4)*16.;Elevation=5.+(T-5.4)*1.12;Range=2810;}
  }else{
   if(T>=4.35&&T<8.05)View=1;
   if(T>=8.05){View=4;Orbit=162.-(T-8.05)*6;Elevation=13;Range=2380;}
  }
  if(T>=1.45&&CaptureId<288){
   FString File=FString::Printf(TEXT("ValleyCapture/frame_%04d.png"),CaptureId++);
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/File),false,false);
  }else if(CaptureId>=288){UE_LOG(LogTemp,Display,TEXT("VALLEY_CAPTURE_OK"));FPlatformMisc::RequestExit(false);}
  return;
 }
 struct FAngle{double T;int Id;float Az,El,Distance;const TCHAR* File;};
 const FAngle Tour[]={
 {68.65,0,165,9,1960,TEXT("Valley")},
 {70.2,1,165,9,1960,TEXT("ValleyCockpit")},
 {71.3,4,-141,15,2270,TEXT("Falls")},
 {73,0,168,11,2280,TEXT("Canyon")},
 {77.5,4,144,8,2150,TEXT("River")},
 {81.1,4,127,16,2490,TEXT("Cascade")},
 {84.5,9,140,10,2380,TEXT("Alps")},
 {94.9,4,-131,5,2510,TEXT("Cliff")},
 {103,0,160,12,2180,TEXT("Bend")},
 {119.5,0,160,12,2240,TEXT("GoldValley")}
 };
 const FAngle FieldShots[]={
 {2.3,0,163,11,2130,TEXT("Hangar")},
 {3.8,4,178,6,1340,TEXT("Cold")},
 {5.4,4,139,9,1980,TEXT("HangarMetal")},
 {14.,4,176,7,1560,TEXT("Taxi")},
 {32.5,4,175,8,1760,TEXT("Ignition")},
 {36,2,161,11,2220,TEXT("JetHeat")},
 {40.5,4,126,9,2330,TEXT("Takeoff")},
 {44.2,0,173,11,2450,TEXT("Departure")},
 {60.2,0,170,11,2370,TEXT("Morning")},
 {97.,9,173,10,2420,TEXT("Noon")}
 };
 if(ScenicStep>=10){UE_LOG(LogTemp,Display,TEXT("ALPINE_OK"));FPlatformMisc::RequestExit(false);return;}
 const FAngle& Shot=Valley?Tour[ScenicStep]:FieldShots[ScenicStep];
 if(!Valley&&ScenicStep==3){Flying=true;OpenRequested=false;}
 if(Valley&&ScenicStep>=9)Dusk=true;
 View=Shot.Id;Orbit=Shot.Az;Elevation=Shot.El;Range=Shot.Distance;
 if((Flying?S[11]:TimerQA)<Shot.T)return;
 UE_LOG(LogTemp,Display,TEXT("ALPINE_%s t=%.1f x=%.1f y=%.1f power=%.2f h=%.1f"),Shot.File,S[11],S[0],S[1],S[9],S[8]);
 FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review")/(FString(Shot.File)+TEXT(".png"))),false,false);
 ScenicStep++;
}
