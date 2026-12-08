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

// ----------------------------------------------------------------------------
// Extracted from: SBTitleScene::Init_4FFA70 @ 0x4FFA70
//
// Title scene one-time setup, runs when the scene is pushed on the stack:
//   1. reset leftovers from the previous scene (background sprite tint,
//      shared characters/map/camera, all sound channels),
//   2. scan data/save/ for save data (gates the "continue"/"extra" icons),
//   3. load the title sprite lists (TitleColList.lst) from data/sb00_00.pp,
//   4. load the scene_title.xx object and its scene_title.xa animation
//      from data/sb06_00.pp, start anim clip 1,
//   5. create the title icon sprites ("tudukikara"/"ex") and one random
//      background (back_00..back_03.bmp), all from data/sb06_00.pp,
//   6. start the title sounds: system bank, a random girl title call and
//      the looping title BGM,
//   7. reset input/cursor/game-info state for the scene,
//   8. park the camera on a static identity setup and apply it,
//   9. disable fog, run one 3D pass, restart the frame timing.
//
// Always returns 1, even when sub-steps fail (failures only pop an error).
// ----------------------------------------------------------------------------

namespace sbz {

  // --- Helper references (game code, called by address) ---------------------
  // Shared helpers come from struct.hpp (defined in script.cpp / pack.cpp /
  // logoscene.cpp): CString__SetStringOrByResID_402C50,
  // CString__SetStringOrByResourceID, CString__Destructor1,
  // DebugPrintSource_416940, ShowErrors_416810, CSB_Path__AppendFileNameFormat,
  // CSB_Path__AppendFormat2, SetFogEnable_6F32A0, SetupSceneFog_6F3330,
  // Do3D_6FA2A0, UpdateTimeDelta_709820, GetTimeComulative_709940,
  // UpdateFrameTiming_696220 and CSB_Sound__PlaySound_49FB50.

  // Unpacks a 0x00RRGGBB color into the background sprite's per-channel scale.
  void(__thiscall* CSB_BackgroundSprite__SetColorTint_483710)(CSB_BackgroundSprite* This, DWORD dwRGB) =
    reinterpret_cast<void(__thiscall*)(CSB_BackgroundSprite* This, DWORD dwRGB)>(0x483710);

  // Destroys the scene-shared game objects: the five girls + the male
  // (bFreeChars), the map (bFreeMap), and resets the camera (bResetCamera).
  char(__cdecl* DestroySharedObjects_496A30)(CSBZGlobal* pSBZGlobal, char bFreeChars, char bFreeMap, char bResetCamera) =
    reinterpret_cast<char(__cdecl*)(CSBZGlobal*, char, char, char)>(0x496A30);

  // Stops and clears whole sound categories; bit flags 1, 2, 4 (32 chan), 8 (14 chan).
  void(__thiscall* CSB_Sound__RemoveChannels_4A0900)(CSB_Sound* This, char nChannelBits) =
    reinterpret_cast<void(__thiscall*)(CSB_Sound* This, char nChannelBits)>(0x4A0900);

  // Scans data/save/ for save games; fills bSaveFlag_3C / bGirlFlag_3D.
  void(__thiscall* SBTitleScene__LoadSave_500E10)(SBTitleScene* This) =
    reinterpret_cast<void(__thiscall*)(SBTitleScene*)>(0x500E10);

  // Loads the .lst sprite lists (tex/sp/col) into a sprite controller.
  char(__thiscall* LoadLst_492060)(CSB_SpriteCtrl* This, CPackFormatSecret* pPackFmtSec, char nPackType,
    CString strTexList, CString strSpList, CString strColList, CString strPPFile, CString strNone) =
    reinterpret_cast<char(__thiscall*)(CSB_SpriteCtrl*, CPackFormatSecret*, char, CString, CString, CString, CString, CString)>(0x492060);

