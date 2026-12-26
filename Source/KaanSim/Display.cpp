#include "KaanGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"

// Each instrument is painted into the display mesh's texture, including in external views.
void AKaanJet::PaintPanel(UCanvas* C,int32 Width,int32 Height){
 if(!C||!GEngine)return;
 if(FMath::Abs(S[5])>31&&View==1&&FParse::Param(FCommandLine::Get(),TEXT("Review")))UE_LOG(LogTemp,Display,TEXT("Deck bank=%.2f pitch=%.2f"),S[5],S[3]);
 using V=FVector2D;
 using F=FLinearColor;
 const F Cyan(.05,.6,.83),White(.81,.95,1),Mint(.23,1,.56),Orange(1,.58,.08),Dim(.04,.12,.17),Blue(.003,.016,.029);
 const double ClearanceFt=FMath::Max(0.,S[8]-FMath::Max(0.f,RiverBed(S[0],S[1])))/.3048;
 auto L=[&](V A,V B,float W,F Col){C->K2_DrawLine(A,B,W,Col);};
 auto T=[&](V P,FString Label,F Col,double Size){
  C->K2_DrawText(GEngine->GetMediumFont(),Label,P,V(Size,Size),Col,0,F::Transparent,V::ZeroVector,true,true);
 };
 auto Arc=[&](V P,double Radius,double Start,double End,F Col,float Stroke){
  int N=FMath::Max(1,FMath::CeilToInt((End-Start)/5.));
  V A=V(Radius,0).GetRotated(Start);
  for(int I=1;I<=N;I++){V B=V(Radius,0).GetRotated(Start+(End-Start)*I/N);L(P+A,P+B,Stroke,Col);A=B;}
 };
 L({0,21},{1280,21},42,Blue);
 L({0,421},{1280,421},53,Blue);
 for(int X:{324,945})L({double(X),44},{double(X),394},3,Dim);
 T({157,21},TEXT("01    NAV"),Cyan,1.38);
 T({635,21},FString::Printf(TEXT("HDG    %03d"),(FMath::RoundToInt(S[4])+360)%360),Mint,1.7);
 T({1110,21},TEXT("02    SYS"),Cyan,1.38);
 V Nav(158,216);
 DrawValleyChart(C,Nav);
 for(int J=0;J<4;J++){
  V P=V(0,-1).GetRotated(J*90.-S[4]);
  L(Nav+P*14,Nav+P*107,1,Dim);
 }
 T({277,60},TEXT("10 KM"),Cyan,.97);
 for(int R:{58,119})Arc(Nav,R,0,360,Dim,2);
 for(int I=0;I<36;I++){
  double A=I*10-90-S[4];L(Nav+V(118,0).GetRotated(A),Nav+V(I%3?112:105,0).GetRotated(A),2,White);
  if(I%9==0)T(Nav+V(138,0).GetRotated(A),FString::Chr(TEXT("NESW")[I/9]),Cyan,1.32);
 }
 // North-aligned runway, 10 km chart radius, rotating with heading.
 V A=Nav+V(-S[1],S[0])*.0118;A=Nav+(A-Nav).GetRotated(-S[4]);
 V B=A+V(0,-47.2).GetRotated(-S[4]);
 if((A-Nav).Size()<115 && (B-Nav).Size()<115)L(A,B,6,White);
 L(Nav+V(-19,7),Nav+V(0,-14),5,Mint);L(Nav+V(19,7),Nav+V(0,-14),5,Mint);
 T({155,369},FString::Printf(TEXT("M   %.3f"),S[36]),Mint,1.52);
 // Horizon is clipped to a rectangle in panel coordinates.
 for(int Y=55;Y<388;Y+=3){
  double Bnk=FMath::DegreesToRadians(S[5]),Dx=sin(Bnk),Dy=cos(Bnk);
  double Mid=(Y-221)*Dy-S[3]*4;
  const double Grade=.6+.38*FMath::Clamp(1.-FMath::Abs(Mid)/190.,0.,1.);
  F SkyColor=F(.009,.082,.178)*Grade,Dirt=F(.11,.042,.014)*Grade;
  double X=FMath::Clamp(634.-Mid/(FMath::Abs(Dx)>.00001?Dx:.00001),461.,807.);
  if(X>461)L({461.,double(Y)},{X,double(Y)},3.1,Dx<0?Dirt:SkyColor);
  if(X<807)L({X,double(Y)},{807.,double(Y)},3.1,Dx<0?SkyColor:Dirt);
 }
 for(int I=-90;I<=90;I+=5){
  double Y=(S[3]-I)*4;
  if(FMath::Abs(Y)>127)continue;
  double Len=I==0?118:I%10==0?61:32;
  auto At=[&](double X){return V(634,221)+V(X,Y).GetRotated(-S[5]);};
  L(At(-Len),At(Len),I?2:4,White);
  if(I&&I%10==0)T(At(-Len-24),FString::FromInt(I),White,1.);
 }
 for(double Sign:{-1.,1.}){
  L({634+Sign*85,221},{634+Sign*27,221},6,Orange);L({634+Sign*27,221},{634+Sign*27,239},6,Orange);
  double X=634+Sign*233;
  C->K2_DrawBox({X-55,191},{110,60},3,Mint);
  const double Current=Sign<0?S[43]*3.6:ClearanceFt;
  const double Inc=Sign<0?50.:(Current>10000?1000.:250.);
  const int At=FMath::FloorToInt(Current/Inc);
  for(int I=-5;I<=6;I++){
   if(At+I<0)continue;
   const double Y=221.+(Current/Inc-At-I)*24.;
   if(Y<118.||Y>320.||FMath::Abs(Y-221.)<34.)continue;
   const bool Major=(At+I)%2==0;
   L({X-Sign*47,Y},{X-Sign*(Major?29.:37.),Y},2,Major?White:Dim);
   if(Major)T({X+Sign*11,Y},FString::FromInt(int((At+I)*Inc)),White,1.06);
  }
  T({X,91},Sign<0?TEXT("TAS"):TEXT("AGL"),Cyan,1.48);
  T({X,220},FString::Printf(TEXT("%.0f"),Current),Mint,1.94);
  T({X,345},Sign<0?TEXT("KM/SA"):TEXT("FT"),White,1.26);
 }
 L({629,221},{639,221},7,Orange);
 V Dial(1110,163);Arc(Dial,86,145,395,Dim,8);Arc(Dial,86,145,145+250*S[9],Mint,8);
 for(int I=0;I<=10;I++)L(Dial+V(69,0).GetRotated(145+I*25),Dial+V(77,0).GetRotated(145+I*25),3,White);
 T(Dial,FString::Printf(TEXT("%.0f%%"),100*S[9]),White,2.4);
 T({1110,226},TEXT("POWER"),Cyan,1.4);
 L({965,251},{1255,251},1.6,Dim);
 L({965,303},{1255,303},1.6,Dim);
 L({965,347},{1255,347},1.6,Dim);
 for(int Side:{-1,1}){
  double X=1110+Side*115;
  for(int I=0;I<17;I++)L({X-8,236.-I*9},{X+8,236.-I*9},6,I<Spool*17?(I>14?Orange:Mint):Dim);
  T({X,63},Side==1?TEXT("R"):TEXT("L"),Cyan,1.0);
 }
 Arc({634,209},131,216,324,White,2);
 for(int I=-4;I<=4;I++){
  V Vec=V(0,-1).GetRotated(I*12);
  L(V(634,209)+Vec*131,V(634,209)+Vec*(I%2?124:119),2,White);
 }
 V BankPointer=V(0,-1).GetRotated(FMath::Clamp(-S[5],-54.,54.));
 L(V(634,209)+BankPointer*135,V(634,209)+BankPointer*118,5,Orange);
 T({632,367},FString::Printf(TEXT("AOA   %+.1f"),S[21]),White,1.11);
 T({1110,281},FString::Printf(TEXT("VS    %+.0f"),S[13]*196.85),White,1.62);
 T({1110,327},FString::Printf(TEXT("FLAP    %.0f"),16.64*S[20]),White,1.48);
 T({1110,367},S[10]<.01?TEXT("GEAR   DOWN"):S[10]>.99?TEXT("GEAR   UP"):TEXT("GEAR   TRANSIT"),S[10]>.01&&S[10]<.99?Orange:Mint,1.37);
 T({150,420},S[24]?TEXT("REVERSAL"):Auto?TEXT("AUTO"):TEXT("MANUAL"),Mint,1.51);
 T({635,420},FString::Printf(TEXT("PITCH  %+.1f      BANK  %+.1f      LOAD  %.1f G"),S[3],S[5],S[22]),White,1.39);
 T({1110,420},FString::Printf(TEXT("T   %02d:%02d"),int(S[11])/60,int(S[11])%60),Cyan,1.54);
}
