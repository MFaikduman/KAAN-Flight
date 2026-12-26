// Called at the end of WeatherLight, after the ordinary daylight settings.
// The additive sky layer follows position only. The stars stay fixed through turns.
void AKaanJet::Twilight(){
 const float N=FMath::SmoothStep(0.f,1.f,NightMix);
 auto& Post=Cam->PostProcessSettings;
 if(N<=0.f){
  if(StarDome&&StarDome->IsVisible()){
   StarDome->SetVisibility(false);
   Light->SetAtmosphereSunDiskColorScale(FLinearColor::White);
   Post.bOverride_ColorGain=false;
   Post.bOverride_AutoExposureSpeedUp=false;
   Post.bOverride_AutoExposureSpeedDown=false;
   Sky->RecaptureSky();
  }
  return;
 }
 if(!StarDome){
  StarDome=NewObject<UProceduralMeshComponent>(this);
  StarDome->SetupAttachment(RootComponent);
  StarDome->SetAbsolute(true,true,true);
  StarDome->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  StarDome->SetCastShadow(false);
  StarDome->SetTranslucentSortPriority(-100);
  StarDome->RegisterComponent();
  FStripMesh Dome;
  const double L=205000.;
  for(int Axis=0;Axis<3;++Axis)for(int Sign:{-1,1}){
   FVector Center(0,0,0),U(0,0,0),V(0,0,0);
   Center[Axis]=Sign*L;U[(Axis+1)%3]=L;V[(Axis+2)%3]=Sign*L;
   Dome.Quad(Center-U-V,Center+U-V,Center+U+V,Center-U+V,FLinearColor::White);
  }
  Dome.Build(StarDome,0,TEXT("Firmament"));
  StarShader=StarDome->CreateDynamicMaterialInstance(0);
  UE_LOG(LogTemp,Display,TEXT("NIGHT_SKY material=%d"),StarShader!=nullptr);
 }
 if(StarShader){
  StarDome->SetVisibility(true);
  StarDome->SetWorldLocation(Cam->GetComponentLocation());
  StarShader->SetScalarParameterValue(TEXT("Starlight"),N*N*(1.f-.94f*CloudDepth));
 }else StarDome->SetVisibility(false);
 // Treat the existing atmosphere light as a cool lunar key. It still participates
 // in volumetric lighting, ridge shadows and the water's view-dependent specular.
 const float Haze=FMath::Clamp(CloudDepth,0.f,1.f);
 // Interpolate in exposure stops so dusk never flashes back to full daylight.
 auto Lux=[N](float From,float To){return From*FMath::Pow(To/FMath::Max(.001f,From),N);};
 Light->SetWorldRotation(FQuat::Slerp(Light->GetComponentQuat(),FRotator(-19,-155,0).Quaternion(),N));
 Light->SetLightColor(FMath::Lerp(Light->GetLightColor(),FLinearColor(.46,.62,1.),N));
 Light->SetIntensity(Lux(Light->Intensity,.34f*(1-.46f*Haze)));
 Light->SetLightSourceAngle(FMath::Lerp(Light->LightSourceAngle,.58f,N));
 Light->SetAtmosphereSunDiskColorScale(FMath::Lerp(FLinearColor::White,FLinearColor(.055,.075,.11),N));
 Bounce->SetIntensity(Lux(Bounce->Intensity,.094f));
 Sky->SetIntensity(Lux(Sky->Intensity,.48f*(1-.16f*Haze)));
 Fog->SetFogInscatteringColor(FMath::Lerp(Fog->FogInscatteringLuminance,FLinearColor(.018,.038,.092),N));
 Fog->SetFogDensity(FMath::Lerp(Fog->FogDensity,.0019f*(1.f-.87f*UpperAir)+Haze*.008f,N));
 if(auto* Mat=Cast<UMaterialInstanceDynamic>(Cloud->GetMaterial())){
  Mat->SetScalarParameterValue(TEXT("Cloud_GlobalDensity"),FMath::Lerp(.018f,.013f,N));
  const float StartCover=FMath::Lerp(-.185f,-.106f,FMath::SmoothStep(0.f,1.f,SunMix));
  Mat->SetScalarParameterValue(TEXT("Cloud_GlobalCoverage"),FMath::Lerp(StartCover,-.233f,N)+.164f*UpperAir);
 }
 Post.bOverride_ColorGain=true;
 Post.ColorGain=FVector4(1-.22*N,1-.095*N,1+.068*N,1.);
 Post.bOverride_AutoExposureSpeedUp=true;
 Post.bOverride_AutoExposureSpeedDown=true;
 Post.AutoExposureSpeedUp=5.f;
 Post.AutoExposureSpeedDown=4.f;
 Post.AutoExposureBias-=1.33f*N;
 Post.BloomIntensity=FMath::Lerp(Post.BloomIntensity,.20f,N);
 Post.LensFlareIntensity*=1.f-N;
}