  // Loads a .xx scene object from a .pp archive into the render manager.
  CSceneObjectTemp*(__cdecl* LoadXX_70DDC0)(CSceneRenderMgr* pRenderMgr, CString* pStrPPFile, CPackFormatSecret* pPackFmtSec,
    char nPackType, CString* pStrXXFile, int a6, int a7) =
    reinterpret_cast<CSceneObjectTemp*(__cdecl*)(CSceneRenderMgr*, CString*, CPackFormatSecret*, char, CString*, int, int)>(0x70DDC0);

  // Attaches a .xa animation (from a .pp archive) to a scene object.
  int(__cdecl* ScnObjLoadXAFromPP_70E050)(CSceneObjectTemp* pScnObj, CString* pStrPPFile, CPackFormatSecret* pPackFmtSec,
    char nPackType, CString* pStrSubFile) =
    reinterpret_cast<int(__cdecl*)(CSceneObjectTemp*, CString*, CPackFormatSecret*, char, CString*)>(0x70E050);

  // Starts playing an anim clip on a scene object.
  void(__cdecl* PlayAnimClip_6E1ED0)(CSceneObjectTemp* pScnObj, int nClip, char bForce, char bTransition) =
    reinterpret_cast<void(__cdecl*)(CSceneObjectTemp*, int, char, char)>(0x6E1ED0);

  // Creates a named sprite (from a .pp archive) attached to a scene object.
  void*(__cdecl* CreateScnSprite_718A20)(CSceneRenderMgr* pRenderMgr, CSceneObjectTemp* pScnObj, const char* szName,
    const char* szPPFile, CPackFormatSecret* pPackFmtSec, char nPackType, CString strTgaFile, char a8, char a9, char a10) =
    reinterpret_cast<void*(__cdecl*)(CSceneRenderMgr*, CSceneObjectTemp*, const char*, const char*, CPackFormatSecret*, char, CString, char, char, char)>(0x718A20);

  // CString: construct empty / printf-format / get char* / destruct.
  void(__thiscall* CString__Init_4035F0)(CString* This) =
    reinterpret_cast<void(__thiscall*)(CString*)>(0x4035F0);
  void(__cdecl* CString__Format_42AB10)(CString* This, const char* Format, ...) =
    reinterpret_cast<void(__cdecl*)(CString*, const char*, ...)>(0x42AB10);
  const char*(__thiscall* CString__GetPtr_703B90)(CString* This) =
    reinterpret_cast<const char*(__thiscall*)(CString*)>(0x703B90);
  void(__thiscall* CString__Destructor0)(CString* This) =
    reinterpret_cast<void(__thiscall*)(CString*)>(0x403680);

  // Loads the system sound bank.
  int(__thiscall* CSB_Sound__LoadSystemSound_49E020)(CSB_Sound* This) =
    reinterpret_cast<int(__thiscall*)(CSB_Sound*)>(0x49E020);

  // Loads and immediately plays a girl voice file; returns < 0 on failure.
  // The last three args are always passed as 0 by the game.
  int(__thiscall* CSB_Sound__LoadSoundAndPlay_49E720)(CSB_Sound* This, int nGirlIndex, int a3, CString strFile, int a5, int a6, int a7) =
    reinterpret_cast<int(__thiscall*)(CSB_Sound*, int, int, CString, int, int, int)>(0x49E720);

  // Loads a .snd0 (ogg) BGM file; non-zero on success.
  char(__thiscall* CSB_Sound__LoadSoundSnd0_49DAD0)(CSB_Sound* This, CString strFile) =
    reinterpret_cast<char(__thiscall*)(CSB_Sound*, CString)>(0x49DAD0);

  // Clears the polled key states.
  void(__thiscall* CSB_Key__ClearKeyStates_500FC0)(CSB_Key* This) =
    reinterpret_cast<void(__thiscall*)(CSB_Key*)>(0x500FC0);

