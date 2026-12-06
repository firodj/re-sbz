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
// Extracted from: InitScene_4951A0 @ 0x4951A0
//
// The central scene-change dispatcher; every scene transition in the game
// funnels through here:
//   1. validate arguments,
//   2. run the target scene's Init to fill a CSceneCallbacks struct,
//   3. apply the scene-stack operation (push / push-with-state / pop),
//   4. optionally start a screen transition (fade pattern).
//
// Arguments:
//   nNextSceneID  target scene (ESBZScene)
//   nStackOp      0 = PushScene_643800, 1 = PushSceneWState_6431F0 (uses
//                 nSceneState), 2 = PopSceneMaybe_643520
//   nSceneState   state argument for the push-with-state path (1..3)
//   nTransition   fade pattern 0..16 (0 = no transition)
//   nFadeInMs     sprite-fade durations, only used by the fallback path of
//   nFadeOutMs    fade patterns 1..8
//
// Returns 0 when an argument is out of range or the scene ID is unknown
// (unless nStackOp == 2), otherwise 1 - even when the inner push/pop or
// transition helpers fail (their results are collected into nInited but
// never consumed).
// ----------------------------------------------------------------------------

namespace sbz {

  // --- Helper references (game code, called by address) ---------------------

  extern CSBZGlobal*(__cdecl* GetSBZGlobal_4052B0)(int nUnused) =
      reinterpret_cast<CSBZGlobal*(__cdecl*)(int)>(0x4052B0);

  char(__cdecl* InitScene_4951A0)(
    ESBZScene nNextSceneID,
    unsigned __int8 nStackOp,
    unsigned __int8 nSceneState,
    unsigned __int8 nTransition,
    int nFadeInMs,
    int nFadeOutMs)
    = reinterpret_cast<char(__cdecl*)(
      ESBZScene nNextSceneID,
      unsigned __int8 nStackOp,
      unsigned __int8 nSceneState,
      unsigned __int8 nTransition,
      int nFadeInMs,
      int nFadeOutMs)
  >(0x4951A0);

  // Stores nLoadSceneMode_88E4, read by SBLoadScene to pick the save/load UI
  // variant (LOAD0 -> 0, LOAD2 -> 1, LOAD1 -> 2).
  extern void(__thiscall* CSB_GameInfo__SetLoadSceneMode_4981B0)(CSB_GameInfo* pGameInfo, char nMode) =
      reinterpret_cast<void(__thiscall*)(CSB_GameInfo*, char)>(0x4981B0);

  // Sets SceneMgr.bQuitAfterFade_3D4; FadeScene_ApplyQueuedSceneOps (0x641E40)
  // reads the flag when the fade completes and sets bRequestQuit to quit the
  // game. Used by the CUSTOM_SCENE (exit-game) path of InitScene.
  extern char(__cdecl* RequestQuitAfterFade_6413D0)(CSBZGlobal* pSBZGlobal, char bQuitAfterFade) =
      reinterpret_cast<char(__cdecl*)(CSBZGlobal*, char)>(0x6413D0);

  // Per-scene Init: fills the CSceneCallbacks struct for the target scene.
  typedef int(__cdecl* SceneInitFn)(CSBZGlobal* pSBZGlobal, CSceneCallbacks* pOutScene);

