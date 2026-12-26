// Glare shield and encoder hardware in local cockpit centimetres.
{
 // The rolled edge rises over the instruments, pinches at the vents and
 // turns down at the sides. Each section is swept along the curved brow.
 auto Brow=[](int I,int J) {
  const double Y=I*.42,T=FMath::Abs(Y)/35.28;
  const double Drop=FMath::SmoothStep(.68,1.,T);
  const double Top=64.43-.71*T*T-3.27*Drop;
  const FVector2D Profile[]={{7.4,-1.15},{3.,-.18},{.65,.0},{.19,-.06},{-.16,-.27},{-.37,-.55},{-.39,-.96},{-.32,-1.48},{-.085,-1.89},{.41,-2.16},{1.42,-2.34},{3.95,-2.46}};
  return FVector(585.94+1.75*T*T+Profile[J].X,Y,Top+Profile[J].Y);
 };
 for(int I=-84;I<84;I++){
  for(int J=0;J<11;J++){
   const auto Shade=J==1?Soft:(J>7?Black:Charcoal);
   Trim.Quad(Brow(I,J),Brow(I,J+1),Brow(I+1,J+1),Brow(I+1,J),Shade);
  }
  if(I%2==0){
   auto P=Brow(I,5)+FVector(-.048,.16,-.17);
   Trim.Box(P.X,P.Y,P.Z,.05,.431,.054,FLinearColor(.118,.113,.098));
  }
 }
 // A chamfered annulus around each rotary encoder, index markings and
 // split retaining rings. The interior is open to expose the original dial.
 for(double Side:{-1.,1.}) {
  for(double Centre:{25.6,31.1}){
   const double Y=Side*Centre;
   auto Polar=[Y](double T,double R,double X){
    return FVector(X,Y+R*FMath::Cos(T),54.+R*FMath::Sin(T));
   };
   for(int J=0;J<72;J++){
    const double A=J*PI/36.,B=A+PI/36.;
    auto Step=[&](FStripMesh& Part,double R,double R2,double X,double X2,FLinearColor Color){
     Part.Quad(Polar(A,R,X),Polar(A,R2,X2),Polar(B,R2,X2),Polar(B,R,X),Color);
    };
    Step(Trim,2.53,2.53,592.,590.17,Black);
    Step(Chrome,2.53,2.38,590.17,589.98,Rim);
    Step(Trim,2.38,2.06,589.98,589.98,Black);
    if(J%4==0&&(J<42||J>66))Step(Trim,2.39,J%12?2.23:2.08,589.94,589.94,Nickel);
    Step(Chrome,2.08,2.03,589.93,590.18,Nickel);
   }
  }
  // Tapered side cheeks transition into the canopy sills.
  for(int I=0;I<28;I++){
   auto Cheek=[Side](int J,int K){
    double T=J/28.;
    double Y=Side*(34.25+6.24*T);
    double Z=61.2-5.6*T-4.87*T*T;
    return FVector(587.3-10.84*T+(K==0?7.:K==1?.6:K==2?0.:.37),Y,Z-(K==0?.6:K==1?0.:K==2?.56:2.1));
   };
   for(int J=0;J<3;J++){
    auto P=Cheek(I,J),Q=Cheek(I+1,J),R=Cheek(I+1,J+1),Corner=Cheek(I,J+1);
    if(Side<0)Trim.Quad(P,Q,R,Corner,J==1?Rim:Soft);
    else Trim.Quad(P,Corner,R,Q,J==1?Rim:Soft);
   }
  }
  // Toggle guards with radiused ends and a recessed fastener at each foot.
  for(int I=0;I<3;I++){
   const double X=555.+7.6*I;
   for(double Offset:{-1.55,1.55}){
    auto Loop=[=](int J,int K){
     double A=J*PI/22.,B=K*PI/5.;
     double R=2.37+.147*FMath::Cos(B);
     return FVector(X+R*FMath::Cos(A),Side*(41.2+Offset)+.147*FMath::Sin(B),52.6+1.23*R*FMath::Sin(A));
    };
    for(int J=0;J<22;J++)for(int K=0;K<10;K++)
     Chrome.Quad(Loop(J,K),Loop(J,K+1),Loop(J+1,K+1),Loop(J+1,K),Rim);
   }
  }
  // Anodised chamfer and inset seal on the sloped display.
  for(int Bottom=0;Bottom<2;Bottom++){
   double Z=Bottom?15.62:37.05, X=Bottom?596.22:593.45;
   for(int I=0;I<3;I++){
    double A=I*PI/6.,B=A+PI/6.;
    auto P=[=](double T,double Y){return FVector(X-.25-.23*FMath::Cos(T),Side*Y,Z+(Bottom?-1:1)*.24*FMath::Sin(T));};
    auto U=P(A,0),V=P(A,31.2),W=P(B,31.2),D=P(B,0);
    if((Side>0)==bool(Bottom))Chrome.Quad(U,V,W,D,Rim);
    else Chrome.Quad(D,W,V,U,Rim);
   }
  }
 }
}
