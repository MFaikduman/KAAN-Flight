#include "KaanGame.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"

// Weather presets are synthetic. Convert a fractional local pressure drop
// to temperature and saturation ratio using an isentropic expansion.
float AKaanJet::Saturation(float Drop) const{
 const double T=S[25], Ratio=1.-FMath::Clamp(double(Drop),0.,.28);
 const double C=(T+273.15)*FMath::Pow(Ratio,2./7.)-273.15;
 auto Es=[](double X){return FMath::Exp(17.625*X/(243.04+X));};
 double RH=LocalRH*Ratio*Es(T)/Es(C);
 return FMath::SmoothStep(1.003,1.192,RH)*(1.-FMath::SmoothStep(4700.,10500.,S[8]));
}
void AKaanJet::AirMotion(float Dt){
 float StepSec=Freeze?0.f:FMath::Clamp(float(S[11]-PressureClock),0.f,.12f);
 if(!Flying||!Ready||S[15]||Resetting||PressureClock>S[11]){
  Condensed=AirPush=AirRoar=AirLoad=Transonic=LocalRH=WetAir=0;
  PreviousEye=-1;ObserverGain=ObserverPitch=1;
  if(View==10)View=0;
  return;
 }
 if(View!=10){
  if(PreviousEye==10&&Pulses[3]){Pulses[3]->Stop();PulseGains[3]=0;}
  ObserverGain=ObserverPitch=1;
 }
 PreviousEye=View;
 const float M=S[36];
 FVector Velocity(S[37],S[38],S[39]);
 if(!PressureReady)PreviousSpeed=Velocity;
 if(StepSec<=0)return;
 auto Ease=[&](float Old,float Goal,float Tau){return FMath::Lerp(Old,Goal,1.f-FMath::Exp(-StepSec/Tau));};
 float Ax=FVector::DotProduct((Velocity-PreviousSpeed)/StepSec,Velocity.GetSafeNormal());
 PreviousSpeed=Velocity;
 AirPush=Ease(AirPush,FMath::Clamp(Ax/9.f,-.64f,1.f),.34f);
 AirLoad=Ease(AirLoad,FMath::SmoothStep(1.22f,5.7f,float(FMath::Abs(S[22]))),.13f);
 float Drive=FMath::SmoothStep(.17f,1.23f,M);
 float Dynamic=FMath::SmoothStep(90.f,695.f,float(S[6]));
 AirRoar=Ease(AirRoar,.62f*Drive+.38f*Dynamic,.21f);
 // Smooth spatial variation rather than a random roll each frame.
 const float Presets[]={.735f,.365f,.96f,.87f};
 const double X=S[0]-S[11]*1.7,Y=S[1]-S[11]*2.3;
 float WetPatch=.043*FMath::Sin(.0081*X+.004*Y)+.025*FMath::Sin(.022*X-.017*Y);
 float Vapor=View==10?0.f:VaporMix;
 float RH=FMath::Lerp(Presets[Weather]+WetPatch,.993f,FMath::SmoothStep(.04f,.84f,Vapor));
 RH=FMath::Clamp(RH*(1.f-.48f*UpperAir),.15f,.998f);
 LocalRH=LocalRH==0?RH:Ease(LocalRH,RH,.24f);
 float Band=FMath::SmoothStep(.79f,.982f,M)*(1.f-FMath::SmoothStep(.987f,1.067f,M));
 Transonic=Ease(Transonic,Band,.14f);
 WetAir=Saturation((.107f+.039f*AirLoad+.021f*FMath::SmoothStep(1.f,8.f,float(S[21])))*Band);
 float Target=WetAir*Band*(1.f-.23f*Vapor);
 Condensed=Ease(Condensed,Target,Target>Condensed?.065f:.105f);
}
void AKaanJet::SpeedCamera(){
 if(!Flying||!Ready||S[15]||(View!=0&&View!=1&&View!=5))return;
 float Push=FMath::Max(0.f,AirPush),T=S[11];
 const float Jitter=Transonic*.33f+AirLoad*.43f+PassBy*.66f+AirRoar*.10f;
 const float YawSway=FMath::Sin(29*T)*.48f+FMath::Sin(51*T+.3f)*.28f+FMath::Sin(17*T)*.24f;
 const float Heave=FMath::Cos(39*T)*.56f+FMath::Sin(21*T)*.44f;
 const bool Pit=View==1;
 const float Focus=Pit?1-ZoomPanel:1.f;
 float Add=Pit?1.31f*Push+.93f*AirRoar:View==5?2.1f*Push:4.45f*Push+3.7f*AirRoar;
 Cam->SetFieldOfView(FMath::Min(118.f,Cam->FieldOfView+Add*Focus));
 Cam->PostProcessSettings.MotionBlurAmount+=Focus*(Pit?.034f:.086f)*(AirRoar+.42f*Push);
 const auto Q=Cam->GetComponentQuat();
 const double Shift=Pit?-2.65*AirPush:View==5?0.:-115.*AirPush;
 FVector Offset(Shift,Jitter*YawSway*(Pit?.18:1.38),Jitter*Heave*(Pit?.26:1.91));
 FRotator Noise(.105*Jitter*Heave,.088*Jitter*YawSway,.079*Jitter*Heave);
 // Short, damped camera movement only. Do not impart a false impulse to the airframe.
 const float Age=Pit?PassAge:ChaseAge;
 if(Age<.7f){
  float Pulse=FMath::Exp(-7.7f*Age)*FMath::Sin(49.f*Age);
  Noise.Pitch+=(Pit?.17f:.34f)*Pulse;
  Offset.Z+=(Pit?.43f:10.f)*Pulse;
 }
 Cam->SetWorldLocationAndRotation(Cam->GetComponentLocation()+Q.RotateVector(Offset*Focus),Q*(Noise*Focus).Quaternion());
}
// Fixed, airborne listener. Sample the arrival envelope of successive
// supersonic emissions, convecting each wavefront with the local wind.
void AKaanJet::FixedPass(){
 const FVector P=GetActorLocation(),V(S[37],S[38],S[39]),Wind(S[40],S[41],S[42]);
 if(PreviousEye!=10){
  if(Pulses[3]){Pulses[3]->Stop();PulseGains[3]=0;}
  PassAxis=V.GetSafeNormal();
  FVector Side=FVector::CrossProduct(FVector::UpVector,PassAxis).GetSafeNormal();
  WatchPoint=P+100.*(PassAxis*FMath::Clamp(2.75*V.Size(),350.,1200.)+Side*72.+FVector(0,0,12));
  PassStart=S[11];Arrival=1.e12;WaveHeard=Passed=false;ClosestTime=0;
 }
 const FVector D=(WatchPoint-P)*.01;
 const float RangeM=D.Size();
 const double Along=FVector::DotProduct(D,PassAxis);
 const double C=FMath::Sqrt(401.87*(S[25]+273.15)), B=FVector::DotProduct(Wind,D), A=C*C-Wind.SizeSquared();
 const double Transit=(FMath::Sqrt(B*B+A*D.SizeSquared())-B)/A;
 if(!Freeze){
  if(S[36]>1.&&Along>0.)Arrival=FMath::Min(Arrival,S[11]+Transit);
  if(!Passed&&Along<=0){Passed=true;ClosestTime=S[11];}
  if(!WaveHeard&&S[11]>=Arrival){
   WaveHeard=true;ArrivalCount++;
   PressureCue(3,FMath::Clamp(1.07f*FMath::Sqrt(72.f/FMath::Max(1.f,RangeM)),.19f,1.f),.98f);
   UE_LOG(LogTemp,Display,TEXT("SONIC_ARRIVAL M=%.4f lag=%.3f range=%.1f"),S[36],S[11]-ClosestTime,RangeM);
  }
  const bool Quiet=Arrival<1.e11&&!WaveHeard;
  ObserverGain=(Quiet?.028f:1.f)*FMath::Clamp(FMath::Pow(108.f/FMath::Max(RangeM,1.f),.69f),.048f,1.19f);
  ObserverPitch=FMath::Clamp(float(1.+.41*FVector::DotProduct(V,D.GetSafeNormal())/C),.6f,1.48f);
 }
 Cam->SetWorldLocationAndRotation(WatchPoint,(-D).Rotation());
 Cam->SetFieldOfView(FMath::Clamp(float(114.59*FMath::Atan(22./FMath::Max(1.f,RangeM))),6.3f,43.f));
 if(S[11]-PassStart>6.4||!Flying||S[15])View=0;
}
