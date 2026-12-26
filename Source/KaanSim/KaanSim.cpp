#include "KaanGame.h"
#include "Modules/ModuleManager.h"
IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,KaanSim,"KaanSim");
AKaanGame::AKaanGame(){DefaultPawnClass=AKaanJet::StaticClass();HUDClass=AKaanHUD::StaticClass();}
