struct FValleyPatch{
 FStripMesh Mount,River,Falls,Mist;
 TArray<FTransform> Instances[17];
 void Make(int Tile,int Step){
 const bool Base=Tile<0;
 const double Start=Highlands::Origin+Tile*Highlands::Width,Finish=Start+Highlands::Width;
 // Keep half-precision mesh UVs close to zero even hundreds of km from the runway.
 // 49 repeats line up the terrain's base layer and almost align both detail layers.
 const double Mid=Base?12000.:(Start+Finish)*.5;
 const double UOrigin=49.*FMath::RoundToDouble(Mid/(145.*49.));
 FRandomStream R(5131+Tile*5279);
 constexpr int Lateral=270,Stride=2*Lateral+1;
 auto Station=[&](int I){
  if(!Base)return Start+I*Step;
  return 17.*I+.008*FMath::Pow(FMath::Max(0.,double(I)-1400.),3.)-.035*FMath::Pow(FMath::Max(0.,-double(I)-45.),3.);
 };
 const int First=Base?-214:0,Last=Base?1400:8160/Step;
 Mount.V.Reserve(Stride*(Last-First+1));
 for(int I=First;I<=Last;I++){
  const double X=Station(I),Y=Highlands::Bend(X);
  for(int J=-Lateral;J<=Lateral;J++){
   const double D=Highlands::Span(J),Z=Highlands::Wall(X,D);
   int Index=Mount.V.Add(FVector(X,Y+D,Z)*100.);
   Mount.UV.Add(FVector2D((X+.094*Z)/145.-UOrigin,(Y+D+FMath::Sign(D)*(.69*Z))/143.));
   if(I!=First&&J!=-Lateral){
    int Q=Index-Stride-1;
    Mount.Tr.Append({Q,Q+1,Index,Q,Index,Index-1});
   }
  }
 }
 const auto DropsHere=Highlands::LocalDrops(Tile);
 for(int I=First;I<=Last;I++)for(int J=0;J<Stride;J++){
  int Q=(I-First)*Stride+J;
  FVector P=Mount.V[Q]*.01;
  FVector Normal=((Mount.V[I==Last?Q:Q+Stride]-Mount.V[I==First?Q:Q-Stride])^(Mount.V[J==Stride-1?Q:Q+1]-Mount.V[J==0?Q:Q-1])).GetSafeNormal();
  Mount.N.Add(Normal);
  float Bias=FMath::PerlinNoise2D({P.X*.0022,P.Y*.0018});
  float Snow=FMath::SmoothStep(1500.f,1920.f,float(P.Z)+Bias*320.f+float(Normal.Z-1.)*995.f);
  float Cliff=1.f-FMath::SmoothStep(.46f,.97f,float(Normal.Z)+.16f*Bias);
  Cliff=FMath::Max(Cliff,FMath::SmoothStep(620.f,1420.f,float(P.Z)+290*Bias));
  if(P.Z<1&&P.X>4500)Cliff=.57f;
  if(P.Z>1400)Snow=FMath::Clamp(Snow+.21f*Bias,0.f,1.f);
  const float Ice=Highlands::Glacier(P.X,P.Y-Highlands::Bend(P.X));
  float Wet=0;
  for(const auto& Drop:DropsHere){
   const double DX=FMath::Abs(P.X-Drop.X);
   if(DX>185.)continue;
   const double Bank=(P.Y-Highlands::Bend(P.X))*Drop.Sign;
   const double Skirt=1.-FMath::SmoothStep(0.,Drop.Height,P.Z);
   Wet=FMath::Max(Wet,float((1.-FMath::SmoothStep(.27*Drop.Width,Drop.Width*(1.5+1.2*Skirt),DX))*
    FMath::SmoothStep(155.,346.,Bank)*(1.-FMath::SmoothStep(628.,735.,Bank))));
  }
  Mount.C.Emplace(Cliff,FMath::Lerp(FMath::Clamp(.54f+.34f*Bias,.22f,.81f),1.f,Ice),Snow,Wet);
 }
 const double Stream=-5.6;
 const int Segs=Base?1294:8160/(Step==34?15:Step);
 for(int I=0;I<=Segs;I++){
  double X=FMath::Lerp(Base?4400.:Start,Finish,double(I)/Segs);
  for(int K=0;K<=8;K++){
   double Y=Highlands::Bend(X)+(K*.25-1)*(Highlands::Bank(X)+19.);
   int Q=River.V.Add(FVector(X,Y,Stream)*100);
   River.UV.Add({(X-Mid)/97.,K*.125});River.N.Add(FVector::UpVector);River.C.Emplace(Highlands::Basin(X),1,1,1);
   if(I&&K)River.Tr.Append({Q-10,Q-9,Q,Q-10,Q,Q-1});
  }
 }
 if(!Base&&Step>34)return;
 for(const auto& Fall:Highlands::LocalDrops(Tile)){
  auto StreamPoint=[&](double X,double D,double Z){return FVector(X,Highlands::Bend(X)+Fall.Sign*D,Z);};
  // Time-of-flight parameterization lets the texture accelerate with the water.
  FRandomStream WaterRng(int32(Fall.X)*31+27);
  const double FlightTime=FMath::Sqrt(2.*Fall.Height/9.81);
  const double Lip=616.,Pool=390.+22.*FMath::Sin(Fall.X*.0051);
  const double Outward=(Lip-Pool)/FlightTime;
  const double Wind=WaterRng.FRandRange(-9.,9.);
  for(int Band=-5;Band<=5;Band++){
   const double Fork=.5+.5*FMath::Cos(Fall.X*.0018);
   const double Lane=Band*.083+WaterRng.FRandRange(-.037,.037)+(Band<0?-.11:.088)*Fork;
   const double Width=Fall.Width*WaterRng.FRandRange(.084,.218)*(Band==0?1.45:1.);
   const double Jet=Outward*(WaterRng.FRandRange(.91,1.085)+(Band<0?-.05:.041)*Fork);
   const float Seed=WaterRng.FRand(),Gain=FMath::Abs(Band)<3?.97f:.71f;
   const double Divergence=WaterRng.FRandRange(-.16,.16)*Fall.Width;
   for(int J=0;J<=64;J++){
    const double U=J/64.,Seconds=U*FlightTime,Spread=U*U;
    for(int K=0;K<=6;K++){
     const double Q=K/6.;
     const double X=Fall.X+Lane*Fall.Width*(.9+.66*Spread)+Wind*Spread+Divergence*U+(Q-.5)*Width*(.9+2.45*Spread)
      +Spread*(2.36*FMath::Sin(10.*U+Seed*36+Q)+1.18*FMath::Sin(23*U+Band+Q));
     const double D=Lip-Jet*Seconds+1.57*FMath::Sin(Q*4.+Band+U*6.);
     const double Z=Fall.Height-6.-4.905*Seconds*Seconds+1.5*FMath::Sin(Band*.7+Q);
     const int P=Falls.V.Add(StreamPoint(X,D,Z)*100.);
     Falls.N.Add(FVector(0,-Fall.Sign*9.81*Seconds,Jet).GetSafeNormal());
     Falls.UV.Add({Q,U});Falls.C.Emplace(Seed,Gain,1./FlightTime,1.);
     if(J&&K)Falls.Tr.Append({P-8,P-7,P,P-8,P,P-1});
    }
   }
  }
  // Irregular wet stones soften the transition between plume and side channel.
  for(int J=0;J<145;J++){
   const double D=WaterRng.FRandRange(118.,Pool+31.);
   const double Shift=19*FMath::Sin((D-240)*.022)*FMath::SmoothStep(0.,154.,240.-D);
   const double X=Fall.X+Shift+(J%2?1.:-1.)*Fall.Width*WaterRng.FRandRange(.39,.81);
   const double Z=Highlands::Wall(X,Fall.Sign*D);
   const double W=WaterRng.FRandRange(1.9,8.3);
   if(Z>24.)continue;
   Instances[2].Emplace(FRotator(WaterRng.FRandRange(-30.,30.),WaterRng.FRandRange(-180.,180.),17.),StreamPoint(X,D,FMath::Max(Z-.19*W,Stream-.25*W))*100.,FVector(W,W*.72,W*.65));
  }
  // Water and foam reconnect the impact pool to the main river.
  for(int J=0;J<=56;J++){
   double D=39+J*8.,Shift=19*FMath::Sin((D-240)*.022)*FMath::SmoothStep(0.,154.,240.-D);
   for(int K=0;K<=8;K++){
    double Q=K*.125;
    FVector P=StreamPoint(Fall.X+Shift+(Q-.5)*Fall.Width*1.94,D,Stream-.06);
    int B=River.V.Add(P*100);
    River.UV.Add({J/12.,Q});River.C.Emplace(0,1,1,1);River.N.Add(FVector::UpVector);
    if(K&&J)River.Tr.Append({B-10,B-9,B,B-10,B,B-1});
   }
  }
  for(int J=0;J<=16;J++)for(int K=0;K<=12;K++){
   const double Q=K/12.,U=J/16.;
   int B=Falls.V.Add(StreamPoint(Fall.X+Wind*.45+(Q-.5)*Fall.Width*1.68,Pool-26.+(U-.5)*151.,Stream+.31)*100.);
   Falls.N.Add(FVector::UpVector);Falls.UV.Add({2.+Q,U});Falls.C.Emplace(1,1,1,1);
   if(J&&K)Falls.Tr.Append({B-14,B-13,B,B-14,B,B-1});
  }
  for(int J=0;J<56;J++){
   const double H=WaterRng.FRandRange(0.,1.),Angle=WaterRng.FRandRange(0.,PI);
   const double W=WaterRng.FRandRange(21.,52.)*(1.+H*.4);
   FVector P=StreamPoint(Fall.X+WaterRng.FRandRange(-.72,.72)*Fall.Width+Wind*H,Pool-39.*H+WaterRng.FRandRange(-52.,31.),8+81*H*H);
   FVector B=FVector(W*FMath::Cos(Angle),W*FMath::Sin(Angle),0),D(0,0,W*.88);
   Mist.Quad(P-B-D,P+B-D,P+B+D,P-B+D,{WaterRng.FRand(),float(.44-.318*H),float(WaterRng.FRandRange(.037f,.11f)),1});
   for(int N=Mist.UV.Num()-4;N<Mist.UV.Num();N++){int K0=N%4;Mist.UV[N]={double(K0==1||K0==2),double(K0>=2)};}
  }
 }
 // Scan meshes are centred on their bounds. Keep ledges embedded in the slope.
 const double MinX=Base?4620.:Start;
 for(int I=0;I<(Base?6800:2700);++I){
  double X=R.FRandRange(MinX,Finish),Sign=I%2?1.:-1.;
  bool Bank=I%4==0;
  double D=Sign*(Highlands::Bank(X)+(Bank?R.FRandRange(-3.,19.):R.FRandRange(260.,2100.)));
  double Y=Highlands::Bend(X)+D,Z=Highlands::Wall(X,D);
  if(Z<-8||Z>2650)continue;
  if(Bank){
   float Size=R.FRandRange(.8f,5.5f);
   Instances[2].Emplace(FRotator(R.FRandRange(-16,16),R.FRandRange(-180,180),6),100.*FVector(X,Y,FMath::Max(Z-.14*Size,-6.4)),FVector(Size,Size,Size*.86));
   continue;
  }
  if(Z<118.)continue;
  double Xs=Highlands::Wall(X+12,D)-Highlands::Wall(X-12,D);
  double Ys=Highlands::Wall(X,D+12)-Highlands::Wall(X,D-12);
  if(Xs*Xs+Ys*Ys<118.)continue;
  const int Kind=I%3==0?0:1;
  const float H=R.FRandRange(14.f,72.f)*(Kind?1.f:1.65f);
  const double A=FMath::RadiansToDegrees(FMath::Atan2(Ys,Xs))+90.+R.FRandRange(-19,19);
  const FVector Scale=Kind?FVector(H*.25,H*.104,H*.16):FVector(H*.066,H*.058,H*.093);
  const double Embed=H*.26/FMath::Sqrt(Xs*Xs+Ys*Ys);
  const FRotator Tilt(R.FRandRange(-14,14),A,R.FRandRange(-11,11));
  bool Channel=false;
  for(const auto& Drop:DropsHere)if(D*Drop.Sign>0&&FMath::Abs(X-Drop.X)<Drop.Width*1.64+H*2.35+81.)Channel=true;
  const double RockX=X+Xs*Embed,RockY=Y+Ys*Embed;
  if(Channel||Highlands::Wall(RockX,RockY-Highlands::Bend(RockX))<Z-H*.14)continue;
  Instances[Kind].Emplace(Tilt,100.*FVector(RockX,RockY,Z-H*.48),Scale);
 }
 // Interpolate the actual triangle, including the bend between adjacent rows.
 auto GroundAt=[&](double X,double Y){
  double Row=(Base?X/17.:(X-Start)/Step)-First;
  const int I=FMath::Clamp(FMath::FloorToInt(Row),0,Last-First-1);
  const double U=FMath::Clamp(Row-I,0.,1.);
  int L=0,H=Stride-1;
  auto CrossY=[&](int K){return FMath::Lerp(Mount.V[I*Stride+K].Y,Mount.V[(I+1)*Stride+K].Y,U);};
  while(H-L>1){int K=(L+H)/2;if(CrossY(K)<Y*100.)L=K;else H=K;}
  const double T=FMath::Clamp((Y*100.-CrossY(L))/(CrossY(H)-CrossY(L)),0.,1.);
  const int Q=I*Stride+L;
  const double A=Mount.V[Q].Z,B=Mount.V[Q+1].Z,C0=Mount.V[Q+Stride].Z,E=Mount.V[Q+Stride+1].Z;
  return .01*(U>T?A*(1.-U)+C0*(U-T)+E*T:A*(1.-T)+B*(T-U)+E*U);
 };
 // Keep understory variation independent of the rock and canopy random sequences.
 FRandomStream Shoots(791+313*Tile);
 for(int I=0;I<(Base?185000:75000);I++){
  double X=R.FRandRange(MinX,Finish),D=R.FRandRange(-1390,1390),Y=Highlands::Bend(X)+D;
  if(FMath::Abs(D)<Highlands::Bank(X)+12)continue;
  double Patch=FMath::PerlinNoise2D({X/313.,Y/193.})+.42*FMath::PerlinNoise2D({X/61.,Y/71.});
  if(Patch+R.FRandRange(-.24,.27)<-.103)continue;
  double Z=GroundAt(X,Y);
  if(Z<-.33||Z>954+287.*Patch)continue;
  double Slope=FMath::Abs(Highlands::Wall(X,D+8)-Z)+FMath::Abs(Highlands::Wall(X+8,D)-Z);
  if(Slope>9.)continue;
  double L=R.FRandRange(.52,1.28)*(1.+Patch*.25),W=R.FRandRange(.83,1.21)*L;
  const double Shore=FMath::Abs(D)-Highlands::Bank(X);
  const double Stand=FMath::PerlinNoise2D({X/170.,Y/123.});
  const int Family=Z<120.&&Shore<165.&&Shoots.FRand()<.44?5:(Shoots.FRand()<.41+Stand*.46&&Z<670.?4:3);
  // Preserve the random stream for the ground cover when changing the canopy.
  FRandomStream Crown(int32(HashCombine(GetTypeHash(FMath::FloorToInt(X*4.)),GetTypeHash(FMath::FloorToInt(Y*4.)))));
  const double Exposure=FMath::Clamp(Slope*.06+Z*.00045-.18*Stand,0.,.87);
  const int Form=Crown.FRand()<Exposure*.42 ? (Family==5?3:2) : Crown.RandRange(0,3);
  const int Species=Form==0?Family:8+3*(Family-3)+Form-1;
  const double Aspect=Crown.FRandRange(.78,1.19);
  L*=Crown.FRandRange(.89,1.13)*(1.-Exposure*.19);
  const FRotator Pose(R.FRandRange(-4,4),R.FRandRange(-180,180),R.FRandRange(-4,4));
  Instances[Species].Emplace(Pose,100.*FVector(X,Y,Z-.38-.081*Slope),FVector(W*Aspect,W/Aspect,L));
  if(Z<114.&&Shore<260.&&Slope<4.4){
   const int Tufts=Shoots.RandRange(2,6);
   for(int G=0;G<Tufts;G++){
    double U=X+Shoots.FRandRange(-17.,17.),V=Y+Shoots.FRandRange(-16.,16.),Offset=V-Highlands::Bend(U);
    if(U<MinX||U>=Finish||FMath::Abs(Offset)<Highlands::Bank(U)+2.)continue;
    double H=GroundAt(U,V),Size=Shoots.FRandRange(.76,1.51);
    if(H<-.73||FMath::Abs(H-Z)>4.5)continue;
    const double Dx=(GroundAt(U+1.,V)-GroundAt(U-1.,V))*.5;
    const double Dy=(GroundAt(U,V+1.)-GroundAt(U,V-1.))*.5;
    const FQuat Ground=FQuat::FindBetweenNormals(FVector::UpVector,FVector(-Dx,-Dy,1.).GetSafeNormal());
    Instances[7].Emplace(Ground*FQuat(FVector::UpVector,Shoots.FRandRange(0.,6.28)),100.*FVector(U,V,H-.08),FVector(Size,Size,Size*.93));
   }
  }
  if(Z>390.||Slope>5.5||Shoots.FRand()>(Shore<122?.49:.21))continue;
  // Saplings and clumps along moist margins. Each root is sampled separately.
  int Group=Shoots.RandRange(2,5);
  for(int N=0;N<Group;N++){
   double U=X+Shoots.FRandRange(-15.,15.),V=Y+Shoots.FRandRange(-12.,12.),Offset=V-Highlands::Bend(U);
   if(U<MinX||U>=Finish||FMath::Abs(Offset)<Highlands::Bank(U)+2.)continue;
   double H=GroundAt(U,V);
   if(H<-.34||FMath::Abs(H-Z)>6.)continue;
   int Kind=N==0&&Shore>64.?Species:6;
   double Size=Kind==6?Shoots.FRandRange(.42,1.57):Shoots.FRandRange(.2,.57);
   Instances[Kind].Emplace(FRotator(0,Shoots.FRandRange(-180.,180.),0),100.*FVector(U,V,H-.22),FVector(Size,Size,Size*Shoots.FRandRange(.77,1.18)));
  }
 }
 }
 void ShadowRelief(UProceduralMeshComponent* Parent,int Skip){
  constexpr int Width=541;
  constexpr int Across=69;
  const int Rows=Mount.V.Num()/Width;
  TArray<FVector> P;TArray<int32> Indices;
  for(int I=0;I<Rows;I+=Skip){
   for(int J=100;J<=440;J+=5){
    FVector Point=Mount.V[I*Width+J];
    Point.Z-=FMath::Clamp(Point.Z*.065,2900.,13800.);
    int Q=P.Add(Point);
    if(I>0&&J>100)Indices.Append({Q-Across-1,Q-Across,Q,Q-Across-1,Q,Q-1});
   }
  }
  auto* Relief=NewObject<UProceduralMeshComponent>(Parent->GetOwner());
  Relief->SetupAttachment(Parent);
  Relief->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Relief->SetHiddenInGame(true);Relief->SetCastShadow(true);Relief->SetCastHiddenShadow(true);
  Relief->CreateMeshSection_LinearColor(0,P,Indices,{},{},{},{},false);
  Relief->RegisterComponent();
 }
 static void Remove(UProceduralMeshComponent* Mesh){
  if(auto* Proxy=Mesh->GetChildComponent(0))Proxy->DestroyComponent();
  Mesh->DestroyComponent();
 }
 void Upload(UProceduralMeshComponent* Mesh,UMaterialInstanceDynamic* Water,UMaterialInstanceDynamic* Foam,UMaterialInstanceDynamic* Ridge,UMaterialInstanceDynamic* Spray){
  Mount.Build(Mesh,0,TEXT("Highlands"));
  if(Ridge)Mesh->SetMaterial(0,Ridge);
  River.Build(Mesh,1,TEXT("AlpineRiver"));if(Water)Mesh->SetMaterial(1,Water);
  if(!Falls.V.IsEmpty()){Falls.Build(Mesh,2,TEXT("CascadeFoam"));if(Foam)Mesh->SetMaterial(2,Foam);}
  if(!Mist.V.IsEmpty()){Mist.Build(Mesh,3,TEXT("FallSpray"));if(Spray)Mesh->SetMaterial(3,Spray);}

 }
};

