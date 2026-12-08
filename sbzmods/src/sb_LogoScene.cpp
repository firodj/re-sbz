#include "pch.h"
#include "defer.h"

#include <iostream>
#include <type_traits>
#include <fstream>
#include <cinttypes>

#include "console.hpp"
#include "globals.hpp"
#include "util.hpp"

#include "sbz_header.hpp"
#include "sbz_intern.hpp"
#include "struct.hpp"

namespace sbz {

  bool(__thiscall* CSB_Sound__IsSoundPlaying)(CSB_Sound* This, int nCategory, int nSoundId, bool bIncludeLooping) =
    reinterpret_cast<bool(__thiscall*)(CSB_Sound* This, int nCategory, int nSoundId, bool bIncludeLooping)>(0x49FD20);
  HRESULT(__thiscall*CSB_Sound__LoadIllusionVoice_49F410)(CSB_Sound* This) =
    reinterpret_cast<HRESULT(__thiscall*)(CSB_Sound * This)>(0x49F410);
  HRESULT(__thiscall*CSB_Sound__PlaySound_49FB50)(CSB_Sound* This, int Category, int nIndex, char bMode, char bLoop) =
    reinterpret_cast<HRESULT(__thiscall*)(CSB_Sound* This, int Category, int nIndex, char bMode, char bLoop)>(0x49FB50);
  HRESULT(__thiscall* CSB_Sound__StopSound)(CSB_Sound* This, int nCategory, int nSoundId) =
    reinterpret_cast<HRESULT(__thiscall * )(CSB_Sound * This, int nCategory, int nSoundId)>(0x49FC80);
  bool(__thiscall* CSB_Key__PollLogicalKeys)(CSB_Key* This) =
    reinterpret_cast<bool(__thiscall*)(CSB_Key* This)>(0x487150);
  bool (*CSB_Key__AnyKeyTriggered)(CSB_Key* pKey, int nKeyCount, ...) =
    reinterpret_cast<bool (*)(CSB_Key *pKey, int nKeyCount, ...)>(0x487900);
  int(__stdcall*CollectKeysWithState)(CVectorT4* pOutKeys, EInputState state) =
    reinterpret_cast<int(__stdcall * )(CVectorT4 * pOutKeys, EInputState state)>(0x487A50);
  void* (__thiscall* CVectorT4__Allocate_406970)(CVectorT4* This) =
    reinterpret_cast< void* (__thiscall*)(CVectorT4* )>(0x406970);
  void(__thiscall* CVectorT4__Clear)(CVectorT4* This) =
    reinterpret_cast< void(__thiscall*)(CVectorT4* This)>(0x66F590);
  void(__cdecl* DrawImage2D)(CStructImage2D_80* pImage2D) =
    reinterpret_cast<void(__cdecl *)(CStructImage2D_80 * pImage2D)>(0x707E90);
  CStructImage2D_80* (__cdecl* CStructImage2D_80__InitImage2D_707340)(float nWidth_a1, float nHeight_a2, float fTexScale, char bIsTGA) =
    reinterpret_cast< CStructImage2D_80* (__cdecl*)(float nWidth_a1, float nHeight_a2, float fTexScale, char bIsTGA)>(0x707340);
  void(__cdecl* UpdateSpriteQuadVB_707570)(CStructImage2D_80* pSprite_a1) =
    reinterpret_cast<void(__cdecl*)(CStructImage2D_80* pSprite_a1)>(0x707570);
  char* (*CSB_Path__AppendFileNameFormat)(CSB_Path* pPath, char* pOut, unsigned int nSize, const char* Format, ...) =
    reinterpret_cast<char * (*)(CSB_Path *pPath, char *pOut, unsigned int nSize, const char *Format, ...)>(0x49AF40);
  char* (*CSB_Path__AppendFormat2)(CSB_Path* This, char* pOut, unsigned int nSize, const char* Format, ...) =
    reinterpret_cast<char* (*)(CSB_Path* This, char* pOut, unsigned int nSize, const char* Format, ...)>(0x49B080);

  CStructImage2D_80* (__cdecl* CreateTexFromFileImage_707100)(CString* strPPFileName_a1, CPackFormatSecret* packFmtSec_a2, char nType_a3, CString* strSubFile_a4, float nWidth_a5, float nHeight_a6, float fScale_a7) =
    reinterpret_cast<CStructImage2D_80* (__cdecl*)(CString* strPPFileName_a1, CPackFormatSecret* packFmtSec_a2, char nType_a3, CString* strSubFile_a4, float nWidth_a5, float nHeight_a6, float fScale_a7)
    >(0x707100);
  void(__cdecl* SetupSceneFog_6F3330)(CSceneRenderMgr* pSceneRenderMgr) =
    reinterpret_cast<void(__cdecl*)(CSceneRenderMgr* pSceneRenderMgr)>(0x6F3330);

