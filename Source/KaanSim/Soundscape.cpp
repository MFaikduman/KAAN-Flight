#include "KaanGame.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"

// Stereo rotor noise and two terrain delay lines. All state lives on the game thread.
void AKaanJet::Soundscape(float Dt){
 constexpr int Rate=24000,Mask=262143;
 if(!Flying||!Ready||S[15]||Muted||Master<=0){
  if(EnvironmentSpeaker&&EnvironmentSpeaker->IsPlaying()){EnvironmentSpeaker->Stop();EnvironmentWave->ResetAudio();}
  if(!EchoSamples.IsEmpty())EchoSamples.Reset();
  EchoPoll=Effort=MaskGain=FanRate=ValleyWind=0;
  for(int K=0;K<2;K++)EchoTap[K]=EchoLP[K]=EchoGain[K]=EchoVolume[K]=EchoDelay[K]=0;
  return;
 }
 if(!EnvironmentWave){
  EnvironmentWave=NewObject<USoundWaveProcedural>(this);
  EnvironmentWave->SetSampleRate(Rate);EnvironmentWave->NumChannels=2;
  EnvironmentWave->Duration=INDEFINITELY_LOOPING_DURATION;
  EnvironmentWave->SoundGroup=SOUNDGROUP_Effects;
  EnvironmentSpeaker=NewObject<UAudioComponent>(this);
  EnvironmentSpeaker->SetupAttachment(RootComponent);EnvironmentSpeaker->bAutoActivate=false;
  EnvironmentSpeaker->bAllowSpatialization=false;EnvironmentSpeaker->SetSound(EnvironmentWave);
  EnvironmentSpeaker->RegisterComponent();
 }
 EnvironmentSpeaker->SetPaused(Freeze);
 if(Freeze)return;
 if(EchoSamples.IsEmpty())EchoSamples.SetNumZeroed(Mask+1);
 bool Pit=View==1;
 float Seal=Pit?1.f-CanopyPhase:0;
 Effort=FMath::FInterpTo(Effort,FMath::SmoothStep(1.66f,5.55f,float(FMath::Abs(S[22]))),Dt,FMath::Abs(S[22])>2?2.55f:.41f);
 EchoPoll-=Dt;
 if(EchoPoll<=0){
  EchoPoll=.125f;
  double Air=FMath::Sqrt(401.87*(S[25]+273.15)),Heading=FMath::DegreesToRadians(S[4]);
  for(int K=0;K<2;K++){
   float Gain=0;
   if(S[0]>4200&&S[8]<3500)for(int I=1;I<=34;I++){
    double L=(K?1.:-1.)*I*71.;
    double H=RiverBed(S[0]-L*FMath::Sin(Heading),S[1]+L*FMath::Cos(Heading));
    if(H>S[2]+12.){
     EchoDelay[K]=FMath::Clamp(float(2.*(FMath::Abs(L)-35.)/Air),.18f,10.f);
     Gain=FMath::Clamp(float(1.16-6.e-3*FMath::Abs(L)/14.),.13f,.91f);
     break;
    }
   }
   EchoVolume[K]=FMath::Lerp(EchoVolume[K],Gain,.29f);
  }
  ValleyWind=(EchoVolume[0]+EchoVolume[1])*.5f;
 }
 EnvironmentSpeaker->SetVolumeMultiplier(Master*ObserverGain*(1-.31f*DuckTime));
 const int PcmFrames=FMath::Max(0,3072-EnvironmentWave->GetAvailableAudioByteCount()/4);
 TArray<int16> Out;Out.SetNumUninitialized(PcmFrames*2);
 const float Power=FMath::Clamp(Spool,0.f,1.f);
 const float Speed=FMath::SmoothStep(45.f,320.f,float(S[43]));
 float TargetMask=Seal*(.94f+.68f*Effort);
 const float Bpm=13.8f+20.8f*Effort;
 const float Tone=FMath::Lerp(515.f,2670.f,FMath::Sqrt(Power));
 if(FanRate<=0)FanRate=Tone;
 const float TargetGain=.27f+.73f*Power;
 auto Low=[&](int I,float X,float C){NoiseBand[I]+=(X-NoiseBand[I])*C;return NoiseBand[I];};
 for(int I=0;I<PcmFrames;I++){
  const float N=JetNoise.FRand()*2-1;
  const float N2=JetNoise.FRand()*2-1;
  FanRate+=(Tone-FanRate)*.00025f;
  WhineHz=FanRate;
  RotorPhase+=FanRate/Rate;RotorPhase-=FMath::FloorToDouble(RotorPhase);
  FanPhase+=FanRate*1.0134/Rate;FanPhase-=FMath::FloorToDouble(FanPhase);
  const float Rotor=.71f*FMath::Sin(2*PI*RotorPhase)+.49f*FMath::Sin(2*PI*FanPhase)+.26f*FMath::Sin(4*PI*FanPhase);
  const float Body=Low(0,N,.041f)-Low(1,N,.006f);
  const float Hiss=Low(2,N2,.48f)-Low(3,N2,.12f);
  const float Jet=TargetGain*(.33f*Body+.034f*Hiss+(.012f+.012f*(1-Power))*Rotor);
  EchoSamples[SampleCursor]=Jet;
  float Side[2];
  for(int K=0;K<2;K++){
   if(EchoTap[K]==0)EchoTap[K]=EchoDelay[K]*Rate;
   EchoTap[K]+=FMath::Clamp((EchoDelay[K]*Rate-EchoTap[K])*.00016f,-.62f,.62f);
   EchoGain[K]+=(EchoVolume[K]-EchoGain[K])*.00063f;
   float Tap=EchoTap[K];
   int J=SampleCursor-int(Tap);
   float Return=FMath::Lerp(EchoSamples[J&Mask],EchoSamples[(J-1)&Mask],Tap-int(Tap));
   EchoLP[K]+=.19f*(Return-EchoLP[K]);
   Side[K]=EchoLP[K]*EchoGain[K];
  }
  SampleCursor=(SampleCursor+1)&Mask;
  LungPhase+=Bpm/(60.f*Rate);
  if(LungPhase>=1)LungPhase-=1;
  float In=FMath::Clamp(LungPhase/.37f,0.f,1.f);
  float Ex=FMath::Clamp((LungPhase-.41f)/.48f,0.f,1.f);
  float Inhale=4*In*(1-In),Exhale=4*Ex*(1-Ex);
  MaskGain+=(TargetMask-MaskGain)*.002f;
  const float Air=Low(4,N2,.35f)-Low(5,N2,.026f);
  const float Valve=Low(6,N,.118f)-Low(7,N,.017f);
  BreathLevel=MaskGain*(Inhale+.84f*Exhale);
  float MaskSound=MaskGain*(.113f*Air*Inhale+.136f*Valve*Exhale);
  float Wind=(Speed*(ValleyWind*.032f+StormBlend*.046f)+.026f*CloudDepth)*Hiss;
  float Thunder=0;
  if(ThunderAge<4.8f){
   Thunder=Body*1.37f*FMath::SmoothStep(0.f,.115f,ThunderAge)*FMath::Exp(-ThunderAge*.89f)*(.8f+.23f*FMath::Sin(8.2f*ThunderAge));
   ThunderAge+=1.f/Rate;
  }
  for(int K=0;K<2;K++){
   float Dry=(Jet+Wind)*(1-.57f*Seal)+MaskSound+Thunder*(1-.42f*Seal);
   float Wet=(.81f*Side[K]+.19f*Side[1-K])*(1-.68f*Seal);
   Out[2*I+K]=int16(32767.f*FMath::Clamp(Dry+Wet,-.82f,.82f));
  }
 }
 if(PcmFrames)EnvironmentWave->QueueAudio(reinterpret_cast<uint8*>(Out.GetData()),PcmFrames*4);
 if(!EnvironmentSpeaker->IsPlaying())EnvironmentSpeaker->Play();
}
