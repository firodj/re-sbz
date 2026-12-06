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

  void register_LogoScene() {
    util::Hook(0x5448F0, hook_SBLogoScene__DoMainScene_5448F0, "SBLogoScene__DoMainScene_5448F0", 0);
    util::Hook(0x544B10, hook_SBLogoScene__DoChildUIRender_544B10, "SBLogoScene__DoChildUIRender_544B10", 0);

    
  }
};