void AKaanJet::RefitBiome(int32 Tile,const TArray<FTransform>* Placements){
 if(auto* Old=RockTiles.Find(Tile)){
  for(auto* C:*Old)if(C)C->DestroyComponent();
  RockTiles.Remove(Tile);
 }
 if(!Placements)return;
 const TCHAR* Names[]={TEXT("Strata"),TEXT("Crag"),TEXT("Granite"),TEXT("Spruce17"),TEXT("Pine17"),TEXT("Alder17"),TEXT("Scrub17"),TEXT("Meadow17"),
  TEXT("Spire18"),TEXT("Wind18"),TEXT("OldFir18"),TEXT("Parasol18"),TEXT("Slope18"),TEXT("Fork18"),TEXT("Young18"),TEXT("Grove18"),TEXT("Lean18")};
 static_assert(UE_ARRAY_COUNT(Names)==UE_ARRAY_COUNT(((FValleyPatch*)nullptr)->Instances));
 for(int K=0;K<UE_ARRAY_COUNT(Names);K++){
  if(Placements[K].IsEmpty())continue;
  const auto Name=Names[K];
  auto* ModelAsset=LoadObject<UStaticMesh>(nullptr,*FString::Printf(TEXT("/Game/Flight/%s.%s"),Name,Name));
  if(!ModelAsset){UE_LOG(LogTemp,Error,TEXT("BIOME_MISSING %s"),Name);continue;}
  auto* C=NewObject<UInstancedStaticMeshComponent>(this);
  C->SetAbsolute(true,true,true);C->SetWorldLocation(FVector::ZeroVector);
  C->SetCollisionEnabled(ECollisionEnabled::NoCollision);C->SetCanEverAffectNavigation(false);
  C->SetStaticMesh(ModelAsset);C->SetCastShadow(K!=7);
  if(K>=2)C->SetAffectDistanceFieldLighting(false);
  C->SetCullDistances(K<2?990000:K==7?26000:K==6?90000:370000,K<2?1350000:K==7?51000:K==6?155000:515000);
  C->AddInstances(Placements[K],false,true,false);C->RegisterComponent();
  RockTiles.FindOrAdd(Tile).Add(C);
  UE_LOG(LogTemp,Display,TEXT("BIOME_18 tile=%d name=%s count=%d nanite=%d"),Tile,Name,C->GetInstanceCount(),int(ModelAsset->HasValidNaniteData()));
 }
}
void AKaanJet::ExtendValley(){
 if(!Ready)return;
 const int Sector=Highlands::Sector(S[0]);
 if(Sector!=LastSector){
  LastSector=Sector;
  for(auto It=StreamLand.CreateIterator();It;++It){
   if(FMath::Abs(It.Key()-Sector)>15){
    RefitBiome(It.Key(),nullptr);FValleyPatch::Remove(It.Value());LandSteps.Remove(It.Key());It.RemoveCurrent();
   }
  }
 }
 if(LandPending.Num()>=2)return;
 for(int Dist=0;Dist<=15;Dist++)for(int Dir:{1,-1}){
  int Tile=Sector+Dir*Dist;
  if(Tile<0||LandPending.Contains(Tile))continue;
  int Step=Dist<=2?34:Dist<=5?136:510;
  if(LandSteps.FindRef(Tile)==Step)continue;
  LandPending.Add(Tile);
  TWeakObjectPtr<AKaanJet> Weak(this);
  Async(EAsyncExecution::ThreadPool,[Weak,Tile,Step](){
   auto Patch=MakeShared<FValleyPatch,ESPMode::ThreadSafe>();
   Patch->Make(Tile,Step);
   AsyncTask(ENamedThreads::GameThread,[Weak,Tile,Step,Patch](){
    auto* Jet=Weak.Get();
    if(!Jet||!Jet->HasActorBegunPlay())return;
    Jet->LandPending.Remove(Tile);
    if(FMath::Abs(Tile-Jet->LastSector)>15)return;
    auto* Chunk=NewObject<UProceduralMeshComponent>(Jet);
    Chunk->SetAbsolute(true,true,true);Chunk->SetWorldLocation(FVector::ZeroVector);
    Chunk->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Chunk->SetCastShadow(false);
    Patch->Upload(Chunk,Jet->RiverShader,Jet->FallShader,Jet->RidgeShader,Jet->SprayShader);
    Chunk->RegisterComponent();
    if(Step==34)Patch->ShadowRelief(Chunk,3);
    Jet->RefitBiome(Tile,Step==34?Patch->Instances:nullptr);
    if(auto* Old=Jet->StreamLand.FindRef(Tile))FValleyPatch::Remove(Old);
    Jet->StreamLand.Add(Tile,Chunk);Jet->LandSteps.Add(Tile,Step);
    if(Jet->LongQA)UE_LOG(LogTemp,Display,TEXT("LAND_PATCH id=%d step=%d trees=%d"),Tile,Step,Patch->Instances[3].Num()+Patch->Instances[4].Num());
   });
  });
  return;
 }
}