  extern SceneInitFn SBLogoScene__InitCallbacks_5442A0     = reinterpret_cast<SceneInitFn>(0x5442A0);
  extern SceneInitFn SBTitleScene__InitCallbacks_4FF7D0    = reinterpret_cast<SceneInitFn>(0x4FF7D0);
  extern SceneInitFn SBMainMapScene__Init_501310           = reinterpret_cast<SceneInitFn>(0x501310);
  extern SceneInitFn SBRoomScene__Init_506AD0              = reinterpret_cast<SceneInitFn>(0x506AD0);
  extern SceneInitFn SBShopScene__Init_512B00              = reinterpret_cast<SceneInitFn>(0x512B00);
  extern SceneInitFn SBNightShopScene__Init_5083F0         = reinterpret_cast<SceneInitFn>(0x5083F0);
  extern SceneInitFn SBPresentScene__Init_54E670           = reinterpret_cast<SceneInitFn>(0x54E670);
  extern SceneInitFn SBCosChangeScene__Init_520FD0         = reinterpret_cast<SceneInitFn>(0x520FD0);
  extern SceneInitFn SBLoadScene__Init_531790              = reinterpret_cast<SceneInitFn>(0x531790);
  extern SceneInitFn SBOilCoatingScene__Init_54B570        = reinterpret_cast<SceneInitFn>(0x54B570);
  extern SceneInitFn SBHCheckScene__Init_54D2D0            = reinterpret_cast<SceneInitFn>(0x54D2D0);
  extern SceneInitFn SBHScene__Init_53EA40                 = reinterpret_cast<SceneInitFn>(0x53EA40);
  extern SceneInitFn SBDateScene__Init_533CB0              = reinterpret_cast<SceneInitFn>(0x533CB0);
  extern SceneInitFn SBPlayScene__Init_53A140              = reinterpret_cast<SceneInitFn>(0x53A140);
  extern SceneInitFn SBKissScene__Init_559E90              = reinterpret_cast<SceneInitFn>(0x559E90);
  extern SceneInitFn SBResultScene__Init_5408D0            = reinterpret_cast<SceneInitFn>(0x5408D0);
  extern SceneInitFn SBConfigScene__Init_52CDC0            = reinterpret_cast<SceneInitFn>(0x52CDC0);
  extern SceneInitFn SBLoadingScene__Init_548A40           = reinterpret_cast<SceneInitFn>(0x548A40);
  extern SceneInitFn SBScriptScene__InitCallbacks_54A4A0   = reinterpret_cast<SceneInitFn>(0x54A4A0);
  extern SceneInitFn SBExtraScene__Init_55DE20             = reinterpret_cast<SceneInitFn>(0x55DE20);
  extern SceneInitFn SBStatusScene__Init_56ADF0            = reinterpret_cast<SceneInitFn>(0x56ADF0);
  extern SceneInitFn SBEditBodyScene__Init_577120          = reinterpret_cast<SceneInitFn>(0x577120);
  extern SceneInitFn SBCheckScene__Init_57C8D0             = reinterpret_cast<SceneInitFn>(0x57C8D0);
  extern SceneInitFn SBEscapeScene__Init_530690            = reinterpret_cast<SceneInitFn>(0x530690);
  extern SceneInitFn SBSpecialScene__Init_57FF30           = reinterpret_cast<SceneInitFn>(0x57FF30);
  extern SceneInitFn SBSpTitleScene__Init_593330           = reinterpret_cast<SceneInitFn>(0x593330);
  extern SceneInitFn SBSpChaSelScene__Init_57E4F0          = reinterpret_cast<SceneInitFn>(0x57E4F0);
  extern SceneInitFn SBSpMapSelScene__Init_5914F0          = reinterpret_cast<SceneInitFn>(0x5914F0);
  extern SceneInitFn CSBSPEmergency__Init_590BB0           = reinterpret_cast<SceneInitFn>(0x590BB0);
  extern SceneInitFn CSB_ColTestScene__Init_544E50         = reinterpret_cast<SceneInitFn>(0x544E50);
  extern SceneInitFn CSB_DateTestScene__Init_549540        = reinterpret_cast<SceneInitFn>(0x549540);
  extern SceneInitFn CTCTestParent__Init_419010            = reinterpret_cast<SceneInitFn>(0x419010);
  extern SceneInitFn CTCTestPlayScene__Init_41B8D0         = reinterpret_cast<SceneInitFn>(0x41B8D0);
  extern SceneInitFn CTCTestTTY__Init_41CFD0               = reinterpret_cast<SceneInitFn>(0x41CFD0);
  extern SceneInitFn SBToolScene__Init_57DCF0              = reinterpret_cast<SceneInitFn>(0x57DCF0);
  extern SceneInitFn CIS_TestScene__Init_61DD70            = reinterpret_cast<SceneInitFn>(0x61DD70);

