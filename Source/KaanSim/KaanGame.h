#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "KaanGame.generated.h"
class UProceduralMeshComponent;
class UCameraComponent;
class UAudioComponent;
class UExponentialHeightFogComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
struct FPart {
 USceneComponent* C; FString Id; FVector Axis; float Travel;
};
struct FWingSample {
 double Time;
 FVector Tips[2];
 float Strength;
};
UCLASS()
class KAANSIM_API AKaanGame : public AGameModeBase {
 GENERATED_BODY()
public:
 AKaanGame();
};
UCLASS()
class KAANSIM_API AKaanHUD : public AHUD {
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
UCLASS()
class KAANSIM_API AKaanJet : public APawn {
 GENERATED_BODY()
public:
 AKaanJet();
 virtual void BeginPlay() override;
 virtual void Tick(float Dt) override;
 virtual void EndPlay(const EEndPlayReason::Type Reason) override;
 UPROPERTY(Transient) TObjectPtr<class UCanvasRenderTarget2D> Panel;
 UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> PanelGlass;
 UFUNCTION() void PaintPanel(UCanvas* Canvas,int32 Width,int32 Height);
 float PanelTime=0,LastGear=0,LastBrake=0;
 UProceduralMeshComponent* Contact=nullptr;
 void ContactShadows();
 bool OpenRequested=true;
 float CanopyPhase=1;
 bool ReverseCmd=false,PanelFocus=false;
 int32 LastView=-1;
 float ZoomPanel=0;
 float VaporMix=0,PassBy=0,HeadKick=0;
 UProceduralMeshComponent *Scud=nullptr,*Stick=nullptr,*ThrustLever=nullptr;
 void Cockpit();
 void ReviewShore(float Dt);
 void DrawValleyChart(UCanvas* C,FVector2D Center) const;
 void FlyThrough(float Dt);
 void WingMist();
 void MistReview(float Dt);
 UProceduralMeshComponent* WingCloud=nullptr;
 TArray<FWingSample> WakeSamples;
 float WingDensity=0,TipDensity=0;
 double LastAirTime=-1;
 bool Dusk=false,HighStart=false,SunStart=false,Reel=false;
 float UpperAir=0,SunMix=0,JetClock=0;
 UMaterialInstanceDynamic *RidgeShader=nullptr,*SprayShader=nullptr;
 float DayPhase=0,StormBlend=0,CloudDepth=0,Flash=0,SlipTime=0,WetGlass=0;
 bool DayCycle=false,Storm=false,WorldQA=false;
 bool Night=false,LightQA=false;
 float NightMix=0;
 UProceduralMeshComponent* StarDome=nullptr;
 UMaterialInstanceDynamic* StarShader=nullptr;
 void Twilight();
 void SetSkyMode(int Mode);
 void SkyCheck(float Dt);
 void Climate(float Dt);
 void WorldReview(float Dt);
 void Soundscape(float Dt);
 class USoundWaveProcedural* EnvironmentWave=nullptr;
 UAudioComponent* EnvironmentSpeaker=nullptr;
 TArray<float> EchoSamples;
 float EchoDelay[2]={0,0},EchoVolume[2]={0,0},EchoLP[2]={0,0};
 float EchoTap[2]={0,0},EchoGain[2]={0,0};
 float EchoPoll=0,LungPhase=0,Effort=0,MaskGain=0,FanRate=0,NoiseBand[8]={};
 float BreathLevel=0,WhineHz=0,ValleyWind=0,ThunderAge=99,NextFlash=5;
 double RotorPhase=0,FanPhase=0,ThunderDelay=0;
 int32 SampleCursor=0;
 FRandomStream JetNoise{314159};
 double LastTrailTime=-1;
 int32 CaptureId=0;
 class USkyAtmosphereComponent* Atmo=nullptr;
 UProceduralMeshComponent *Heat=nullptr,*Ice=nullptr;
 class UMaterialInstanceDynamic* HeatShader=nullptr;
 TArray<FWingSample> IceSamples;
 bool Valley=false,ScenicQA=false,GroundHit=false;
 int32 ScenicStep=0;
 float RiverBed(double X,double Y) const;
 UMaterialInstanceDynamic *RiverShader=nullptr,*FallShader=nullptr,*GasShader=nullptr,*Liner[2]={};
 UProceduralMeshComponent *GasMesh=nullptr;
 void EngineLight(float Dt);
 void ReviewAlpine(float Dt);
 void Model();
 void WeatherLight();
 void AirEffects(float Dt);
 void ReviewSky(float Dt);
 void FlyCam(float Dt);
 UDirectionalLightComponent* Bounce=nullptr;
 float ChaseBank=0,ChasePan=0,ShotClock=0;
 FVector LastAngles=FVector::ZeroVector;
 void Airfield();
 void Atmosphere();
 void UpdateView(float Dt);
 void Step(float Dt);
 UCameraComponent* Cam=nullptr;
 TArray<FPart> Parts;
 TArray<UAudioComponent*> Audio;
 UExponentialHeightFogComponent* Fog=nullptr;
 UDirectionalLightComponent* Light=nullptr;
 class UVolumetricCloudComponent* Cloud=nullptr;
 USkyLightComponent* Sky=nullptr;
 UProceduralMeshComponent* Rain=nullptr;
 bool WideLens=false,ReleaseQA=false;
 float WideAmount=0,FocusMix=0;
 UAudioComponent* ReleaseVoices[4]={};
 float ReleaseGains[4]={};
 void InitReleaseAudio();
 void MixRelease(float Delta);
 void TriggerRelease(int Index,float Gain,float Pitch);
 void ToggleWide();
 void Panoramic(float Delta);
 void ReviewRelease(float Delta);
 void SetupShow();
 void PlayShow();
 void RunShow(float Dt);
 void AudioMix(float Dt);
 void Cue(int32 Index,float Volume,float Pitch=1.f);
 TArray<float> Frames;
 USceneComponent* Door[2]={};
 USceneComponent* StoreMesh[2]={};
 UProceduralMeshComponent* Exhaust=nullptr;
 UProceduralMeshComponent* Trail=nullptr;
 float ShowTime=-1,Notice=0,Master=.84f,LastPhase=1,Spool=0,LastAltitude=0;
 int32 Used=0,ReturnView=0;
 bool Help=false,ShowCam=true,WasMoving=false,ShowFollow=false;
 FString Alert;
 FVector ShowPos=FVector::ZeroVector;
 bool SonicQA=false,SonicStart=false,PressureReady=false,BoomArmed=false,BurnerArmed=false;
 bool ChaseAudio=true,ChasePending=false,ChaseQA=false;
 float ChaseDelay=0,ChaseAge=99;
 int ChaseCount=0,ChaseStage=0;
 void ChaseReview(float Dt);
 float PrevMach=0,LastThrust=0,PassAge=99,BurnAge=99,DuckTime=0,Compression=0;
 double PressureClock=-1;
 UAudioComponent* Pulses[5]={};
 float PulseGains[5]={};
 UProceduralMeshComponent* Shroud=nullptr;
 void InitPressure();
 void PressureCue(int Index,float Level,float Pitch=1);
 void PressureMix(float Dt);
 void Condensation(float Density);
 void SonicReview(float Dt);
 bool FieldAudio=false;
 float FieldBlend=0;
 bool RangeQA=false,LongQA=false,CycleQA=false;
 int CycleStep=0,PassCount=0,ArrivalCount=0;
 double CycleAt=0;
 void RepeatFlight(float Dt);
 bool CycleBrake=false;
 void FlightReview(float Dt);
 void ExtendValley();
 void Windshield();
 UProceduralMeshComponent *GlassInside=nullptr;
 TMap<int32,UProceduralMeshComponent*> StreamLand;
 TMap<int32,TArray<class UInstancedStaticMeshComponent*>> RockTiles;
 void RefitBiome(int32 Tile,const TArray<FTransform>* Placements);
 void CineMeter();
 UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> InnerGlass;
 UPROPERTY(Transient) TObjectPtr<UMaterialInterface> OuterGlass;
 int GlassIndex=0;
 TMap<int32,int32> LandSteps;
 TSet<int32> LandPending;
 int32 LastSector=-99999;
 double PrevClimb=0;
 float AirPush=0,AirLoad=0,AirRoar=0,Condensed=0,WetAir=0,LocalRH=0,Transonic=0;
 float ObserverGain=1,ObserverPitch=1;
 int PreviousEye=-1;
 bool Passed=false,WaveHeard=false;
 double PassStart=0,Arrival=0,ClosestTime=0;
 FVector WatchPoint=FVector::ZeroVector,PassAxis=FVector::ForwardVector,PreviousSpeed=FVector::ZeroVector;
 void AirMotion(float Dt);
 void FixedPass();
 void SpeedCamera();
 float Saturation(float Drop) const;
 double S[44]={-170,0,2.487,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1,0};
 int32 Weather=0,View=0,Request=0,Answer=0;
 bool Flying=false,Auto=true,Freeze=false,Muted=false,Hide=false,Resetting=false,Gear=false,Ready=false,Failed=false;
 float Timer=0,Accum=0,LookYaw=0,LookPitch=0,Orbit=145,Elevation=13,Range=2450;
 FString Partial;
 FProcHandle Worker;
 void *Read=nullptr,*Send=nullptr,*ProcRead=nullptr,*ProcSend=nullptr;
};
