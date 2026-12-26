#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "KaanGame.h"
#include "Async/Async.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/VolumetricCloudComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
namespace {
struct FStripMesh{
 TArray<FVector> V,N;
 TArray<FLinearColor> C;
 TArray<FVector2D> UV;
 TArray<int32> Tr;
 void Quad(FVector A,FVector B,FVector D,FVector E,FLinearColor Tint){
  int32 I=V.Num();
  FVector Normal=((B-A)^(E-A)).GetSafeNormal();
  V.Append({A*100,B*100,D*100,E*100});
  float U=(B-A).Size()/8, W=(E-A).Size()/8;
  UV.Append({{0,0},{U,0},{U,W},{0,W}});
  for(int K=0;K<4;K++){C.Add(Tint);N.Add(Normal);}
  Tr.Append({I,I+2,I+1,I,I+3,I+2});
 }
 void Tile(double X,double Y,double Z,double L,double W,FLinearColor Color){
  FVector A(X-L/2,Y-W/2,Z),B(L,0,0),D(0,W,0);
  Quad(A,A+B,A+B+D,A+D,Color);
 }
 void Box(double X,double Y,double Z,double L,double W,double H,FLinearColor Color){
  FVector A(X-L/2,Y-W/2,Z-H/2),B=A+FVector(L,0,0),D=B+FVector(0,W,0),E=A+FVector(0,W,0),T(0,0,H);
  Quad(A,B,B+T,A+T,Color);Quad(B,D,D+T,B+T,Color);Quad(D,E,E+T,D+T,Color);Quad(E,A,A+T,E+T,Color);
  Quad(A+T,B+T,D+T,E+T,Color);Quad(E,D,B,A,Color);
 }
 void Build(UProceduralMeshComponent* M,int Index,const TCHAR* Name){
  M->CreateMeshSection_LinearColor(Index,V,Tr,N,UV,C,TArray<FProcMeshTangent>(),false);
  M->SetMaterial(Index,LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Flight/%s.%s"),Name,Name)));
 }
};
}
namespace Highlands {
static double Bend(double X){
 return 165.*FMath::Sin((X-4750.)/1920.)+120.*FMath::Sin(X/543.)+60.*FMath::Sin(X/286.)+14.*FMath::Cos(X/126.)+720.*(1.-FMath::SmoothStep(2700.,5040.,X));
}
static double Basin(double X){
 double Center=14100.,Radius=1610.;
 if(X>23800.){
  double N=FMath::FloorToDouble((X-23800.)/24480.);
  Center=23800.+N*24480.+8360.+340.*FMath::Sin(4.7*N);
  Radius=1570.+220.*FMath::Cos(1.8*N);
 }
 return 1.-FMath::SmoothStep(.25,1.,FMath::Abs(X-Center)/Radius);
}
static double Bank(double X){
 return 77.+25.*FMath::Sin(X/275.)+13.*FMath::Sin(X/113.)+11.*FMath::Sin(X/801.)+6.*FMath::Sin(X/53.)+3.*FMath::Cos(X/29.)+Basin(X)*(558.+74.*FMath::Sin(.005*X)+32.*FMath::Cos(.024*X));
}
static double Glacier(double X,double D){
 if(X<5600.||D<2200.||D>8350.)return 0.;
 double Rift=FMath::Sin((X-14300.+380.*FMath::Sin(D*.0015)+143.*FMath::Sin(.0037*D))*.000201);
 return (1.-FMath::SmoothStep(.04,.16,FMath::Abs(Rift)))*FMath::SmoothStep(2200.,3580.,D)*(1.-FMath::SmoothStep(6750.,8350.,D));
}
static double Span(double K){
 double A=FMath::Abs(K);
 return FMath::Sign(K)*(A*10.+.22*FMath::Square(FMath::Max(0.,A-22.))+.041*FMath::Pow(FMath::Max(0.,A-160.),3.)+.009*FMath::Pow(FMath::Max(0.,A-215.),4.));
}
struct FDrop{double X,Sign,Height,Width;};
constexpr FDrop Drops[]={{6500,1,488,54},{8620,-1,595,38},{11550,1,421,37},{16500,-1,671,61},{24050,1,611,43},{31300,-1,513,58}};
}
// Landscape data only. Background jobs do not access UObjects or the player.
namespace Highlands {
static constexpr double Origin=23800., Width=8160.;
static int Sector(double X){return FMath::FloorToInt((X-Origin)/Width);}
static FDrop Extra(int Tile){
 return {Origin+(Tile+.5)*Width+1290.*FMath::Sin(2.149*Tile),Tile%2?1.:-1.,480.+152.*FMath::Sin(Tile*1.47),43.+12.*FMath::Cos(Tile*3.19)};
}
static TArray<FDrop> LocalDrops(int Tile){
 TArray<FDrop> Out;
 for(const auto& D:Drops)if(FMath::Max(-1,Sector(D.X))==Tile)Out.Add(D);
 if(Tile>0)Out.Add(Extra(Tile));
 return Out;
}
}
namespace Highlands {
static double Wall(double X,double SignedD){
 const double D=FMath::Abs(SignedD);
 double Raw=D-Bank(X);
 double A=FMath::SmoothStep(2100.,5270.,X);
 double Runway=1.-FMath::SmoothStep(25.,460.,FMath::Abs(Bend(X)+SignedD)-95.) ;
 if(X<4290.&&Runway>.999&&X>-740.)return -.4;
 double Base=-13.+13.*FMath::SmoothStep(-21.,11.,Raw);
 if(Raw<0.)return Base;
 double U=X*.00029,V=SignedD*.00032;
 auto Noise=[](double X0,double Y0){return double(FMath::PerlinNoise2D({X0,Y0}));};
 double W=Noise(U*.84,V*.72);
 double G=Noise(U*1.77+W,V*1.9);
 double Large=Noise(.41*U+11.6,V*.29);
 double Spur=1.-FMath::Abs(Noise(U*1.88+W+12,V*1.09+G*.52));
 double Rib=1.-FMath::Abs(Noise(5.2*U+.41*G,3.1*V+W));
 double Peak=FMath::Square(Spur)*630.+FMath::Square(Rib)*339.+W*440.+G*242.+Large*1100.;
 double Crags=Noise(10*U+3*G,V*8)*109.+Noise(U*23,V*17)*42.+Noise(U*45,V*33)*26.;
 double Fold=Noise(8.7*U+.75*W,3.6*V+G);
 double Foot=375.+145.*W+142.*G+135.*FMath::Sin(X*.0013+V*2)+118.*Fold;
 double Gorge=FMath::SmoothStep(Foot,Foot+860.+360.*G,Raw);
 double Outer=FMath::SmoothStep(690.,4160.,Raw);
 double H=Base+FMath::SmoothStep(0.,600.,Raw)*(33.+38.*G+Crags*.173);
 H+=Gorge*(590.+Peak*.49+Crags)+Outer*(1170.+Peak*.77);
 H+=Gorge*(189.*Fold+73.*Noise(U*19.+Fold,V*11.)+34.*Noise(U*52.+2*G,V*25.));
 // Buttresses split along the fold, with worn shelves only on the steep inner wall.
 if(Raw>260.&&D<5350.){
  const double WallWeight=FMath::SmoothStep(260.,590.,Raw)*(1.-FMath::SmoothStep(2850.,5350.,D));
  const double Joint=1.-FMath::Abs(Noise(15.*U+Fold,5.7*V+.46*W));
  const double Fracture=Noise(U*34.+.73*Fold,V*19.+Joint*.25);
  const double Beds=H/116.+Fold+Noise(2.1*U,3.2*V);
  const double F= Beds-FMath::FloorToDouble(Beds);
  const double Shelf=FMath::SmoothStep(.23,.77,F)-F;
  H+=WallWeight*FMath::SmoothStep(45.,330.,H)*(83.*(Joint*Joint-.54)+38.*Fracture+66.*Shelf);
 }
 H+=FMath::SmoothStep(4100.,9850.,D)*(500.+Peak*.31);
 // Reduce sub-pixel ridges beyond the visible shoulder of the valley.
 double Remote=FMath::SmoothStep(9800.,31800.,D);
 H=FMath::Lerp(H,2200.+Large*1160.+W*640.+Peak*.29,Remote);
 H=FMath::Max(Base,H)*(.62+.38*A);
 if(D>2200.&&D<8350.){
  const double Ice=Glacier(X,SignedD);
  double Bed=1240.+(D-2200.)*.33+Crags*.21+Noise(U*24.,V*25.)*34.;
  H=FMath::Lerp(FMath::Max(H,(Bed+285.)*FMath::Sqrt(Ice)),Bed,Ice);
 }
 const int Tile=Sector(X);
 for(int K=0;K<(Tile>0?1:6);++K){
  const FDrop Fall=Tile>0?Extra(Tile):Drops[K];
  if(FMath::Abs(X-Fall.X)>740.||Fall.Sign*SignedD<0)continue;
  double Dx=FMath::Abs(X-Fall.X);
  double Cut=1.-FMath::SmoothStep(74.,490.,Dx);
  double Path=FMath::SmoothStep(470.,595.,D);
  double Bench=Fall.Height*Path+FMath::SmoothStep(740.,1420.,D)*530.;
  double Creek=FMath::Abs(X-Fall.X-19*FMath::Sin((D-240)*.022)*FMath::SmoothStep(0.,154.,240.-D));
  double Floor=FMath::Lerp(-13.,26.+G*21.,FMath::SmoothStep(Fall.Width*.49,Fall.Width*1.66,Creek));
  double Flank=FMath::SmoothStep(Fall.Width*.43,132.,Dx);
  double Rim=Floor+Bench+Flank*FMath::SmoothStep(352.,585.,D)*(Rib*85.+Crags*.65+32.*Noise(U*48.,V*37.));
  Rim+=FMath::SmoothStep(94.,349.,Dx)*(Rib*63.+Crags*.61);
  H=FMath::Lerp(H,Rim,Cut*(1.-FMath::SmoothStep(940.,1820.,D)));
 }
 double Gravel=FMath::PerlinNoise2D({X/46.,SignedD/39.});
 H+=FMath::SmoothStep(0.,50.,Raw)*(1.-FMath::SmoothStep(110.,600.,Raw))*Gravel*5.6;
 double Flat=Runway*(1-FMath::SmoothStep(4290.,5210.,X))*FMath::SmoothStep(-1450.,-740.,X);
 return FMath::Lerp(H,-.4,Flat);
}
}
float AKaanJet::RiverBed(double X,double Y) const{
 return FMath::Max(-6.,Highlands::Wall(X,Y-Highlands::Bend(X)));
}
#include "Landscape.inl"
void AKaanJet::Airfield(){
 AActor* Field=GetWorld()->SpawnActor<AActor>();
 auto* Surface=NewObject<UProceduralMeshComponent>(Field);
 Field->SetRootComponent(Surface);Surface->SetCollisionEnabled(ECollisionEnabled::NoCollision);Surface->RegisterComponent();
 auto Attach=[Field,Surface](USceneComponent* C){C->SetupAttachment(Surface);C->RegisterComponent();};
 Light=NewObject<UDirectionalLightComponent>(Field);Light->SetMobility(EComponentMobility::Movable);Attach(Light);
 Light->bCastCloudShadows=true;Light->CloudShadowStrength=.55f;Light->CloudShadowExtent=18.f;
 Light->SetAtmosphereSunLight(true);Light->SetDynamicShadowDistanceMovableLight(132000);Light->SetDynamicShadowCascades(4);
 Bounce=NewObject<UDirectionalLightComponent>(Field);Bounce->SetMobility(EComponentMobility::Movable);
 Bounce->SetCastShadows(false);Bounce->SetAtmosphereSunLight(false);Attach(Bounce);
 Bounce->SetWorldRotation(FRotator(-47,-33,0));Bounce->SetLightColor(FLinearColor(.67,.80,1));
 Atmo=NewObject<USkyAtmosphereComponent>(Field);Attach(Atmo);Atmo->SetMieScatteringScale(.004);
 Cloud=NewObject<UVolumetricCloudComponent>(Field);Attach(Cloud);Cloud->SetViewSampleCountScale(1.95f);
 auto* CloudBase=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flight/CloudSea.CloudSea"));
 if(CloudBase){
  CloudBase->EnsureIsComplete();
  UE_LOG(LogTemp,Display,TEXT("CLOUD15_READY %d"),int(CloudBase->IsComplete()));
  if(!CloudBase->IsComplete())CloudBase=nullptr;
 }
 if(auto* Base=CloudBase?CloudBase:LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/EngineSky/VolumetricClouds/m_SimpleVolumetricCloud_Inst.m_SimpleVolumetricCloud_Inst"))){
  auto* MID=UMaterialInstanceDynamic::Create(Base,Cloud);
  float Cover=0,Density=0,Scale=0;
  Base->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Cloud_GlobalCoverage")),Cover);
  Base->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Cloud_GlobalDensity")),Density);
  Base->GetScalarParameterValue(FMaterialParameterInfo(TEXT("Layout_CloudGlobalScale")),Scale);
  UE_LOG(LogTemp,Display,TEXT("KAAN Cloud coverage %.5f density %.5f scale %.5f"),Cover,Density,Scale);
  MID->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"),Weather==2?.09f:Cover+.166f);
  MID->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"),Density*2.72f);
  MID->SetScalarParameterValue(TEXT("Layout_CloudGlobalScale"),52.f);
  Cloud->SetMaterial(MID);
 }
 Cloud->SetShadowTracingDistance(7);Cloud->SetbUsePerSampleAtmosphericLightTransmittance(true);
 Cloud->SetTracingStartMaxDistance(490.f);Cloud->SetTracingMaxDistance(184.f);Cloud->SetShadowViewSampleCountScale(.84f);
 Sky=NewObject<USkyLightComponent>(Field);Sky->SetMobility(EComponentMobility::Movable);Attach(Sky);Sky->SetIntensity(1.68f);
 Fog=NewObject<UExponentialHeightFogComponent>(Field);Attach(Fog);Fog->SetFogHeightFalloff(.052f);Fog->SetFogCutoffDistance(22000000.f);Fog->SetVolumetricFog(true);Fog->SetVolumetricFogDistance(22000);
 FRandomStream R(1527);
 FStripMesh Ground,Mark,Glow,Green,Metal,Panels,Apron;
 FLinearColor Chalk(.73,.72,.66),Ink(.026,.032,.038),Steel(.34,.41,.48),Wall(.53,.61,.71),Gold(.96,.50,.034);
 for(int I=-7;I<160;I++){
  for(int J=-3;J<3;J++){
   float A=R.FRandRange(.59,.66);
   Ground.Tile(I*25+12.5,J*10+5,0,25,10,{A,A*1.04f,A*1.1f});
  }
 }
 for(int I=-34;I<0;I++)for(int J=-9;J<9;J++){
  float A=R.FRandRange(.56,.63);Apron.Tile(I*7+3.5,J*7+3.5,.01,7,7,{A,A*.97f,A*.907f});
  Mark.Tile(I*7,J*7+3.5,.014,.024,7,Ink);Mark.Tile(I*7+3.5,J*7,.014,7,.024,Ink);
 }
 // Rubber deposits, expansion joints and inset runway lighting.
 for(int Side:{-1,1})for(int J=0;J<118;J++){
  double X=R.FRandRange(247,891),Y=Side*R.FRandRange(1.35f,5.84f);
  float V=R.FRandRange(.019f,.048f);
  Mark.Tile(X,Y,.013+J*.00006,R.FRandRange(10,121),R.FRandRange(.042f,.28f),{V,V*1.03f,V*1.07f});
 }
 for(int I=0;I<260;I++){
  Glow.Tile(I*15,.04,.043,.18,.09,I<210?FLinearColor(.64,.58,.44):FLinearColor(.74,.041,.006));
 }
 for(int I=0;I<66;++I)Mark.Tile(83+60*I,0,.027,30,.92,Chalk);
 Mark.Tile(-115,0,.027,214,.38,Ink);Mark.Tile(-115,0,.03,214,.19,Gold);
 for(int K:{-1,1}){
  Mark.Tile(2000,29*K,.022,4000,.42,Chalk);
  Mark.Tile(295,11*K,.024,45,6,Chalk);
  for(int J=0;J<6;++J)Mark.Tile(22,(2.35+3.35*J)*K,.025,32,1.94,Chalk);
  for(int I=0;I<9;I++)for(int J=0;J<3-I/3;++J)Mark.Tile(147+150*I,(8+J*2.6)*K,.025,20,1.36,Chalk);
  for(int I=0;I<100;++I)Glow.Box(40*I,30.5*K,.15,.21,.23,.2,{.86,.87,1});
  for(int I=0;I<80;++I)Glow.Box(-215+I*2.6,14*K,.10,.12,.12,.19,{.025,.24,1});
  for(int J=0;J<3;J++)Mark.Tile(-25+J*.55,7*K,.03,.25,14,Gold);
  for(int J=0;J<30;++J)Mark.Tile(-214+J*6.2,18*K,.035,4,.18,Chalk);
 }
 // Runway 36
 for(int K:{-1,1}){
  double Y=K*3.4;
  for(int N:{-1,0,1})Mark.Tile(53+7*N,Y,.035,1.6,4.9,Chalk);
  Mark.Tile(53,Y+(K>0?-1.72:1.72),.035,14,1.47,Chalk);
  if(K>0)Mark.Tile(49.5,Y+1.72,.035,7,1.47,Chalk);
 }
 // Hangar, rails and roof trusses
 const auto Hangar=[&](double X,double Y){
  Panels.Box(X-37,Y,7,.4,50,14,Steel);Panels.Box(X,Y,14.1,75,50,.38,Steel);
  for(int Side:{-1,1}){
   double S=Side;Panels.Box(X,Y+25*S,7,74,.32,14,Wall);
   Metal.Box(X,Y+24.76*S,1,74,.2,2,Ink);
   for(int J=0;J<123;++J)Metal.Box(X-36.6+J*.60,Y+24.73*S,7.85,.09,.22,12,Steel);
   for(int J=-4;J<=4;++J){
    double Q=X+J*8.9;
    Metal.Box(Q,Y+24.23*S,7,.62,.8,14,Steel);
    Metal.Box(Q,Y+24.18*S,1.44,.74,.98,2.88,Ink);
    for(int K=0;K<5;K++)Metal.Box(Q,Y+24.18*S,.46+K*.46,.76,1,.21,Gold);
    Metal.Box(Q,Y+S*12,13.45,.56,25,.71,Steel);
    Glow.Box(Q,Y+S*9,12.79,4,.22,.1,{.27,.255,.249});
    for(int K=0;K<7;K++)Glow.Box(Q-3.3+K*1.1,Y+S*24.38,10.9,.98,.1,1.73,{.051,.068,.089});
    if(Y==0&&J%2==0){
     auto* L=NewObject<UPointLightComponent>(Field);L->SetMobility(EComponentMobility::Movable);
     L->SetIntensity(9600);L->SetSourceRadius(62);L->SetSourceLength(215);L->SetAttenuationRadius(2150);L->SetCastShadows(false);L->SetLightColor({1,.945,.87});
     Attach(L);L->SetRelativeLocation(FVector(Q,Y+S*9,12.65)*100);
    }
   }
   Metal.Box(X+37,Y+S*22,7,.64,6,14,Steel);
   Metal.Box(X+37,Y+S*19,7,.67,.3,14,Gold);
  }
 };
 Hangar(-170,0);
 for(int Sign:{-1,1}){
  for(int I=0;I<18;I++){
   double X=-203+I*3.96;
   Metal.Box(X,Sign*23.6,10.13,.05,.05,1.33,Steel);
   Metal.Box(X,Sign*23.91,6.7,.052,.47,4.7,Ink);
  }
  for(int K=0;K<2;K++)Metal.Box(-170,Sign*23.61,10.15+.45*K,72,.055,.057,Steel);
  for(int K=0;K<6;K++){
   double Y=Sign*(3.+K*3.6);
   Metal.Box(-206.5,Y,6.9,.32,.22,13.8,Steel);
   Metal.Box(-206.28,Y,1.09,.23,3.6,2.18,Ink);
  }
  Mark.Tile(-169,Sign*14.8,.038,71,.29,Ink);
  for(int I=0;I<350;I++)Metal.Box(-204+I*.2,Sign*14.8,.042,.041,.292,.012,Steel);
 }

 auto* Key=NewObject<UPointLightComponent>(Field);Key->SetMobility(EComponentMobility::Movable);
 Key->SetIntensity(44.f);Key->SetSourceRadius(90);Key->SetAttenuationRadius(2390);
 Key->SetLightColor({1,.87,.72});Attach(Key);Key->SetRelativeLocation({-16650,255,970});
 // Recessed wall girders, service walkway and exclusion markings.
 for(int SideSign:{-1,1}){
  for(int N=0;N<3;N++)Metal.Box(-170,SideSign*24.31,4.2+N*.27,73,.19,.11,N==1?Gold:Ink);
  Metal.Box(-170,23.9*SideSign,9.44,73,.6,.15,Steel);
  for(int J=-4;J<4;J++){
   double A=-170+J*8.9;
   for(int I=0;I<2;I++){
    FVector B(A,23.78*SideSign,I?4.9:9.35),C(A+8.9,23.78*SideSign,I?9.35:4.9),D(0,0,.17);
    Metal.Quad(B,C,C+D,B+D,Steel);Metal.Quad(C,B,B+D,C+D,Steel);
   }
   Glow.Box(A,23.71*SideSign,3.16,.94,.16,.09,{.83,.35,.045});
  }
  Mark.Tile(-170,11.2*SideSign,.033,57,.14,Gold);
  for(int I=0;I<21;I++)Mark.Tile(-197+I*2.7,10.87*SideSign,.034,1.33,.045,Gold);
  for(int I=0;I<10;I++){
   Mark.Tile(-182+I*2.5,8.15*SideSign,.035,1.28,.085,Chalk);
   Mark.Tile(-158.86+I*.38,16.3*SideSign,.033,.21,2.45,Chalk);
  }
  for(int I=-1;I<2;I++){
   double Q=-170+I*3.75;
   Metal.Box(Q,19.45*SideSign,.49,2.16,.78,.8,Ink);
   Metal.Box(Q,19.45*SideSign,.91,2.17,.8,.05,Steel);
   for(int K=0;K<6;K++)Metal.Box(Q,19.04*SideSign,.21+.116*K,2.02,.05,.092,{.17,.04,.018});
   for(int K:{-1,1})Metal.Box(Q+K*.82,19.45*SideSign,.095,.14,.61,.19,Ink);
  }
 }
 // A single continuous river bed, with denser samples near the flight path.
 FValleyPatch BasePatch;BasePatch.Make(-1,17);
 auto& Mount=BasePatch.Mount;auto& River=BasePatch.River;
 auto& Falls=BasePatch.Falls;auto& Mist=BasePatch.Mist;
 auto* Terrain=NewObject<UProceduralMeshComponent>(Field);
 Terrain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Terrain->SetCastShadow(false);Attach(Terrain);
 BasePatch.ShadowRelief(Terrain,6);
 Ground.Build(Surface,0,TEXT("TarmacPBR"));Mark.Build(Surface,1,TEXT("Lines"));
 Glow.Build(Surface,2,TEXT("Lights"));Mount.Build(Terrain,0,TEXT("Highlands"));
 RidgeShader=Terrain->CreateDynamicMaterialInstance(0);
 Metal.Build(Surface,4,TEXT("SteelBeams"));Apron.Build(Surface,5,TEXT("ApronPBR"));Panels.Build(Surface,6,TEXT("AluPanels"));
 River.Build(Terrain,1,TEXT("AlpineRiver"));RiverShader=Terrain->CreateDynamicMaterialInstance(1);
 Falls.Build(Terrain,2,TEXT("CascadeFoam"));FallShader=Terrain->CreateDynamicMaterialInstance(2);
 Mist.Build(Terrain,3,TEXT("FallSpray"));SprayShader=Terrain->CreateDynamicMaterialInstance(3);
 RefitBiome(-1,BasePatch.Instances);
 Rain=NewObject<UProceduralMeshComponent>(this);Rain->SetupAttachment(Cam);Rain->RegisterComponent();Rain->SetCastShadow(false);
 for(int I=0;I<540;++I){
  FVector A(R.FRandRange(1,7),R.FRandRange(-5,5),R.FRandRange(-3,3));
  FVector B(0,.003,0),D(.03,0,-.09);Green.Quad(A,A+B,A+B+D,A+D,{.65,.73,.82});
 }
 Green.Build(Rain,0,TEXT("M_Rain"));
}
void AKaanJet::Atmosphere(){
 Cloud->SetLayerBottomAltitude(Weather==2?.53f:Weather==3?.75f:HighStart?3.58f:Valley?1.64f:.49f);
 Cloud->SetLayerHeight(Weather==2?1.75f:HighStart&&Weather==0?2.83f:1.39f);
 Cloud->SetViewSampleCountScale(2.35f);
 Rain->SetVisibility(Weather==2);WeatherLight();Sky->RecaptureSky();
}
void AKaanJet::Climate(float Dt){
 const float OldNight=NightMix;
 NightMix=FMath::FInterpConstantTo(NightMix,Night?1.f:0.f,Dt,.42f);
 const float OldSun=SunMix;
 if(DayCycle){
  DayPhase=FMath::Min(1.f,DayPhase+Dt/240.f);
  if(DayPhase>=1){DayCycle=false;Dusk=true;}
 }
 const float Goal=DayCycle?FMath::Square(2.f*DayPhase-1.f):(Dusk?1.f:0.f);
 SunMix=FMath::FInterpConstantTo(SunMix,Goal,Dt,.38f);
 UpperAir=FMath::SmoothStep(2400.f,9000.f,float(S[8]));
 StormBlend=FMath::FInterpConstantTo(StormBlend,Storm?1.f:0.f,Dt,.25f);
 CloudDepth=FMath::FInterpTo(CloudDepth,float(VaporMix),Dt,4.2f);
 const float Speed=FMath::SmoothStep(10.f,280.f,float(S[43]));
 const float Wet=(Weather==2&&S[0]>-133)?(1.-FMath::SmoothStep(1450.,2260.,S[8]))*(1.1-.44*Speed+.25*StormBlend):0.;
 WetGlass=FMath::FInterpTo(WetGlass,Wet,Dt,Wet>WetGlass?1.9f:.47f+1.5f*Speed);
 SlipTime+=Dt*FMath::Lerp(-.53f,13.8f,Speed);
 Flash*=FMath::Exp(-Dt*6.6f);
 if(Storm&&Flying&&Ready){
  NextFlash-=Dt;
  if(NextFlash<=0){
   Flash=1;NextFlash=12.f+4.f*FMath::Sin(JetClock*.67f);
   ThunderDelay=2.3+1.2*FMath::Cos(JetClock*.78);
  }
 }
 if(ThunderDelay>0){ThunderDelay-=Dt;if(ThunderDelay<=0)ThunderAge=0;}
 if(RidgeShader){
  RidgeShader->SetScalarParameterValue(TEXT("FlowTime"),JetClock);
  RidgeShader->SetScalarParameterValue(TEXT("Shade"),Weather==1?.09f:.225f+.096f*StormBlend);
 }
 if(SprayShader)SprayShader->SetScalarParameterValue(TEXT("FlowTime"),JetClock);
 WeatherLight();
 if((OldSun!=SunMix&&(SunMix==0||SunMix==1))||(OldNight<1.f&&NightMix==1.f))Sky->RecaptureSky();
}
void AKaanJet::WeatherLight(){
 const float Sun[]={10,13,3.1f,6.3f},Density[]={.00108f,.00168f,.0042f,.0065f};
 float T=FMath::SmoothStep(0.f,1.f,SunMix);
 auto Mix=[T](float A,float B){return FMath::Lerp(A,B,T);};
 const float Dawn=DayCycle?1.f-FMath::SmoothStep(.25f,.51f,DayPhase):0.f;
 const FRotator SunDirection(Mix(Weather==0?-32:-23,-4.8f),Mix(-106,-171+134*Dawn),0);
 if(!DayCycle||!Light->GetComponentRotation().Equals(SunDirection,.10f))Light->SetWorldRotation(SunDirection);
 Light->SetLightColor(FMath::Lerp(Weather==0?FLinearColor(1,.975,.947):FLinearColor(.96,.966,1),FLinearColor(1,.81-.09*Dawn,.64+.046*Dawn),T));
 Light->SetIntensity(Sun[Weather]*Mix(1,2.21f)*(1-.46*CloudDepth)*(1-.56*StormBlend)+Flash*4.2f);
 Light->SetLightSourceAngle(Mix(.6f,1.18f));
 Atmo->SetMieScatteringScale(Mix(.004f,.0057f));Atmo->SetMieAnisotropy(Mix(.8f,.84f));
 Fog->SetStartDistance(FMath::Lerp(Weather==2?8200.f:12600.f,2350.f,CloudDepth));Fog->SetFogMaxOpacity(Weather==3?.85f:.78f);Fog->SetFogDensity(Density[Weather]*Mix(1,.63f)*(1.f-.87f*UpperAir)+CloudDepth*.008f+.001f*StormBlend);
 Fog->SetFogInscatteringColor(FMath::Lerp(Weather==0?FLinearColor(.52,.59,.69):FLinearColor(.38,.44,.53),FLinearColor(.52,.406,.357),T));
 Sky->SetIntensity(Mix(1.68f,2.34f)*(1-.32f*StormBlend-.16f*CloudDepth));
 Bounce->SetIntensity(Mix(.85f,1.99f)*FMath::Min(Sun[Weather]/7.f,1.f)+2.95f*Flash);
 Atmo->SetAerialPespectiveViewDistanceScale(Mix(.81f,1.38f)+.57f*UpperAir);
 if(auto* M=Cast<UMaterialInstanceDynamic>(Cloud->GetMaterial())){
  M->SetScalarParameterValue(TEXT("CloudSeconds"),JetClock);
  const float Covers[]={-.185f,-.22f,.034f,-.097f};
  const float Clouds[]={.018f,.016f,.012f,.014f};
  M->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"),Clouds[Weather]+.012f*StormBlend);
  M->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"),FMath::Lerp(Covers[Weather],Weather==0?-.106f:Covers[Weather]-.038f,T)+.164f*UpperAir);
 }
 auto& PP=Cam->PostProcessSettings;
 PP.BloomIntensity=Mix(.27f,.42f)+Flash*.17f;PP.AutoExposureBias=Mix(-.23f,-.15f)-.41f*CloudDepth-.19f*StormBlend+.36f*Flash;
 PP.bOverride_ScreenSpaceReflectionQuality=true;PP.ScreenSpaceReflectionQuality=85;
 PP.bOverride_ScreenSpaceReflectionIntensity=true;PP.ScreenSpaceReflectionIntensity=94;
 PP.bOverride_LensFlareIntensity=true;PP.LensFlareIntensity=Mix(.018f,.033f);
 PP.bOverride_ColorGainShadows=true;PP.ColorGainShadows=FVector4(1-.045*T,1+.016*T,1+.105*T,1);
 PP.ColorSaturation=FVector4(.967+.05*T,.96+.025*T,.966+.03*T,1);
 Twilight();

}
// Ambient occlusion under the fuselage and tires. World-space ground plane.
void AKaanJet::ContactShadows(){
 if(!Contact){
  Contact=NewObject<UProceduralMeshComponent>(this);
  Contact->SetupAttachment(RootComponent);Contact->SetAbsolute(true,true,true);
  Contact->SetCollisionEnabled(ECollisionEnabled::NoCollision);Contact->SetCastShadow(false);
  Contact->RegisterComponent();
  Contact->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flight/ContactShade.ContactShade")));
 }
 bool NearField=S[8]<4;
 Contact->SetVisibility(NearField);
 if(!NearField)return;
 Contact->SetWorldLocation(FVector(S[0]*100,S[1]*100,5.1));
 Contact->SetWorldRotation(FRotator(0,S[4],0));
 TArray<FVector> V,N;TArray<FLinearColor> C;TArray<int32> Tr;
 auto Patch=[&](float X,float Y,float L,float W,float Opacity){
  int Base=V.Num();
  for(int I=0;I<=7;I++)for(int J=0;J<40;J++){
   float R=I/7.f,A=J*PI/20;
   V.Emplace(X+R*L*FMath::Cos(A),Y+R*W*FMath::Sin(A),0);
   N.Add(FVector::UpVector);
   C.Emplace(.003,.004,.006,Opacity*FMath::Square(1-R*R));
   if(I){
    int A0=Base+40*(I-1)+J,A1=Base+40*(I-1)+(J+1)%40;
    Tr.Append({A0,A1,A0+40,A1,A1+40,A0+40});
   }
  }
 };
 float Ground=1-FMath::SmoothStep(.0,.35,S[8]),Body=1-FMath::SmoothStep(.1,4.,S[8]);
 Patch(-80,0,1110,377,.78*Body);Patch(-285,0,439,687,.46*Body);
 Patch(402,0,76,45,.91*Ground*(1-FMath::SmoothStep(.3,3.,S[3])));
 for(int Side:{-1,1}){
  Patch(-236.5,Side*201,88,45,.94*Ground);
  Patch(-236.5,Side*201,225,123,.27*Body);
 }
 if(!Contact->GetNumSections())Contact->CreateMeshSection_LinearColor(0,V,Tr,N,TArray<FVector2D>(),C,TArray<FProcMeshTangent>(),false);
 else Contact->UpdateMeshSection_LinearColor(0,V,N,TArray<FVector2D>(),C,TArray<FProcMeshTangent>());
}
// Additional cockpit fittings are measured in centimetres in the source mesh.
void AKaanJet::Cockpit(){
 auto* Deck=NewObject<UProceduralMeshComponent>(this);
 Deck->SetupAttachment(RootComponent);Deck->SetCollisionEnabled(ECollisionEnabled::NoCollision);
 Deck->SetRelativeScale3D(FVector(.01));Deck->RegisterComponent();
 FStripMesh Trim,Chrome,Indicators;
 FLinearColor Charcoal(.056,.069,.082),Soft(.042,.048,.052),Black(.009,.012,.017),Rim(.109,.127,.14),Nickel(.24,.265,.258);
 auto Bolt=[&](FVector P,double Size){
  for(int I=0;I<8;I++){
   double A=I*PI/4,B=A+PI/4;
   FVector U(0,Size*FMath::Cos(A),Size*FMath::Sin(A)),V(0,Size*FMath::Cos(B),Size*FMath::Sin(B)),D(-.14,0,0);
   Chrome.Quad(P+V,P+U,P+D+U*.78,P+D+V*.78,Nickel);
   Chrome.Quad(P+D+V*.78,P+D+U*.78,P+D+U*.2,P+D+V*.2,Rim);
  }
 };
 // Coaming with a rounded leather lip and a double seam.
 for(int J=0;J<12;J++){
  auto Edge=[](double T){
   return FVector(589.7-1.15*FMath::Sin(T),-34.1,61.91+1.15*FMath::Cos(T));
  };
  FVector A=Edge(J*PI/12),B=Edge((J+1)*PI/12),D(0,68.2,0);
  Trim.Quad(A,B,B+D,A+D,Soft);
 }
 for(int I=0;I<96;I++)
  Chrome.Box(588.51,-33.5+.7*I,62.14,.035,.39,.067,Rim);
 for(double Side:{-1.,1.}){
  // Recessed ventilation louvers along the windshield, grip rails and locking plates.
  Trim.Box(603,Side*22,63.14,16,8,1.26,Charcoal);
  Trim.Box(602,Side*22,63.83,13.5,6.5,.21,Black);
  for(int I=0;I<18;I++)Chrome.Box(595.9+I*.72,Side*22,64.04,.25,6,.22,Rim);
  for(int I=0;I<3;I++){
   Chrome.Box(594,Side*(17+I*5),63.28,6,.082,.21,Rim);
   Bolt({588.1,Side*34.0,54.9-9*I},.57);
  }
  Trim.Box(570,Side*46.7,51.8,81,2.18,1.68,Soft);
  Chrome.Box(574,Side*46.8,52.7,69,.28,.19,Nickel);
  for(int I=0;I<5;I++){
   double A=544+I*14;
   Trim.Box(A,Side*45.2,52.3,5.4,2.1,1.05,Charcoal);
   Chrome.Box(A,Side*45.1,52.9,4.6,1.27,.24,Rim);
   Chrome.Box(A,Side*45.1,53.08,2.2,.48,.13,Black);
  }
  Trim.Box(582,Side*37.6,44,11.5,6.5,15,Soft);
  for(int I=0;I<7;I++){
   double Z=38.+I*1.78;
   Chrome.Box(576.12,Side*37.6,Z,.12,5.8,1.22,Black);
   bool Active=I==5||I==1;
   if(Active)Indicators.Box(575.98,Side*37.6,Z,.11,3.82,.29,I==1?FLinearColor(.008,.105,.071):FLinearColor(.14,.067,.009));
   else Chrome.Box(576,Side*37.6,Z,.12,3.71,.17,Rim);
  }
  Trim.Box(589.44,Side*31.75,29.1,1.6,2.54,20.2,Charcoal);
  for(int J=0;J<6;J++){
   double Z=21.4+3*J;
   Chrome.Box(588.37,Side*31.75,Z,.68,1.77,2.3,Black);
   Chrome.Box(587.99,Side*31.75,Z,.08,.75,.18,Nickel);
  }
  for(int J=0;J<3;J++){
   Bolt({587.1,Side*33.1,54.8-12*J},.36);
   Trim.Box(555+J*7.6,Side*41.2,52.3,5.9,4.5,1,Charcoal);
   Chrome.Box(555+J*7.6,Side*41.2,52.97,2.3,1.65,.48,Black);
   Chrome.Box(555.6+J*7.6,Side*41.2,53.6,.55,.5,1.6,Nickel);
  }
  // HUD mount collars.
  Trim.Box(607,Side*15.95,65.2,5.3,3.1,3.9,Charcoal);
  Bolt({604.25,Side*15.95,65.25},.47);
  for(int I=0;I<9;I++)Chrome.Box(604.28,Side*15.95,63.3+.21*I,.12,2.48,.071,Black);
 }
 FStripMesh Lens;
 // A recessed collimator with a stepped machined bezel below the combiner.
 const FVector OpticalCentre(601.2,0,65.28);
 auto RingPoint=[&](int Index,double Radius,double Rise){
  const double A=Index*PI/40.;
  return OpticalCentre+FVector(Radius*.76*FMath::Cos(A),Radius*FMath::Sin(A),Rise);
 };
 Trim.Box(601.2,0,64.59,12.6,18.7,1.29,Black);
 for(int I=0;I<80;I++){
  auto Lip=[&](FStripMesh& Part,double R,double R2,double Z,double Z2,FLinearColor Colour){
   Part.Quad(RingPoint(I,R,Z),RingPoint(I+1,R,Z),RingPoint(I+1,R2,Z2),RingPoint(I,R2,Z2),Colour);
  };
  Lip(Chrome,7.8,7.44,.01,.42,Rim);
  Lip(Trim,7.44,6.89,.42,.42,Black);
  Lip(Chrome,6.89,6.72,.42,.16,Nickel);
  Lip(Trim,6.72,6.24,.16,.11,Charcoal);
  for(int J=0;J<7;J++){
   double R=6.24-J*.89,U=R-.89;
   Lip(Lens,R,U,.36-.006*R*R,.36-.006*U*U,FLinearColor(.021,.049,.064));
  }
 }
 for(double Side:{-1.,1.}){
  for(double X:{596.1,606.3}){
   Chrome.Box(X,Side*8.18,65.29,.63,.63,.08,Rim);
   Trim.Box(X,Side*8.18,65.36,.081,.49,.051,Black);
  }
  // Circular ridges on the four original panel controls.
  for(int K=0;K<2;K++){
   const double Y=Side*(25.6+5.5*K);
   auto DialPoint=[Y](int I,double R,double X){
    const double Angle=I*PI/32.;
    return FVector(X,Y+R*FMath::Cos(Angle),54.+R*FMath::Sin(Angle));
   };
   for(int J=0;J<64;J++){
    const double R=J%2?2.035:2.147,R2=J%2?2.147:2.035;
    Chrome.Quad(DialPoint(J,R,591.51),DialPoint(J+1,R2,591.51),DialPoint(J+1,R2,589.68),DialPoint(J,R,589.68),J%2?Soft:Charcoal);
    Chrome.Quad(DialPoint(J,R,589.68),DialPoint(J+1,R2,589.68),DialPoint(J+1,1.81,589.51),DialPoint(J,1.81,589.51),Rim);
    Trim.Quad(DialPoint(J,1.81,589.51),DialPoint(J+1,1.81,589.51),DialPoint(J+1,.05,589.51),DialPoint(J,.05,589.51),Soft);
    if(J%4==0&&J<38)Trim.Quad(DialPoint(J,2.36,591.55),DialPoint(J+1,2.36,591.55),DialPoint(J+1,2.57,591.55),DialPoint(J,2.57,591.55),Nickel);
   }
   int Idx=16+int(Side)*(K==0?5:-3);
   Trim.Quad(DialPoint(Idx,1.99,589.42),DialPoint(Idx+1,1.99,589.42),DialPoint(Idx+1,.62,589.42),DialPoint(Idx,.62,589.42),FLinearColor(.58,.607,.57));
   Bolt({589.45,Y,54.},.395);
  }
  // Braided harness follows the sill, with three retaining clips.
  auto Loom=[Side](int J,int I,double R){
   const double T=J/58.,A=I*PI/6.;
   return FVector(546.+42.*T,Side*(43.15-4.22*T*T+R*FMath::Cos(A)),52.39+1.64*FMath::Sin(PI*T)+R*FMath::Sin(A));
  };
  for(int J=0;J<58;J++)for(int I=0;I<12;I++){
   const bool Tie=J==8||J==28||J==50;
   double R=Tie?.512:.381;
   auto& Part=Tie?Chrome:Trim;
   Part.Quad(Loom(J,I,R),Loom(J+1,I,R),Loom(J+1,I+1,R),Loom(J,I+1,R),Tie?Nickel:((J+I)%4==0?Soft:Black));
  }
  for(int J=0;J<7;J++){
   const double X=556.+J*4.8;
   Trim.Box(X,Side*44.93,52.96,1.56,.64,.08,Black);
   Chrome.Box(X,Side*44.93,53.046,1.23,.14,.024,Nickel);
  }
  for(double Y:{22.8,33.77})Bolt({589.11,Y*Side,58.71},.39);
  for(int J=0;J<26;J++)Trim.Box(588.41,Side*(1.55+1.21*J),61.73,.056,.665,.065,Charcoal);
 }
 // Clamp rails along the raked display, with recessed fasteners.
 for(double Sgn:{-1.,1.}){
  for(int I=0;I<2;I++){
   const double Z=I?36.78:15.83,X=I?593.45:596.22;
   Trim.Box(X,Sgn*15.6,Z,.46,31.18,.69,Soft);
   Chrome.Box(X-.271,Sgn*15.6,Z+.19,.047,31.17,.063,Rim);
   for(double Y:{2.5,12.2,22.8,30.3})Bolt({X-.28,Y*Sgn,Z-.036},.238);
  }
  for(int K=0;K<4;K++){
   double Y=Sgn*(4.7+5*K);
   Trim.Box(594.51,Y,12.2,.29,3.58,1.85,Black);
   Chrome.Box(594.344,Y,12.2,.076,3.36,1.57,Soft);
   for(int G=-1;G<=1;G++)Trim.Box(594.26,Y,12.24+.32*G,.085,2.33,.077,Rim);
   Trim.Box(594.23,Y,12.81,.048,.89,.077,Nickel);
  }
  // Thin tension bars and non-slip ridges on the foot plates.
  for(int G=0;G<8;G++){
   const double X=591.25+.89*G;
   Chrome.Box(X,Sgn*14.22,1.97,.36,18.01,.22,Black);
   Trim.Box(X,Sgn*14.22,2.11,.126,17.42,.12,Rim);
  }
  for(double Y:{5.2,23.2})Chrome.Box(594.51,Sgn*Y,1.978,7.3,.34,.28,Soft);
 }
#include "Coaming.inl"
 auto* Fill=NewObject<UPointLightComponent>(this);
 Fill->SetMobility(EComponentMobility::Movable);Fill->SetupAttachment(RootComponent);
 Fill->SetRelativeLocation({559,0,72});Fill->SetAttenuationRadius(84);Fill->SetIntensity(.023);
 Fill->SetCastShadows(false);Fill->SetLightColor({.47,.73,1});Fill->RegisterComponent();
 Trim.Build(Deck,0,TEXT("Deck"));Chrome.Build(Deck,1,TEXT("CabinMetal"));Indicators.Build(Deck,2,TEXT("Lights"));
 Lens.Build(Deck,3,TEXT("Projector"));
 UE_LOG(LogTemp,Display,TEXT("V18 cockpit fittings=%d stick=%d throttle=%d"),Deck->GetNumSections(),Stick?Stick->GetNumSections():0,ThrustLever?ThrustLever->GetNumSections():0);
}
#include "Twilight.inl"

// Moving map uses the same centerline and bank widths as the rendered valley.
void AKaanJet::DrawValleyChart(UCanvas* C,FVector2D Center)const{
 FVector2D Last=FVector2D::ZeroVector;
 bool Prev=false;
 for(int I=-64;I<=64;I++){
  const double North=FMath::FloorToDouble(S[0]/160.)*160.+160.*I;
  if(North<4400.)continue;
  FVector2D Local=FVector2D(Highlands::Bend(North)-S[1],S[0]-North)*.0118;
  const bool InRange=Local.SizeSquared()<110.*110.;
  const FVector2D P=Center+Local.GetRotated(-S[4]);
  if(InRange&&Prev)C->K2_DrawLine(Last,P,float(FMath::Max(2.4,.0236*Highlands::Bank(North))),FLinearColor(.018,.19,.31));
  Last=P;Prev=InRange;
 }
}

// Fixed cameras for checking canopy scale and the motion of water between frames.
void AKaanJet::ReviewShore(float Dt){
 static int Shot=0;
 static double T=0;
 Hide=true;T+=Dt;
 const TCHAR* File[]={TEXT("Trees18"),TEXT("Bank18"),TEXT("Water18"),TEXT("WaterNext18"),TEXT("Foam18")};
 auto Point=[](double X,double D,double H){return FVector(X,Highlands::Bend(X)+D,H)*100.;};
 FVector Eye,Target;
 if(Shot==0){Eye=Point(5540.,157.,36.);Target=Point(5675.,254.,16.);}
 else if(Shot==1){Eye=Point(6110.,32.,25.);Target=Point(6170.,172.,17.);}
 else if(Shot<4){Eye=Point(6304.,222.,172.);Target=Point(6500.,445.,180.);}
 else {Eye=Point(6360.,214.,77.);Target=Point(6500.,385.,12.);}
 Cam->SetWorldLocationAndRotation(Eye,(Target-Eye).Rotation());Cam->SetFieldOfView(61.f);
 if(T<(Shot==0?3.4:Shot==3?.32:1.65))return;
 FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review")/(FString(File[Shot])+TEXT(".png"))),false,false);
 UE_LOG(LogTemp,Display,TEXT("SHORE18 %s t=%.3f"),File[Shot],JetClock);
 T=0;if(++Shot==UE_ARRAY_COUNT(File)){UE_LOG(LogTemp,Display,TEXT("SHORE18_OK"));FPlatformMisc::RequestExit(false);}
 }