  // Scene stack operations.
  extern int(__cdecl* PushScene_643800)(CSBZGlobal* pSBZGlobal, bool bFade, CSceneCallbacks* pOutScene) =
      reinterpret_cast<int(__cdecl*)(CSBZGlobal*, bool, CSceneCallbacks*)>(0x643800);
  extern int(__cdecl* PushSceneWState_6431F0)(CSBZGlobal* pSBZGlobal, bool bFade, CSceneCallbacks* pOutScene, int nSceneState) =
      reinterpret_cast<int(__cdecl*)(CSBZGlobal*, bool, CSceneCallbacks*, int)>(0x6431F0);
  extern int(__cdecl* PopSceneMaybe_643520)(CSBZGlobal* pSBZGlobal, bool bFade) =
      reinterpret_cast<int(__cdecl*)(CSBZGlobal*, bool)>(0x643520);

  // Screen transitions. TryPushSceneWithFade is the fast path; when it
  // reports it cannot run, patterns 1..8 retry with a sprite-based fade.
  extern bool(__cdecl* TryPushSceneWithFade_495E90)(CSBZGlobal* pSBZGlobal, int nFadePhase, int nUnused, int nClipA, int nClipB) =
      reinterpret_cast<bool(__cdecl*)(CSBZGlobal*, int, int, int, int)>(0x495E90);
  extern int(__cdecl* PushSceneWithSpriteFade_6418D0)(CSBZGlobal* pSBZGlobal, int nFadePhase, int nUnused, int nFadeInMs, int nFadeOutMs) =
      reinterpret_cast<int(__cdecl*)(CSBZGlobal*, int, int, int, int)>(0x6418D0);

  // --- Extracted function ----------------------------------------------------

  // Fade pattern table, index = nTransition - 1.
  //   nPhase  fade phase passed to the fade helpers
  //   nClipA/B  clip region ids (source/target screen areas)
  //   bSpriteFallback  whether PushSceneWithSpriteFade is tried when the
  //                    fast path fails (patterns 1..8 only)
  struct FadePattern
  {
    unsigned __int8 nPhase;
    unsigned __int8 nClipA;
    unsigned __int8 nClipB;
    bool bSpriteFallback;
  };

  static const FadePattern s_fadePatterns[16] = {
    { 3,  1,  3, true  }, // 1
    { 3,  5,  7, true  }, // 2
    { 1,  1,  3, true  }, // 3
    { 1,  5,  7, true  }, // 4
    { 3,  5,  3, true  }, // 5
    { 3,  1,  7, true  }, // 6
    { 2,  1,  3, true  }, // 7
    { 2,  5,  7, true  }, // 8
    { 3,  9,  11, false }, // 9
    { 3,  13, 15, false }, // 10
    { 1,  9,  11, false }, // 11
    { 1,  13, 15, false }, // 12
    { 3,  13, 11, false }, // 13
    { 3,  9,  15, false }, // 14
    { 2,  9,  11, false }, // 15
    { 2,  13, 15, false }, // 16
  };

