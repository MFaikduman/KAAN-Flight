#include "KaanGame.h"
#include "Camera/CameraComponent.h"
#include "ProceduralMeshComponent.h"
#include "Materials/MaterialInterface.h"

// Fixed atmospheric cells stay in the world as the aircraft and camera turn.
// A near fade keeps moving cloud fragments off the glass and the fuselage.
void AKaanJet::FlyThrough(float Dt){
 if(!Scud){
  Scud=NewObject<UProceduralMeshComponent>(this);
  Scud->SetupAttachment(RootComponent);Scud->SetAbsolute(true,true,true);
  Scud->SetCollisionEnabled(ECollisionEnabled::NoCollision);Scud->SetCastShadow(false);
  Scud->RegisterComponent();
  Scud->SetMaterial(0,LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Flight/CloudVeil.CloudVeil")));
 }
 double Base=Weather==2?530:Weather==3?750:HighStart?3580:Valley?1640:490;
 double H=(View==10?Cam->GetComponentLocation().Z*.01:S[8])-Base,Top=Weather==2?1750:HighStart&&Weather==0?2830:1390;
 double Layer=FMath::SmoothStep(-78.,105.,H)*(1.-FMath::SmoothStep(Top-250.,Top+52.,H));
 // Uneven bands of cloud reveal the ground between the passes.
 double East=View==10?WatchPoint.Y*.01:S[1],North=View==10?WatchPoint.X*.01:S[0];
 Layer*=.26+.74*FMath::SmoothStep(-.68,.35,FMath::Sin(North*.005)+.43*FMath::Sin((East-5.2*S[11])*.016+North*.011));
 VaporMix=Layer;
 Scud->SetVisibility(Layer>.0001);
 if(Layer<=.0001){PassBy=0;return;}
 const FVector Camera=Cam->GetComponentLocation()*.01;
 const auto Orientation=Cam->GetComponentQuat();
 const FVector F=Orientation.GetForwardVector(),R=Orientation.GetRightVector(),U=Orientation.GetUpVector();
 FVector Drift(0,S[11]*5.2,0),Origin=Camera-Drift;
 Scud->SetWorldLocation(Camera*100);
 TArray<FVector> V,N;TArray<int32> Idx;TArray<FVector2D> UV;TArray<FLinearColor> Tint;
 float Peak=0;
 for(int K=0;K<3;++K){
  if(K==2&&(View==10||S[36]<.33))continue;
  double D=K==2?10.5:K?24.:89.;
  int X0=FMath::FloorToInt(Origin.X/D),Y0=FMath::FloorToInt(Origin.Y/D),Z0=FMath::FloorToInt(Origin.Z/D);
  int Span=K?4:3;
  for(int X=X0-Span;X<=X0+Span;X++)for(int Y=Y0-Span;Y<=Y0+Span;Y++)for(int Z=Z0-Span;Z<=Z0+Span;Z++){
   FRandomStream Stream(uint32(X)*1597334677u^uint32(Y)*3812015801u^uint32(Z)*1624137u^uint32(K));
   FVector P=(FVector(X,Y,Z)+FVector(Stream.FRand(),Stream.FRand(),Stream.FRand()))*D-Origin;
   double DistanceToCell=P.Length(),Depth=FVector::DotProduct(P,F);
   if(DistanceToCell>Span*D)continue;
   float G=Stream.FRand();
   double A=FMath::Abs(FVector::DotProduct(P,R)),B=FMath::Abs(FVector::DotProduct(P,U));
   if(K==1&&DistanceToCell<25.)Peak=FMath::Max(Peak,float((1.-FMath::SmoothStep(0.,24.,DistanceToCell))*(.55+.45*G)));
   if(Depth<(K?4.:20.)||A>Depth*1.55+D*1.5||B>Depth*1.15+D)continue;
   double Dist=FMath::SmoothStep(K?5.:20.,K?15.:44.,Depth)*(1.-FMath::SmoothStep(D*(Span-1),D*Span,DistanceToCell));
   double Density=.57+.32*FMath::Sin((Origin.X+P.X)*.013+(Origin.Y+P.Y)*.021)+.11*G;
   float Alpha=Layer*Dist*Density*(K==2?.34*FMath::SmoothStep(.33,.91,S[36]):K?.76:.36);
   if(K==2)Alpha*=FMath::SmoothStep(.12,.56,(A+B)/Depth);
   if(Alpha<.002)continue;
   double Tone=(Weather==2?.46:1.55)*(.64+.73*G)*(1.-.93*NightMix);
   double SunDot=FMath::Clamp(FVector::DotProduct(P.GetSafeNormal(),FVector(.985,.156,.084)),0.,1.);
   double Rim=SunMix*FMath::Pow(SunDot,5.);
   FLinearColor Col((.92-.14*SunMix+.76*Rim)*Tone,(.967-.255*SunMix+.22*Rim)*Tone,(1-.27*SunMix-.15*Rim)*Tone,Alpha);
   FVector W=R*D*(K?.79:1.63)*(.41+.96*G);
   FVector T=(U+R*(G-.5)*.72)*D*(K?.27:.81)*(.43+.84*Stream.FRand());
   int Q=V.Num();V.Append({(P-W-T)*100,(P+W-T)*100,(P+W+T)*100,(P-W+T)*100});
   Idx.Append({Q,Q+1,Q+2,Q,Q+2,Q+3});UV.Append({{0,0},{1,0},{1,1},{0,1}});
   for(int I=0;I<4;I++){N.Add(-F);Tint.Add(Col);}
  }
 }
 if(!Freeze)PassBy=FMath::FInterpTo(PassBy,float(Peak*Layer),Dt,14.f);
 if(V.IsEmpty()){Scud->SetVisibility(false);return;}
 Scud->CreateMeshSection_LinearColor(0,V,Idx,N,UV,Tint,TArray<FProcMeshTangent>(),false);
}