  HRESULT(__cdecl*SetFogEnable_6F32A0)(DWORD value_a1) =
    reinterpret_cast<HRESULT(__cdecl*)(DWORD value_a1)>(0x6F32A0);
  void (*Do3D_6FA2A0)(CSceneRenderMgr* pRenderMgr, int deltaMs, char a4, char a5) =
    reinterpret_cast<void (*)(CSceneRenderMgr* pRenderMgr, int deltaMs, char a4, char a5)>(0x6FA2A0);
  void (*UpdateTimeDelta_709820)() =
    reinterpret_cast<void (*)()>(0x709820);
  int (__cdecl *GetTimeComulative_709940)()
    = reinterpret_cast<int (__cdecl*)()>(0x709940);
  void (__cdecl *UpdateFrameTiming_696220)(float *pOutFPS, int *pOutDeltaMs, int dwCurrentTime)
    = reinterpret_cast<void (__cdecl*)(float *pOutFPS, int *pOutDeltaMs, int dwCurrentTime)>(0x696220);
  void (__cdecl *DebugPrintSource_416940)(const char *SourceFilePath, int nLineNo)
    = reinterpret_cast<void (__cdecl*)(const char *SourceFilePath, int nLineNo)>(0x416940);
  void (__cdecl *ShowErrors_416810)(int, const char*, char *, char *)
    = reinterpret_cast<void (__cdecl*)(int, const char*, char *, char *)>(0x416810);

  char __fastcall hook_SBLogoScene__DoMainScene_5448F0(SBLogoScene* This, int edx)
  {
    ONCELOG("[sbz] SBLogoScene__DoMainScene_5448F0\n");

    This->nTimeMs_C += This->pGameData->nDeltaMs_D610;

    if (!This->bSoundLoaded_10)
    {
      CSB_Sound__LoadIllusionVoice_49F410(This->pSound);
      CSB_Sound__PlaySound_49FB50(This->pSound, 6, 0, 0, 0);
      This->bSoundLoaded_10 = 1;
    }
    else if (This->nTimeMs_C >= 1000u && !CSB_Sound__IsSoundPlaying(This->pSound, 6, 0, 0))
    {
      InitScene_4951A0(TITLE_SCENE, 0, 3u, 1u, 500, 500);
      return 1;
    }    

    if (This->pKey) {
      CSB_Key__PollLogicalKeys(This->pKey);

      CVectorT4 pOutKeys;
      CVectorT4__Allocate_406970(&pOutKeys);

      bool keyTriggered = ((CSB_Key__AnyKeyTriggered(This->pKey, 3, 0, 1, 2) != 0)
        || CollectKeysWithState(&pOutKeys, InputState_TRIGGER));

      CVectorT4__Clear(&pOutKeys);
      if (keyTriggered) {
        CSB_Sound__StopSound(This->pSound, 6, 0);
        InitScene_4951A0(TITLE_SCENE, 0, 3u, 1u, 500, 500);

      }
    }

    return 1;
  }

  char __fastcall hook_SBLogoScene__DoChildUIRender_544B10(SBLogoScene *This, int edx)
  {
    ONCELOG("[sbz] SBLogoScene__DoChildUIRender_544B10\n");

    for (int i = 0; i < 2; ++i )
    {
      if ( This->spriteLogos_4[i] )
        DrawImage2D(This->spriteLogos_4[i]);
    }
    return 1;
  }