  // Selects the cursor sprite / moves the cursor (optionally synced to mouse).
  void(__thiscall* CSB_CursorCtrl__SetCursorID_4865A0)(CSB_CursorCtrl* This, int nCursorID) =
    reinterpret_cast<void(__thiscall*)(CSB_CursorCtrl*, int)>(0x4865A0);
  void(__thiscall* CSB_CursorCtrl__SetCursorPos_486460)(CSB_CursorCtrl* This, int nX, int nY, char bSyncMouse) =
    reinterpret_cast<void(__thiscall*)(CSB_CursorCtrl*, int, int, char)>(0x486460);

  // Sets GameInfo.bIsDance.
  void(__thiscall* CSB_GameInfo__SetDanceMode_4981D0)(CSB_GameInfo* This, char bIsDance) =
    reinterpret_cast<void(__thiscall*)(CSB_GameInfo*, char)>(0x4981D0);

  // Clears a SBSetting field and refreshes an attached effect.
  char(__thiscall* SBSetting_Reset_4830D0)(CSB_Setting* This) =
    reinterpret_cast<char(__thiscall*)(CSB_Setting*)>(0x4830D0);

  // Camera: view matrix accessor + global projection/view-projection setters.
  D3DMATRIX*(__thiscall* CSB_CameraBase__GetMat_418D00)(CSB_CameraBase* This) =
    reinterpret_cast<D3DMATRIX*(__thiscall*)(CSB_CameraBase*)>(0x418D00);
  void(__cdecl* SetProjectionMatrix_6E4B60)(float fFovy, float fZNear, float fZFar) =
    reinterpret_cast<void(__cdecl*)(float, float, float)>(0x6E4B60);
  void(__cdecl* SetViewProjectionMatrix_6E4960)(D3DMATRIX* pMat) =
    reinterpret_cast<void(__cdecl*)(D3DMATRIX*)>(0x6E4960);

  // CCameraCalc: constructor / destructor pair.
  void(__thiscall* CCameraCalc__ctor_4186E0)(CCameraCalc* This) =
    reinterpret_cast<void(__thiscall*)(CCameraCalc*)>(0x4186E0);
  void(__thiscall* CCameraCalc__dtor_418750)(CCameraCalc* This) =
    reinterpret_cast<void(__thiscall*)(CCameraCalc*)>(0x418750);

  // CSB_CameraNormal vtable slots dispatched by the original code:
  //   +0x50 copies a camera calc into the camera's working slot,
  //   +0x40 resets the key params and applies the working calc,
  //   +0x38 is the per-frame Update (evaluates the matrices once here).
  void(__thiscall* CCameraNormal__SetCameraCalc_485E60)(CSB_CameraNormal* This, CCameraCalc* pCameraCalc) =
    reinterpret_cast<void(__thiscall*)(CSB_CameraNormal*, CCameraCalc*)>(0x485E60);
  void(__thiscall* CCameraNormal__ApplyCalc_485CF0)(CSB_CameraNormal* This) =
    reinterpret_cast<void(__thiscall*)(CSB_CameraNormal*)>(0x485CF0);
  char(__thiscall* CSB_CameraNormal__Update_484070)(CSB_CameraNormal* This) =
    reinterpret_cast<char(__thiscall*)(CSB_CameraNormal*)>(0x484070);

  // MSVC RTTI helper + type descriptors, used to downcast the camera impl
  // (CCameraNormal -> CSB_CameraNormal) exactly like the original code.
  void*(__cdecl* RTDynamicCast_7C3F3C)(void* inptr, int VfDelta, void* SrcType, void* TargetType, int isReference) =
    reinterpret_cast<void*(__cdecl*)(void*, int, void*, void*, int)>(0x7C3F3C);
  void* g_pRTTI_CCameraNormal_867124 = reinterpret_cast<void*>(0x867124);
  void* g_pRTTI_CSB_CameraNormal_867140 = reinterpret_cast<void*>(0x867140);

  CString* (__thiscall* CString__Copy_415F80)(CString* This, CString* Src) =
    reinterpret_cast<CString* (__thiscall*)(CString* This, CString* Src)>(0x415F80);

  // The game's own CRT rand() (keeps the RNG stream the game seeds).
  int(__cdecl* Game_rand_7C488A)() =
    reinterpret_cast<int(__cdecl*)()>(0x7C488A);

