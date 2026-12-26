#include "KaanGame.h"
#include "Camera/CameraComponent.h"
#include "Materials/MaterialInterface.h"
#include "ProceduralMeshComponent.h"
#include "UnrealClient.h"

// Position units are cm in the aircraft's rest frame. V12 fixed-wing station
// limits come from the mesh. Keep the wing film and the shed tip wake separate.
void AKaanJet::WingMist(){
 const double Time=S[11];
 auto Smooth=[](double A,double B,double X){return float(FMath::SmoothStep(A,B,X));};
 if(!Flying||S[15]||Time<LastAirTime||Time-LastAirTime>.55){
  WakeSamples.Reset();WingDensity=TipDensity=0;
  if(WingCloud)WingCloud->SetVisibility(false);
  LastAirTime=Time;
  if(!Flying||S[15])return;
 }
 double Dt=FMath::Clamp(Time-LastAirTime,0.,.12);
 LastAirTime=Time;
 // Visual tuning only. Use available weather and cloud bands as moisture proxies.
 const float Lift=Smooth(1.12,5.,S[22]),Incidence=Smooth(2.8,12.,S[21]);
 const float Moisture=Saturation((.041f+.13f*Lift+.055f*Incidence)*Smooth(85.,265.,S[6]));
 float Flight=Smooth(108,232,S[6])*Smooth(4,40,S[8])*(1-.82f*Smooth(4800,10500,S[8]));
 float Demand=FMath::Max(Smooth(1.55,4.86,S[22]),Smooth(4.,12.,S[21])*Smooth(1.05,2.,S[22]));
 float Target=Flight*Moisture*Demand*(1-.37f*CloudDepth);
 if(!Freeze&&Dt>0){
  WingDensity+=(Target-WingDensity)*(1-FMath::Exp(-Dt/(Target>WingDensity?.098:.146)));
  float Tip=Flight*Moisture*Smooth(1.37,3.95,S[22]);
  TipDensity+=(Tip-TipDensity)*(1-FMath::Exp(-Dt/(Tip>TipDensity?.081:.113)));
 }
 const auto Local=GetActorTransform();
 if(Dt>0&&!Freeze){
  FWingSample P;
  P.Strength=TipDensity;P.Time=Time;
  for(int I=0;I<2;I++)P.Tips[I]=Local.TransformPosition(FVector(-470,I?664:-664,-10.4));
  WakeSamples.Add(P);
  while(WakeSamples.Num()>2&&WakeSamples[1].Time<Time-.39)WakeSamples.RemoveAt(0,1,EAllowShrinking::No);
 }
 float MaxDensity=WingDensity;
 for(const FWingSample& Sample:WakeSamples)MaxDensity=FMath::Max(MaxDensity,Sample.Strength);
 if(MaxDensity<.007f){if(WingCloud)WingCloud->SetVisibility(false);return;}
 if(!WingCloud){
  WingCloud=NewObject<UProceduralMeshComponent>(this);
  WingCloud->SetupAttachment(RootComponent);
  WingCloud->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  WingCloud->SetCastShadow(false);WingCloud->RegisterComponent();
  WingCloud->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flight/CloudVeil.CloudVeil")));
 }
 WingCloud->SetVisibility(true);
 const FVector Eye=Local.InverseTransformPosition(Cam->GetComponentLocation());
 const FVector Up=Local.InverseTransformVectorNoScale(Cam->GetUpVector());
 TArray<FVector> V,N;TArray<FVector2D> UV;TArray<FLinearColor> C;TArray<int32> Ind;
 const bool Build=WingCloud->GetNumSections()==0;
 float White=(Weather==2?.65f:1.25f-.28f*VaporMix)*(1-.91f*NightMix);
 auto Face=[&](FVector P,FVector A,FVector B,float Strength,float Offset){
  int Start=V.Num();
  V.Append({P-A-B,P+A-B,P+A+B,P-A+B});
  if(Build)Ind.Append({Start,Start+1,Start+2,Start,Start+2,Start+3});
  auto Normal=(Eye-P).GetSafeNormal();
  float K=White*(.91f+.09f*FMath::Sin(Offset));
  for(int J=0;J<4;J++){N.Add(Normal);C.Emplace(.893f*K,.955f*K,K,FMath::Clamp(Strength,0.f,1.f));}
  float Edge=FMath::Sin(Offset)>0?1:0;
  UV.Append({{Edge,0},{1-Edge,0},{1-Edge,1},{Edge,1}});
 };
 for(int SideIndex=0;SideIndex<2;SideIndex++){
  double Side=SideIndex?1.:-1.;
  // Long overlapping swirls above the leading edge, advected by the flow.
  // The outer film is progressively thinner; the main body follows local lift.
  for(int J=0;J<25;J++){
   double U=(J+.5)/25.;
   double Y=216+427*U+3*FMath::Sin(1.84*J+Side);
   double Lead=96.6-.862*(Y-190);
   double Chord=Lead+503.5-.187*(Y-184);
   double Crown=17.9-.0534*(Y-184);
   double Width=FMath::Sin(PI*U);
   double Phase=J*2.39996+Side*1.741+1.06*FMath::Sin(J*.941);
   float Weight=WingDensity*FMath::Pow(Width,.45)*(.82+.18*FMath::Sin(Phase+Time*6));
   for(int Layer=0;Layer<3;Layer++){
    double Drift=Time*(1.38+.0028*S[6])+Phase*.14+Layer*.27;
    double F=Drift-FMath::FloorToDouble(Drift);
    double Center=.13+.71*F;
    double Feather=FMath::Sin(PI*F);
    double Radius=(12+19*Width)*(.46+F*.87);
    double Z=Crown+4+Width*(5+F*(33+14*FMath::Sin(Phase+Time*6)));
    FVector P(Lead-Chord*Center,Side*(Y+7*FMath::Sin(Phase+Time*3+Layer)+12*F),Z);
    FVector D=FVector(-1,Side*.039,.035+Width*.049).GetSafeNormal();
    FVector B=FVector::CrossProduct((Eye-P).GetSafeNormal(),D).GetSafeNormal();
    Face(P,D*(Chord*(.13+.25*F)),B*Radius,Weight*Feather*.32f,Phase+Layer);
   }
   // Low, spanwise feathering immediately above the suction surface.
   FVector P(Lead-.24*Chord,Side*Y,Crown+6+Width*6);
   Face(P,FVector(.231*Chord,0,-4),FVector(-17,Side*37,-1),Weight*.152,Phase);
  }
  // Lay down a soft fillet at the wing root, clear of the vertical tails.
  for(int J=0;J<10;J++){
   double A=Time*6+J*2.4+Side;
   FVector Center(-64-J*33,Side*(241+J*6.1+10*FMath::Cos(A)),32+11*FMath::Sin(A)+J*1.9);
   FVector D=FVector(-1,.13*Side,.066).GetSafeNormal();
   FVector Across=FVector::CrossProduct(Eye-Center,D).GetSafeNormal();
   Face(Center,D*152,Across*(51+13*FMath::Cos(A)),WingDensity*.088f,J*1.73+Side);
  }
  // Reconstruct a camera-facing ribbon through previous WORLD positions.
  // Two sets of edges give a narrow white core and a fine, diffusing envelope.
  constexpr int Segments=54;
  FVector Last=FVector(-470,Side*664,-10.4),PrevNormal=Up;
  int Index=WakeSamples.Num()-1;
  for(int I=0;I<=Segments;I++){
   double T=I/double(Segments),Age=.35*T;
   while(Index>0&&WakeSamples[Index-1].Time>Time-Age)--Index;
   float Strength=0;
   FVector P=Last;
   if(Index>=0&&WakeSamples[0].Time<=Time-Age){
    const auto& A=WakeSamples[FMath::Max(0,Index-1)];
    const auto& B=WakeSamples[Index];
    double Frac=FMath::Clamp((Time-Age-A.Time)/FMath::Max(1.e-6,B.Time-A.Time),0.,1.);
    P=Local.InverseTransformPosition(FMath::Lerp(A.Tips[SideIndex],B.Tips[SideIndex],Frac));
    Strength=FMath::Lerp(A.Strength,B.Strength,Frac);
   }
   double Swirl=Side*1.56+T*24-Time*7.;
   P+=FVector(0,Side*T*(12*FMath::Cos(Swirl)-23),T*(11*FMath::Sin(Swirl)-56));
   auto D=I?(P-Last).GetSafeNormal():FVector(-1,0,0);
   auto L=FVector::CrossProduct(Eye-P,D).GetSafeNormal();
   if(L.IsNearlyZero())L=PrevNormal;
   if((L|PrevNormal)<0)L*=-1;
   Last=P;PrevNormal=L;
   double Radius=(3.7+T*23)*(1.+T*.22*FMath::Sin(2*Swirl));
   float Alpha=Strength*Smooth(0,.055,T)*(1-Smooth(.05,.97,T))*(.86+.14*FMath::Cos(Swirl));
   int Start=V.Num();
   for(int Q=0;Q<5;Q++){
    double K=Q-2.;
    V.Add(P+L*Radius*K);N.Add((Eye-P).GetSafeNormal());
    UV.Emplace(.49+.13*FMath::Sin(T*17-Time*4),.5+K*.12);
    C.Emplace(.93*White,.97*White,White,Alpha*(Q==2?.98f:Q==1||Q==3?.19f:0.f));
    if(Build&&I&&Q){int A=Start+Q;Ind.Append({A-6,A-5,A,A-6,A,A-1});}
   }
  }
 }
 if(Build)WingCloud->CreateMeshSection_LinearColor(0,V,Ind,N,UV,C,TArray<FProcMeshTangent>(),false);
 else WingCloud->UpdateMeshSection_LinearColor(0,V,N,UV,C,TArray<FProcMeshTangent>());
}
void AKaanJet::MistReview(float Dt){
 static int Index=0;static float Timeout=0;
 Timeout+=Dt;
 if(Failed||Timeout>52||S[15]){UE_LOG(LogTemp,Error,TEXT("WING_REVIEW_FAILED"));FPlatformMisc::RequestExit(false);return;}
 if(!Ready)return;
 Hide=true;
 if(FParse::Param(FCommandLine::Get(),TEXT("MistFilm"))){
  static int32 ShotId=0;
  if(S[11]<61.55){View=4;Orbit=141+(S[11]-57)*6;Elevation=30+4*(S[11]-55);Range=2560;}
  else if(S[11]<66.78){View=4;Orbit=-136-(S[11]-62)*4;Elevation=38;Range=2530;}
  else{View=4;Orbit=49-(S[11]-68)*3;Elevation=32;Range=2480;}
  if(S[11]>=55.84&&ShotId<372){
   FString File=FString::Printf(TEXT("WingFilm/frame_%04d.png"),ShotId++);
   FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/File),false,false);
  }else if(ShotId>=372){UE_LOG(LogTemp,Display,TEXT("MIST_FILM_COMPLETE"));FPlatformMisc::RequestExit(false);}
  return;
 }
 struct FShot {double Time;int Camera;float Angle,Elev,Dist;const TCHAR* File;};
 const FShot Shots[]={
  {56.3,4,135,34,2210,TEXT("Cruise")},
  {59.22,4,139,36,2360,TEXT("Condensation")},
  {59.65,5,135,34,2210,TEXT("WingClose")},
  {61.86,4,135,34,2210,TEXT("Dissipated")},
  {64.46,4,-138,40,2400,TEXT("LeftWake")},
  {64.85,0,160,20,2090,TEXT("Wake")},
  {68.88,4,45,35,2390,TEXT("PullUp")},
  {71.65,4,44,28,2260,TEXT("Recover")}
 };
 if(Index>=UE_ARRAY_COUNT(Shots)){UE_LOG(LogTemp,Display,TEXT("WING_REVIEW_COMPLETE"));FPlatformMisc::RequestExit(false);return;}
 const FShot& Shot=Shots[Index];
 View=Shot.Camera;Orbit=Shot.Angle;Elevation=Shot.Elev;Range=Shot.Dist;
 if(S[11]<Shot.Time)return;
 UE_LOG(LogTemp,Display,TEXT("WING_CHECK %s G=%.2f IAS=%.0f AoA=%.1f wing=%.3f tip=%.3f"),Shot.File,S[22],S[6],S[21],WingDensity,TipDensity);
 FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("Review")/(FString(Shot.File)+TEXT(".png"))),false,false);
 Index++;
}