  char __fastcall hook_SBLogoScene__Init_544540(SBLogoScene *This, int edx)
  {
    ONCELOG("[sbz] SBLogoScene__Init_544540\n");

    int TimeComulative_709940; // eax
    float nWidth_v3; // [esp+0h] [ebp-260h]
    float nHeight_v4; // [esp+4h] [ebp-25Ch]
    CString strPPFileName; // [esp+2Ch] [ebp-234h] BYREF
    CString strLogoBMPFileName; // [esp+30h] [ebp-230h] BYREF
    char szPPFileName_v8[260]; // [esp+34h] [ebp-22Ch] BYREF
    char szLogoBMPFileName[260]; // [esp+144h] [ebp-11Ch] BYREF

    memset(szLogoBMPFileName, 0, sizeof(szLogoBMPFileName));

    memset(szPPFileName_v8, 0, sizeof(szPPFileName_v8));

    nHeight_v4 = (float)This->pGlobal->nHeight_15C;
    nWidth_v3 = (float)This->pGlobal->nWidth_158;
    This->spriteLogos_4[0] = CStructImage2D_80__InitImage2D_707340(nWidth_v3, nHeight_v4, 1.0, 0);
    if ( This->spriteLogos_4[1] )
      UpdateSpriteQuadVB_707570(This->spriteLogos_4[0]);
    CSB_Path__AppendFileNameFormat(This->pPath, szPPFileName_v8, 0x104u, "data/sb07_00.pp");
    CSB_Path__AppendFormat2(This->pPath, szLogoBMPFileName, 0x104u, "%s%s", "", "logo.bmp");
    
    CString__SetStringOrByResID_402C50(&strLogoBMPFileName, szLogoBMPFileName);
   
    CString__SetStringOrByResID_402C50(&strPPFileName, szPPFileName_v8);
   
    This->spriteLogos_4[1] = CreateTexFromFileImage_707100(
      &strPPFileName,
      &This->pGameCore2->PackFormatSecret,
      This->pGameCore2->PackFormatSecret.nPackType,
      &strLogoBMPFileName,
      1024.0,
      768.0,
      This->pGlobal->fTexScale_CFA0);

    
    CString__Destructor1(&strPPFileName);
 
    CString__Destructor1(&strLogoBMPFileName);

    if ( This->spriteLogos_4[1] )
    {
      This->spriteLogos_4[1]->scrollSpeed = This->pGlobal->scrollSpeed;
      This->spriteLogos_4[1]->scrollOffsetX = 1;
      This->spriteLogos_4[1]->scrollOffsetY = 1;
      UpdateSpriteQuadVB_707570(This->spriteLogos_4[1]);
    }
    else
    {
     DebugPrintSource_416940(".\\!_SourceFiles\\sb\\scene\\sb_LogoScene.cpp", 151);
     ShowErrors_416810(
        0x1000003,
        "<ÉçÉSèâä˙âª>ÉXÉvÉâÉCÉgÇÃì«Ç›çûÇ›Ç…é∏îs",
        szPPFileName_v8,
        szLogoBMPFileName);                 // "<Logo Initialization> Sprite loading failed"
    }
    SetFogEnable_6F32A0(0);
    SetupSceneFog_6F3330(This->pSceneRenderMgr);
    Do3D_6FA2A0(This->pSceneRenderMgr, 0, 1, 0);
    UpdateTimeDelta_709820();
    TimeComulative_709940 = GetTimeComulative_709940();
    UpdateFrameTiming_696220(0, 0, TimeComulative_709940);
    return 1;
  }

  char (__thiscall *SBTitleScene__DoChildUIRender_500920)(SBTitleScene *This)
    = reinterpret_cast<char (__thiscall*)(SBTitleScene *This)>(0x500920);
  void * (__thiscall *CSB_CursorCtrl__sub_486430)(CSB_CursorCtrl *This)
    = reinterpret_cast<void * (__thiscall*)(CSB_CursorCtrl *This)>(0x486430);

  bool __fastcall hook_SBTitleScene__DoMainUIRender_5008E0(SBTitleScene *This, int _edx)
  {
    ONCELOG("[sbz] SBTitleScene__DoMainUIRender_5008E0\n");
    
    SBTitleScene__DoChildUIRender_500920(This);
    if ( This->pCursorCtrl )
      CSB_CursorCtrl__sub_486430(This->pCursorCtrl);
    return 1;
  }

  void * (__thiscall *CSB_SpriteCtrl__UpdateAllSpriteVB)(CSB_SpriteCtrl *This)
    = reinterpret_cast<void * (__thiscall*)(CSB_SpriteCtrl *This)>(0x486a30);
  int (__thiscall *CSB_SpriteCtrl__DrawAllSprites)(CSB_SpriteCtrl *This)
    = reinterpret_cast<int (__thiscall*)(CSB_SpriteCtrl *This)>(0x44e570);
  bool __fastcall hook_SBTitleScene__DoChildUIRender_500920(SBTitleScene *This, int _edx)
  {
    ONCELOG("[sbz] SBTitleScene__DoChildUIRender_500920\n");

    CSB_SpriteCtrl__UpdateAllSpriteVB(&This->pSpriteCtrl);
    CSB_SpriteCtrl__DrawAllSprites(&This->pSpriteCtrl);
    return 1;
  }


  void register_LogoScene() {
    util::Hook(0x5448F0, hook_SBLogoScene__DoMainScene_5448F0, "SBLogoScene__DoMainScene_5448F0", 0);
    util::Hook(0x544B10, hook_SBLogoScene__DoChildUIRender_544B10, "SBLogoScene__DoChildUIRender_544B10", 0);
    util::Hook(0x544540, hook_SBLogoScene__Init_544540, "SBLogoScene__Init_544540", 0);
    util::Hook(0x5008e0, hook_SBTitleScene__DoMainUIRender_5008E0, "SBTitleScene__DoMainUIRender_5008E0", 0);
    util::Hook(0x500920, hook_SBTitleScene__DoChildUIRender_500920, "SBTitleScene__DoChildUIRender_500920", 0);

  }
};