#include "KaanGame.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
void AKaanHUD::DrawHUD(){
 Super::DrawHUD();
 auto* J=Cast<AKaanJet>(PlayerOwner->GetPawn());
 if(!J||!Canvas||(J->Hide&&!J->Help&&!J->Freeze&&!J->Failed&&!J->S[15]))return;
 const double* S=J->S;
 float K=FMath::Min(Canvas->SizeX/1440.f,Canvas->SizeY/810.f);
 float W=Canvas->SizeX/K,H=Canvas->SizeY/K,X=W*.5,Y=H*.5;
 FLinearColor White(.955,.974,1),Ink(.005,.011,.018,.84),Mint(.29,.96,.77),Pale(.56,.68,.76),Gold(1,.59,.145),Rule(.62,.72,.8,.36);
 auto box=[&](float A,float B,float C,float D,FLinearColor Col){DrawRect(Col,A*K,B*K,C*K,D*K);};
 auto line=[&](float A,float B,float C,float D,FLinearColor Col,float R=1.f){DrawLine(A*K,B*K,C*K,D*K,Col,K*R);};
 auto label=[&](FString T,float A,float B,float L,FLinearColor Col,float Align=0.f){
  float TW,TH;auto* Font=L>=1.4?GEngine->GetLargeFont():GEngine->GetMediumFont();
  float Sc=K*L;GetTextSize(TEXT("H"),TW,TH,Font,1);
  Sc*=19.f/FMath::Max(TH,1.f);GetTextSize(T,TW,TH,Font,Sc);
  DrawText(T,Col,K*A-Align*TW,K*B-TH*.5f,Font,Sc);
 };
 auto num=[](double N){return FString::Printf(TEXT("%.0f"),FMath::Abs(N)<.5?0.:N);};
 auto shade=[&](float A,float B,float C,float D,float Alpha,bool Vertical){
  for(int I=0;I<175;I++){
   float F=I/175.f;
   box(A+(Vertical?0:C*F),B+(Vertical?D*F:0),Vertical?C:C/175.f,Vertical?D/175.f:D,{.0025f,.006f,.011f,Alpha*(1.f-FMath::SmoothStep(.16f,1.f,F))});
  }
 };
 const TCHAR* Sky[]={TEXT("Bulutlu gündüz"),TEXT("Yıldızlı gece"),TEXT("Gün batımı"),TEXT("Yağmurlu")};
 const int SkyMode=J->Night?1:J->Dusk?2:J->Weather==2?3:0;
 const TCHAR* Stage[]={TEXT("APRON"),TEXT("TAKSİ"),TEXT("BEKLEME"),TEXT("KALKIŞ"),TEXT("TIRMANIŞ"),TEXT("UÇUŞ")};
 int HDG=(FMath::RoundToInt(S[4])+3600)%360;
 bool Menu=!J->Flying&&J->View==0&&!J->Help;
 if(Menu){
  shade(0,0,720,H,.96,false);
  shade(0,H,W,-142,.72,true);
  float A=68;
  for(int I=0;I<3;I++){
   float Q=A+I*8;
   line(Q,73,Q+10,56,Gold,4);line(Q+10,56,Q+17-I*3,73-I*5,Gold,3);
  }
  label(TEXT("U Ç U Ş   S İ M Ü L A T Ö R Ü"),A+54,65,.84,White);
  // Geometric logotype, rendered at the current viewport resolution.
  float Top=Y-211;
  for(int I=0;I<160;I++){
   float U=(I+.5f)/160, B=Top+U*73;
   auto bar=[&](float Left,float Width){box(A+Left,B,Width,.47,White);};
   bar(0,13);bar(12+FMath::Abs(U-.5)*77,17);
   for(float L:{76.f,159.f}){
    bar(L+31*(1-U),13);bar(L+31+31*U,13);
    if(U>.62&&U<.76)bar(L+22,35);
   }
   bar(245,13);bar(245+54*U,14);bar(300,13);
  }
  label(TEXT("P1     /     HANGAR  01      •      PİST  36"),A+2,Y-105,.98,Gold);
  box(A,Y-55,313,1,Rule);
  label(TEXT("GÖKYÜZÜ     /     8   FIRTINA"),A,Y-26,.79,Pale);
  label(J->Storm?TEXT("Fırtına"):J->DayCycle?TEXT("Gün döngüsü"):Sky[SkyMode],A,Y+6,1.31,White);
  for(int I=0;I<4;I++){
   float L=A+I*52;
   bool Active=I==SkyMode&&!J->DayCycle&&!J->Storm;
   box(L,Y+35,46,29,Active?Gold:FLinearColor(.165,.217,.265,.55));
   label(num(I+1),L+23,Y+49,1,Active?Ink:White,.5);
  }
  label(num((J->Weather==0?4.:J->Weather==1?8.:J->Weather==2?6.:1.8)*1.94384)+TEXT(" KT"),A+313,Y+49,.91,Pale,1);
  float MX=-1,MY=-1;PlayerOwner->GetMousePosition(MX,MY);
  bool Over=MX/K>=A&&MX/K<=A+313;
  bool Start=Over&&MY/K>=Y+109&&MY/K<Y+164;
  bool Manual=Over&&MY/K>=Y+172&&MY/K<Y+226;
  label(TEXT("7    Gün döngüsü"),A,Y+86,.91,J->DayCycle?Gold:White);
  label(TEXT("Y    Sinema kamerası"),A+313,Y+86,.83,Pale,1);
  box(A,Y+109,313,55,Start?White:Gold);
  label(J->Valley?TEXT("Vadi uçuşu"):TEXT("Otomatik kalkış"),A+17,Y+135,1.15,Ink);
  label(TEXT("ENTER"),A+293,Y+136,.93,Ink,1);
  box(A,Y+172,313,54,Manual?FLinearColor(.11,.19,.27,.96):FLinearColor(.056,.086,.115,.79));
  label(J->Valley?TEXT("6    Nehir vadisi  •  açık"):TEXT("6    Nehir vadisi"),A+1,Y+246,.89,J->Valley?Gold:Pale);
  label(TEXT("Manuel uçuş"),A+17,Y+198,1.15,White);
  label(TEXT("F"),A+293,Y+198,1,White,1);
  label(TEXT("H    Kontroller       C    Kamera       X    Geniş açı       O    Kanopi"),A,H-50,.98,White);
  box(W-284,H-53,7,7,J->Ready?Mint:Gold);
  label(J->Ready?TEXT("JSBSIM   /   120 Hz     •     V18"):TEXT("UÇUŞ MODELİ YÜKLENİYOR"),W-66,H-50,.9,White,1);
 }else if(J->View==1){
  if(J->ZoomPanel<.05&&FMath::Abs(J->LookYaw)+FMath::Abs(J->LookPitch)<.1){
   FLinearColor Lime(.17,1,.40,.98),Shade(.004,.032,.021,.78);
   float U=W/1440.f;Y-=W*.022;
   auto txt=[&](FString T,float DX,float DY){
    label(T,X+U*(DX+.8),Y+U*(DY+1.3),U*.89,Shade,.5);
    label(T,X+U*DX,Y+U*DY,U*.89,Lime,.5);
   };
   auto seg=[&](float A,float B,float C,float D){
    line(X+U*A,Y+U*B,X+U*C,Y+U*D,{.002,.015,.011,.32},2.8*U);
    line(X+U*A,Y+U*B,X+U*C,Y+U*D,Lime,1.3*U);
   };
   txt(FString::Printf(TEXT("%03d"),HDG),0,-74);
   txt(num(S[43]*3.6),-66,-33);txt(TEXT("KM/SA"),-66,-11);txt(num(FMath::Max(0.,S[8]-FMath::Max(0.f,J->RiverBed(S[0],S[1])))/.3048),69,-33);
   txt(S[24]?TEXT("REV"):J->Auto?TEXT("AUTO"):TEXT("MAN"),0,22);
   txt(FString::Printf(TEXT("M%.3f"),S[36]),-66,22);
   txt(FString::Printf(TEXT("%.1fG"),S[22]),-63,3);
   txt(FString::Printf(TEXT("%+.0f°"),S[3]),63,3);
   for(float Sign:{-1.f,1.f}){
    seg(Sign*48,-46,Sign*92,-46);seg(Sign*48,-20,Sign*92,-20);
    seg(Sign*92,-46,Sign*92,-20);
    for(int I=0;I<4;I++)seg(Sign*(27+I*12),-79,Sign*(27+I*12),-74);
   }
   float Roll=FMath::DegreesToRadians(-S[5]),R=FMath::Cos(Roll),T=FMath::Sin(Roll);
   for(float Side:{-1.f,1.f}){
    seg(Side*7,-33,Side*18,-33);seg(Side*7,-33,0,-29);
    seg(Side*17,-81,Side*17,-67);
    for(int I=-1;I<=1;I++){
     float B=(S[3]-5*(FMath::RoundToInt(S[3]/5)+I))*6.8;
     if(FMath::Abs(B)<16||FMath::Abs(B)>39)continue;
     seg(14*Side*R-B*T,14*Side*T+B*R-31,34*Side*R-B*T,34*Side*T+B*R-31);
    }
   }
   if(S[8]>2){
    float F=FMath::Clamp(float(S[21])*6.8f,-30.f,32.f)-33;
    for(int I=0;I<16;I++)seg(5*FMath::Cos(.392699*I),F+5*FMath::Sin(.392699*I),5*FMath::Cos(.392699*(I+1)),F+5*FMath::Sin(.392699*(I+1)));
    seg(-12,F,-5,F);seg(5,F,12,F);seg(0,F-5,0,F-10);
   }
   Y=H*.5;
  }
 }else{
  shade(0,0,W,128,.66,true);shade(0,H,W,-170,.78,true);
  label(TEXT("KAAN   /   P1"),40,40,1.15,White);
  label(J->Flying?Stage[FMath::Clamp(int(S[16]),0,5)]:TEXT("HANGAR  01"),40,68,.85,Gold);
  for(int I=-4;I<=4;I++){
   int D=FMath::RoundToInt(S[4]/5)*5+5*I;
   float L=X+(D-S[4])*10;
   if(FMath::Abs(X-L)<37||FMath::Abs(X-L)>204)continue;
   line(L,27,L,D%10?34:40,Pale,1.5);
   if(D%10==0)label(num((D+3600)%360),L,53,.8,Pale,.5);
  }
  label(FString::Printf(TEXT("%03d°"),HDG),X,39,1.27,White,.5);
  line(X-5,59,X,54,Gold,2);line(X,54,X+5,59,Gold,2);
  label(S[24]?TEXT("YARIM DÖNGÜ"):J->Auto?TEXT("OTOMATİK"):TEXT("MANUEL"),W-40,40,1.03,Mint,1);
  label(S[10]>.99?TEXT("L   /   YARIM DÖNGÜ"):TEXT("H   /   KONTROLLER"),W-40,68,.8,White,1);
  const TCHAR* Types[]={TEXT("TAS KM/SA"),TEXT("AGL   FT"),TEXT("DİKEY   FPM"),TEXT("YÜK   G"),TEXT("GAZ   %")};
  const double V[]={S[43]*3.6,FMath::Max(0.,S[8]-FMath::Max(0.f,J->RiverBed(S[0],S[1])))/.3048,S[13]*196.85,S[22],S[9]*100};
  for(int I=0;I<5;I++){
   float A=40+116*I;
   label(Types[I],A,H-88,.82,Pale);
   label(I==3?FString::Printf(TEXT("%.1f"),V[I]):num(V[I]),A,H-52,1.72,White);
   if(I<4)box(A+96,H-91,1,52,Rule);
  }
  box(600,H-91,1,52,Rule);
  label(TEXT("MACH"),622,H-88,.82,Pale);
  label(FString::Printf(TEXT("%.3f"),S[36]),622,H-52,1.72,S[36]>=1?Mint:White);
  box(504,H-30,78,3,Rule);box(504,H-30,78*S[9],3,Gold);
  label(S[23]>.03?TEXT("HAVA FRENİ"):S[10]<.01?TEXT("TAKIMLAR AÇIK"):S[10]>.99?TEXT("TAKIMLAR KAPALI"):TEXT("TAKIMLAR HAREKETTE"),W-40,H-86,.89,S[23]>.03?Gold:White,1);
  label(FString::Printf(TEXT("IAS  %.0f KT     %+.0f °C     %s"),S[6],S[25],J->Night?TEXT("GECE"):J->Storm?TEXT("FIRTINA"):J->Weather==2?TEXT("YAĞMUR"):J->DayCycle?(J->DayPhase<.25f?TEXT("GÜN DOĞUMU"):J->DayPhase>.75f?TEXT("GÜN BATIMI"):TEXT("GÜNDÜZ")):J->Dusk?TEXT("GÜN BATIMI"):TEXT("GÜNDÜZ")),W-40,H-116,.84,Pale,1);
  label(FString::Printf(TEXT("B    GÖKDOĞAN     %d / 2"),2-J->Used-int(J->ShowTime>=2.42f)),W-40,H-51,1.12,J->Used+int(J->ShowTime>=2.42f)<2?White:Pale,1);
 }
 FString Info;
 if(J->Failed)Info=TEXT("Uçuş modeli yüklenemedi");
 else if(S[15])Info=TEXT("Uçuş sonlandı     /     R    Yeniden başlat");
 else if(J->Freeze)Info=TEXT("DURAKLATILDI     /     P    Devam et");
 else if(J->Notice>0)Info=J->Alert;
 else if(J->Flying&&J->View!=10&&J->PassAge<4.f){
  if(J->Muted||J->Master<=0)Info=TEXT("MACH 1 GEÇİLDİ     /     M   Sesi aç     U   Dış geçiş");
  else if(J->View==1||!J->ChaseAudio)Info=TEXT("MACH 1 GEÇİLDİ     /     U   Dışarıdan dinle");
  else Info=TEXT("MACH 1 GEÇİLDİ     /     U   Sabit kameradan izle");
 }
 else if(J->Flying&&J->View!=10&&S[36]>.9&&(J->Muted||J->Master<=0))Info=TEXT("SES KAPALI     /     M   Sesi aç");
 else if(J->Flying&&J->CanopyPhase>0)Info=TEXT("Kanopi kapanıyor");
 else if(!Menu&&!J->Flying)Info=TEXT("ENTER    Kalkış       F    Manuel       O    Kanopi       END    Hangar");
 if(!Info.IsEmpty()&&!J->Help){
  float Z=J->View==1?44.f:112.f;
  box(X-283,Z-20,566,40,Ink);label(Info,X,Z,1,Gold,.5);
 }
 if(J->Help){
  box(0,0,W,H,{.001,.005,.01,.59});box(X-383,Y-286,766,572,{.008,.018,.028,.98});
  label(TEXT("Uçuş kontrolleri"),X-343,Y-236,1.83,White);
  label(TEXT("H    KAPAT"),X+340,Y-235,.95,Gold,1);
  const TCHAR* Keys[]={TEXT("ENTER   /   F"),TEXT("W   S"),TEXT("↑    ↓"),TEXT("A   D    /    Q   E"),TEXT("BOŞLUK   /   G"),TEXT("B    /    J"),TEXT("C  HOME  END  X  U"),TEXT("V    K    I    /    O"),TEXT("FARE"),TEXT("1   2   3   4"),TEXT("N   M   PGUP  PGDN"),TEXT("P    R    TAB")};
  const TCHAR* Desc[]={TEXT("Otomatik kalkış   /   Manuel ve otomatik geçişi"),TEXT("Gaz artır ve azalt"),TEXT("Burun aşağı ve yukarı"),TEXT("Yatış   /   Yön dümeni"),TEXT("Tekerlek veya hava freni   /   İniş takımları"),TEXT("Gökdoğan bırak   /   Takip kamerasını aç veya kapat"),TEXT("Kamera / Kokpit / Dış / Geniş / Sabit geçiş"),TEXT("Kanat, kuyruk, kanopi   /   Parkta kanopiyi hareket ettir"),TEXT("Sol tuşla döndür, sağ tuşla kokpitte bak, tekerlekle yaklaş"),TEXT("Gündüz, yıldızlı gece, gün batımı, yağmur"),TEXT("Motor A-B / Sesi kapat / Ses düzeyi"),TEXT("Duraklat, sıfırla, göstergeleri gizle")};
  for(int I=0;I<12;I++){
   float B=Y-191+I*35;
   box(X-344,B-17,688,1,Rule);label(Keys[I],X-343,B,.91,Mint);label(Desc[I],X-136,B,.97,White);
  }
  label(TEXT("T   Dış kamerada sonik patlama     /     L   Yarım döngü     /     Z   Gösterge"),X,Y+229,.93,Gold,.5);
  label(TEXT("5   Gün batımı      7   Gün döngüsü      8   Fırtına      Y   Sinema      RT / LT   Gaz"),X,Y+259,.83,Pale,.5);
 }
}