  char __cdecl hook_InitScene_4951A0(
      ESBZScene nNextSceneID,
      unsigned __int8 nStackOp,
      unsigned __int8 nSceneState,
      unsigned __int8 nTransition,
      int nFadeInMs,
      int nFadeOutMs)
  {
    // 1. Validate arguments.
    if (nStackOp > 2)
      return 0;
    if (nSceneState == 0 || nSceneState > 3)
      return 0;
    if (nTransition > 0x10)
      return 0;

    CSBZGlobal* pSBZGlobal = GetSBZGlobal_4052B0(0);
    CSceneCallbacks outScene = { 0 }; // filled by the scene Init below
    int nInited = 0;                  // collected results, never consumed by the game

    // 2. Run the scene-specific Init so the stack push gets fresh callbacks.
    switch (nNextSceneID)
    {
      case LOGO_SCENE:             nInited = SBLogoScene__InitCallbacks_5442A0(pSBZGlobal, &outScene); break;
      case TITLE_SCENE:            nInited = SBTitleScene__InitCallbacks_4FF7D0(pSBZGlobal, &outScene); break;
      case MAP_SCENE:              nInited = SBMainMapScene__Init_501310(pSBZGlobal, &outScene); break;
      case ROOM_SCENE:             nInited = SBRoomScene__Init_506AD0(pSBZGlobal, &outScene); break;
      case SHOP_SCENE:             nInited = SBShopScene__Init_512B00(pSBZGlobal, &outScene); break;
      case NIGHTSHOP_SCENE:        nInited = SBNightShopScene__Init_5083F0(pSBZGlobal, &outScene); break;
      case PRESENT_SCENE:          nInited = SBPresentScene__Init_54E670(pSBZGlobal, &outScene); break;
      case COSTUME_SCENE:          nInited = SBCosChangeScene__Init_520FD0(pSBZGlobal, &outScene); break;

      // The three LOAD scenes share SBLoadScene::Init; GameInfo is primed
      // first so it picks the matching save/load UI variant.
      case LOAD0_SCENE:
        CSB_GameInfo__SetLoadSceneMode_4981B0(pSBZGlobal->gameData_CFB4.gameCore_CFB4.GameInfo_D534, 0);
        nInited = SBLoadScene__Init_531790(pSBZGlobal, &outScene);
        break;
      case LOAD2_SCENE:
        CSB_GameInfo__SetLoadSceneMode_4981B0(pSBZGlobal->gameData_CFB4.gameCore_CFB4.GameInfo_D534, 1);
        nInited = SBLoadScene__Init_531790(pSBZGlobal, &outScene);
        break;
      case LOAD1_SCENE:
        CSB_GameInfo__SetLoadSceneMode_4981B0(pSBZGlobal->gameData_CFB4.gameCore_CFB4.GameInfo_D534, 2);
        nInited = SBLoadScene__Init_531790(pSBZGlobal, &outScene);
        break;

      case OILCOATING_SCENE:       nInited = SBOilCoatingScene__Init_54B570(pSBZGlobal, &outScene); break;
      case HCHECK_SCENE:           nInited = SBHCheckScene__Init_54D2D0(pSBZGlobal, &outScene); break;
      case H_SCENE:                nInited = SBHScene__Init_53EA40(pSBZGlobal, &outScene); break;
      case DATE_SCENE:             nInited = SBDateScene__Init_533CB0(pSBZGlobal, &outScene); break;
      case PLAY_SCENE:             nInited = SBPlayScene__Init_53A140(pSBZGlobal, &outScene); break;
      case KISS_SCENE:             nInited = SBKissScene__Init_559E90(pSBZGlobal, &outScene); break;
      case RESULT_SCENE:           nInited = SBResultScene__Init_5408D0(pSBZGlobal, &outScene); break;
      case CONFIG_SCENE:           nInited = SBConfigScene__Init_52CDC0(pSBZGlobal, &outScene); break;
      case LOADING_SCENE:          nInited = SBLoadingScene__Init_548A40(pSBZGlobal, &outScene); break;
      case DIALOG_SCENE:           nInited = SBScriptScene__InitCallbacks_54A4A0(pSBZGlobal, &outScene); break;
      case EXTRA_SCENE:            nInited = SBExtraScene__Init_55DE20(pSBZGlobal, &outScene); break;
      case STATUS_SCENE:           nInited = SBStatusScene__Init_56ADF0(pSBZGlobal, &outScene); break;
      case EDIT_BODY_SCENE:        nInited = SBEditBodyScene__Init_577120(pSBZGlobal, &outScene); break;
      case CHECK_SCENE:            nInited = SBCheckScene__Init_57C8D0(pSBZGlobal, &outScene); break;
      case ESCAPE_SCENE:           nInited = SBEscapeScene__Init_530690(pSBZGlobal, &outScene); break;
      case SPECIAL_SCENE:          nInited = SBSpecialScene__Init_57FF30(pSBZGlobal, &outScene); break;
      case SP_TITLE_SCENE:         nInited = SBSpTitleScene__Init_593330(pSBZGlobal, &outScene); break;
      case SP_CHA_SEL_SCENE:       nInited = SBSpChaSelScene__Init_57E4F0(pSBZGlobal, &outScene); break;
      case SP_MAP_SEL_SCENE:       nInited = SBSpMapSelScene__Init_5914F0(pSBZGlobal, &outScene); break;
      case SP_EMERGENCY_SCENE:     nInited = CSBSPEmergency__Init_590BB0(pSBZGlobal, &outScene); break;
      case COL_TEST_SCENE:         nInited = CSB_ColTestScene__Init_544E50(pSBZGlobal, &outScene); break;
      case DATE_TEST_SCENE:        nInited = CSB_DateTestScene__Init_549540(pSBZGlobal, &outScene); break;
      case TEST_PARENT_SCENE:      nInited = CTCTestParent__Init_419010(pSBZGlobal, &outScene); break;
      case TEST_PLAY_SCENE:        nInited = CTCTestPlayScene__Init_41B8D0(pSBZGlobal, &outScene); break;
      case TEST_TTY_SCENE:         nInited = CTCTestTTY__Init_41CFD0(pSBZGlobal, &outScene); break;
      case TOOL_SCENE:             nInited = SBToolScene__Init_57DCF0(pSBZGlobal, &outScene); break;

      case TEST_SCENE:             nInited = CIS_TestScene__Init_61DD70(pSBZGlobal, &outScene); break;

      // CUSTOM_SCENE is the exit-game pseudo-scene: request a quit once the
      // fade completes, skip Init callbacks and the stack operation - only
      // the fade below runs.
      case CUSTOM_SCENE:
        RequestQuitAfterFade_6413D0(pSBZGlobal, 1);
        break;

      default:
        // Unknown scene ID: still allowed for a pure pop, since the pop
        // path never touches outScene.
        if (nStackOp != 2)
          return 0;
        break;
    }

    // 3. Apply the scene-stack operation. LOGO_SCENE never fades (it is the
    // very first scene), and CUSTOM_SCENE skips the stack entirely.
    bool bFade = (nTransition != 0);
    if (nNextSceneID == LOGO_SCENE)
      bFade = false;

    if (nNextSceneID != CUSTOM_SCENE)
    {
      switch (nStackOp)
      {
        case 0:  nInited = PushScene_643800(pSBZGlobal, bFade, &outScene); break;
        case 1:  nInited = PushSceneWState_6431F0(pSBZGlobal, bFade, &outScene, nSceneState); break;
        case 2:  nInited = PopSceneMaybe_643520(pSBZGlobal, bFade); break;
      }
    }

    // 4. Start the screen transition.
    // CUSTOM_SCENE only supports two fade looks: any odd pattern (including
    // none, i.e. 0) collapses to pattern 7, any even pattern to pattern 8 -
    // so a custom-scene change always fades.
    if (nNextSceneID == CUSTOM_SCENE)
      nTransition = (nTransition == 0 || (nTransition & 1)) ? 7 : 8;

    if (nTransition == 0)
      return 1; // no transition requested

    const FadePattern& fade = s_fadePatterns[nTransition - 1];
    if (!TryPushSceneWithFade_495E90(pSBZGlobal, fade.nPhase, 0, fade.nClipA, fade.nClipB) && fade.bSpriteFallback)
    {
      // Fast path unavailable: fall back to a sprite-based fade with the
      // caller-provided durations (patterns 1..8 only).
      nInited = PushSceneWithSpriteFade_6418D0(pSBZGlobal, fade.nPhase, 0, nFadeInMs, nFadeOutMs);
    }

    (void)nInited; // collected for debugging; the game ignores these results
    return 1;
  }

  void register_Scene()
  {
    util::Hook(0x4951A0, hook_InitScene_4951A0, "hook_InitScene_4951A0", nullptr);
  }
}