  // --- Extracted function ----------------------------------------------------

  char __fastcall hook_SBTitleScene__Init_4FFA70(SBTitleScene* This, int edx)
  {
    ONCELOG("[sbz] SBTitleScene__Init_4FFA70\n");

    char szPPFile[260];    // active .pp archive path ("data/sbXX_00.pp")
    char szSubFile[260];   // active sub-file path inside the .pp (lst/xx/xa/tga/bmp)
    memset(szPPFile, 0, sizeof(szPPFile));
    memset(szSubFile, 0, sizeof(szSubFile));

    CPackFormatSecret* pPackFmtSec = &This->pGameCore2->PackFormatSecret;

    // 1. Reset leftovers from the previous scene: restore the background
    //    sprite tint, free the shared characters/map/camera state and stop
    //    every sound channel.
    if (This->pGameCore2->pBackgroundSprite)
      CSB_BackgroundSprite__SetColorTint_483710(This->pGameCore2->pBackgroundSprite, 0xFFFFFFFF);
    DestroySharedObjects_496A30(This->pGlobal, 1, 1, 1);
    CSB_Sound__RemoveChannels_4A0900(This->pSound, 0x0F);

    // 2. Scan data/save/ for save games; fills bSaveFlag_3C (any save found)
    //    and bGirlFlag_3D (a save contains girl data), which gate the
    //    "continue"/"extra" title icons below.
    SBTitleScene__LoadSave_500E10(This);

    // 3. Load the title sprite lists (TitleColList.lst) from data/sb00_00.pp
    //    into the scene sprite controller. The tex/sp list names are left
    //    empty, only the collision list is named.
    CSB_Path__AppendFileNameFormat(This->pPath, szPPFile, 0x104u, "data/sb00_00.pp");
    CSB_Path__AppendFormat2(This->pPath, szSubFile, 0x104u, "%s%s", "", "TitleColList.lst");
    {
      CString strNone, strPPFile, strColList, strSpList, strTexList;
      CString__SetStringOrByResourceID(&strNone, "");
      CString__SetStringOrByResourceID(&strPPFile, szPPFile);
      CString__SetStringOrByResourceID(&strColList, szSubFile);
      CString__SetStringOrByResourceID(&strSpList, "");
      CString__SetStringOrByResourceID(&strTexList, "");
      LoadLst_492060(&This->spriteCtrl_4, pPackFmtSec, pPackFmtSec->nPackType,
                     strTexList, strSpList, strColList, strPPFile, strNone);
    }

    // 4. Load the 3D title object (scene_title.xx) from data/sb06_00.pp.
    CSB_Path__AppendFileNameFormat(This->pPath, szPPFile, 0x104u, "data/sb06_00.pp");
    CSB_Path__AppendFormat2(This->pPath, szSubFile, 0x104u, "%s%s", "", "scene_title.xx");
    {
      CString strXXFile, strPPFile;
      CString__SetStringOrByResID_402C50(&strXXFile, szSubFile);
      CString__SetStringOrByResID_402C50(&strPPFile, szPPFile);
      This->pScnObj_38 = LoadXX_70DDC0(This->pSceneRenderMgr, &strPPFile, pPackFmtSec,
                                       pPackFmtSec->nPackType, &strXXFile, 0, 1);
      CString__Destructor1(&strPPFile);
      CString__Destructor1(&strXXFile);
    }

    if (This->pScnObj_38)
    {
      // 5. Attach the title animation (scene_title.xa) and start clip 1.
      //    szPPFile still holds "data/sb06_00.pp".
      CSB_Path__AppendFormat2(This->pPath, szSubFile, 0x104u, "%s%s", "", "scene_title.xa");
      int nAnimLoaded;
      {
        CString strXAFile, strPPFile;
        CString__SetStringOrByResID_402C50(&strXAFile, szSubFile);
        CString__SetStringOrByResID_402C50(&strPPFile, szPPFile);
        nAnimLoaded = ScnObjLoadXAFromPP_70E050(This->pScnObj_38, &strPPFile, pPackFmtSec,
                                                pPackFmtSec->nPackType, &strXAFile);
        CString__Destructor1(&strPPFile);
        CString__Destructor1(&strXAFile);
      }
      if (nAnimLoaded)
      {
        PlayAnimClip_6E1ED0(This->pScnObj_38, 1, 1, 0);
      }
      else
      {
        DebugPrintSource_416940(".\\!_SourceFiles\\sb\\scene\\sb_TitleScene.cpp", 177);
        ShowErrors_416810(0x1000003, "<シーン初期化>オブジェクトの読み込みに失敗", szPPFile, szSubFile); // "<scene init> Failed to load object"
      }

      // 6. Title icon + background sprites, all from data/sb06_00.pp.
      memset(szPPFile, 0, sizeof(szPPFile));
      memset(szSubFile, 0, sizeof(szSubFile));
      CSB_Path__AppendFileNameFormat(This->pPath, szPPFile, 0x104u, "data/sb06_00.pp");
      CSB_Path__AppendFormat2(This->pPath, szSubFile, 0x104u, "%s%s", "", "title_icon_00.tga");

      // "tudukikara" (continue) / "ex" (extra) icons, gated by the save flags.
      if (!This->bSaveFlag_3C)
      {
        CString strIconFile;
        CString__SetStringOrByResID_402C50(&strIconFile, szSubFile);
        CreateScnSprite_718A20(This->pSceneRenderMgr, This->pScnObj_38, "tudukikara.tga",
                               szPPFile, pPackFmtSec, pPackFmtSec->nPackType, strIconFile, 1, 1, 1);
      }
      if (!This->bGirlFlag_3D)
      {
        CString strIconFile;
        CString__SetStringOrByResID_402C50(&strIconFile, szSubFile);
        CreateScnSprite_718A20(This->pSceneRenderMgr, This->pScnObj_38, "ex.tga",
                               szPPFile, pPackFmtSec, pPackFmtSec->nPackType, strIconFile, 1, 1, 1);
      }

      // Random title background out of back_00.bmp..back_03.bmp.
      {
        CString strBackName, strBackFile;
        CString__Init_4035F0(&strBackName);
        CString__Format_42AB10(&strBackName, "back_%02d.bmp", Game_rand_7C488A() % 4);
        memset(szSubFile, 0, sizeof(szSubFile));
        CSB_Path__AppendFormat2(This->pPath, szSubFile, 0x104u, "%s%s", "",
                                CString__GetPtr_703B90(&strBackName));
        CString__SetStringOrByResID_402C50(&strBackFile, szSubFile);
        CreateScnSprite_718A20(This->pSceneRenderMgr, This->pScnObj_38, "back_00.bmp",
                               szPPFile, pPackFmtSec, pPackFmtSec->nPackType, strBackFile, 1, 1, 1);
        CString__Destructor0(&strBackName);
      }
    }

    // 7. Title sounds: the system bank, a random girl title call and the
    //    looping title BGM.
    if (This->pSound)
    {
      CSB_Sound__LoadSystemSound_49E020(This->pSound);

      const char* szGirlInitials[5] = { "a", "b", "c", "d", "e" };
      This->nGirlIndex_44 = Game_rand_7C488A() % 5;

      CString strVoiceFile;
      CString__Init_4035F0(&strVoiceFile);
      CString__Format_42AB10(&strVoiceFile, "vt_%s_00_00_00.wav", szGirlInitials[This->nGirlIndex_44]);

      CString strVoiceFileCopy;
      CString__Copy_415F80(&strVoiceFileCopy, &strVoiceFile);
      int nVoiceHandle = CSB_Sound__LoadSoundAndPlay_49E720(This->pSound, This->nGirlIndex_44, 0,
                                                            strVoiceFileCopy, 0, 0, 0);
      if (nVoiceHandle < 0)
        This->nGirlIndex_44 = -1;      // voice missing: disable the feature

      CString strBgmFile;
      CString__SetStringOrByResourceID(&strBgmFile, "bgm_01_00.ogg");
      if (CSB_Sound__LoadSoundSnd0_49DAD0(This->pSound, strBgmFile))
        CSB_Sound__PlaySound_49FB50(This->pSound, 0, 0, 1, 1);  // BGM category, looping

      CString__Destructor0(&strVoiceFile);
    }

    // 8. Reset per-scene input/UI state: keys, cursor to the upper-center of
    //    the screen, dance mode off, and the SBSetting effect state.
    if (This->pKey)
      CSB_Key__ClearKeyStates_500FC0(This->pKey);
    if (This->pCursorCtrl)
      CSB_CursorCtrl__SetCursorID_4865A0(This->pCursorCtrl, 0);
    if (This->pCursorCtrl)
      CSB_CursorCtrl__SetCursorPos_486460(This->pCursorCtrl,
                                          This->pGlobal->nWidth_158 >> 1,
                                          This->pGlobal->nHeight_15C / 3u, 1);
    CSB_GameInfo__SetDanceMode_4981D0(This->pGameInfo, 0);
    SBSetting_Reset_4830D0(This->pGameCore2->Setting_D528);

    // 9. Static camera: no rotation, pulled 1.5 units back, identity
    //    orientation, then apply it as the scene view/projection matrix.
    //    (The original downcasts the camera impl via __RTDynamicCast before
    //    dispatching vtable +0x50/+0x40/+0x38, which map to the three
    //    CSB_CameraNormal helpers below.)
    CSB_CameraNormal* pCamera = (CSB_CameraNormal*)RTDynamicCast_7C3F3C(
        This->pCameraBase->pSBCameraNormal_4, 0,
        g_pRTTI_CCameraNormal_867124, g_pRTTI_CSB_CameraNormal_867140, 0);
    {
      CCameraCalc cameraCalc;
      CCameraCalc__ctor_4186E0(&cameraCalc);
      cameraCalc.fPitch_4 = 0.0f;
      cameraCalc.fYaw_8 = 0.0f;
      cameraCalc.fRoll_C = 0.0f;
      cameraCalc.fEyePullbackZ_10 = 1.5f;
      cameraCalc.flt_14 = 0.5f;
      cameraCalc.fPosX_18 = 0.0f;
      cameraCalc.fPosY_1C = 0.0f;
      cameraCalc.fPosZ_20 = 0.0f;
      D3DMATRIX& mat = cameraCalc.mat4x4_24;
      memset(&mat, 0, sizeof(mat));
      mat._11 = mat._22 = mat._33 = mat._44 = 1.0f;  // identity orientation
      cameraCalc.pMatOverride_64 = nullptr;

      CCameraNormal__SetCameraCalc_485E60(pCamera, &cameraCalc);  // vtable+0x50
      SetProjectionMatrix_6E4B60(0.5f, 0.5f, 1000.0f);            // fovy, znear, zfar
      CCameraNormal__ApplyCalc_485CF0(pCamera);                   // vtable+0x40
      CSB_CameraNormal__Update_484070(pCamera);                   // vtable+0x38
      SetViewProjectionMatrix_6E4960(CSB_CameraBase__GetMat_418D00(This->pCameraBase));
      CCameraCalc__dtor_418750(&cameraCalc);
    }

    // 10. Frame setup shared with the logo scene: no fog, one 3D pass and
    //     a fresh frame-timing baseline.
    SetFogEnable_6F32A0(0);
    SetupSceneFog_6F3330(This->pSceneRenderMgr);
    Do3D_6FA2A0(This->pSceneRenderMgr, 0.0, 1, 0);
    UpdateTimeDelta_709820();
    UpdateFrameTiming_696220(0, 0, GetTimeComulative_709940());

    return 1;
  }

  void register_TitleScene() {
    util::Hook(0x4FFA70, hook_SBTitleScene__Init_4FFA70, "SBTitleScene__Init_4FFA70", 0);
  }
};
