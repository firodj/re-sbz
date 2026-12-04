// GAME: [011019][TEATIME] âÿÇÃîﬂñ¬Å@Å`âÛÇÍÇΩè…éqÇÃêSÅ`
#include "../core/dx7.hpp"
#include "console.hpp"
#include "../core/shared.hpp"
#include "../core/hnh_hook.hpp"

// === FUNCTIONS ===

void (__cdecl*DSBufferPlay)(LPDIRECTSOUNDBUFFER pDSBuf, int dwPlayFlags) =
  reinterpret_cast<void(__cdecl*)(LPDIRECTSOUNDBUFFER, int)>(0x423BAF);
BOOL (__cdecl*DoPeekMessages)(void) = reinterpret_cast<BOOL(__cdecl*)()>(0x481550);
void (__cdecl*GetMouseBtn_45A41B)(LPWORD pBtnMouse) =
  reinterpret_cast<void(__cdecl*)(LPWORD)>(0x45A41B);
void (__cdecl*GetMouseXY_45A4D8)(DWORD *pXmouse, DWORD *pYmouse) =
  reinterpret_cast<void(__cdecl*)(DWORD *, DWORD *)>(0x45A4D8);
LPDIRECTDRAWSURFACE7(__cdecl*LoadBmpScaled_4203B3)(LPCSTR lpFileName, DWORD xRight, DWORD yBottom) =
  reinterpret_cast<LPDIRECTDRAWSURFACE7(__cdecl*)(LPCSTR, DWORD, DWORD)>(0x4203B3);
void (__cdecl*FlushD3DAndTouchSurface)(LPDIRECTDRAWSURFACE7 pSurface) =
  reinterpret_cast<void(__cdecl*)(LPDIRECTDRAWSURFACE7)>(0x43BF6F);
void(__cdecl*CHanaSpriteT3F6__SetPos_414A5D)(CHanaSpriteT3F6_S1FC *pSprite, float fX, float fY) =
  reinterpret_cast<void(__cdecl*)(CHanaSpriteT3F6_S1FC *, float, float)>(0x414A5D);
void (__cdecl*DrawSprite2D)(CHanaSpriteT3F6_S1FC *pSprite) =
  reinterpret_cast<void(__cdecl*)(CHanaSpriteT3F6_S1FC *)>(0x414191);
void  (__cdecl*LoadBmpWithMask_413A5E)(CHanaSpriteT3F6_S1FC **ppOut, LPCSTR szBmpName, LPCSTR szMaskName) =
  reinterpret_cast<void(__cdecl*)(CHanaSpriteT3F6_S1FC **, LPCSTR, LPCSTR)>(0x413A5E);
void(__cdecl* GetSurfaceWH)(LPDIRECTDRAWSURFACE7 pSurface, LPDWORD pWidth, LPDWORD pHeight) =
  reinterpret_cast<void(__cdecl *)(LPDIRECTDRAWSURFACE7 pSurface, LPDWORD pWidth, LPDWORD pHeight)>(0x419A1A);
LPDIRECTDRAWSURFACE7(__cdecl*CreateTextureFromSurfaceWithAlphaMask)(
  LPDIRECTDRAWSURFACE7 surface,
  LPDIRECTDRAWSURFACE7 maskSurface)
  = reinterpret_cast<LPDIRECTDRAWSURFACE7(__cdecl*)(
    LPDIRECTDRAWSURFACE7 surface,
    LPDIRECTDRAWSURFACE7 maskSurface)>(0x43EA05);
void (__cdecl*BltSurface)(LPDIRECTDRAWSURFACE7 pSurface, int left, int top, int right, int bottom, int fillColor) =
  reinterpret_cast<void(__cdecl*)(LPDIRECTDRAWSURFACE7, int, int, int, int, int)>(0x419D89);
LPDIRECTDRAWSURFACE7(__cdecl*CreateSurfaceWH)(DWORD width, DWORD height) =
  reinterpret_cast<LPDIRECTDRAWSURFACE7(__cdecl*)(DWORD width, DWORD height)>(0x418905);
void(__cdecl*RecoverLostDevice)(void) = reinterpret_cast<void(__cdecl*)(void)>(0x40BE03);
void (__cdecl*PresentFrame)(void) = reinterpret_cast<void(__cdecl*)()>(0x40BF01);
void(__cdecl*DrawSpriteAtRect)(CHanaSpriteT3F6_S1FC* pSprite, D2D_RECT_F* rc) =
  reinterpret_cast<void(__cdecl*)(CHanaSpriteT3F6_S1FC *pSprite, D2D_RECT_F *rc)>(0x4147ED);

void(__cdecl*HanaVert_DrawBatch)(BOOL bDraw)
= reinterpret_cast<void(__cdecl*)(int)>(0x40CEEC);
void (__cdecl*MainMenu_47DF0D)(void)
= reinterpret_cast<void(__cdecl*)()>(0x47DF0D);
int  (__cdecl*InGameMenu_4799E2)(void)
= reinterpret_cast<int(__cdecl*)()>(0x4799E2);

// === GLOBALS VARIABLES ===

static DWORD s_dwDSStatus_5185C8;

#ifdef _USRDLL
// persistent scene-flags copy @0x530238 (IDA g_sceneFlag CSceneFlag_28;
// written by ParseExecStr HITEMGET, memcpy'd into sceneState by MainMenu)
DWORD &g_dwDSStatus_5185C8    = *(DWORD*)0x5185C8;         // WRITABLE
#else
DWORD& g_dwDSStatus_5185C8 = s_dwDSStatus_5185C8;

#endif

// clamp g_fVolumeDbTable[g_nVolumeLevel_530266] - 1000 to [-10000, 0] dB
static void ApplyMenuBgmVolume(LPDIRECTSOUNDBUFFER pBgmBuffer)
{
    int nVol = (int)(g_fVolumeDbTable[g_sysDataSave_530170.g_nVolumeLevel_530266] - 1000.0f);
    if (nVol < -10000)
        nVol = -10000;
    else if (nVol > 0)
        nVol = 0;
    pBgmBuffer->SetVolume(nVol);
}

// === FUNCTIONS ===
void __cdecl hook_MainMenu_47DF0D(void)
{
    CHAR szFileName[256];                  // [esp+4h] [ebp-11Ch]
    CHanaSpriteT3F6_S1FC *pMouseSprite;    // [esp+114h] [ebp-Ch]
    LPDIRECTSOUNDBUFFER pBgmBuffer;        // [esp+108h] [ebp-18h]
    int nMenuState, xMouse, yMouse;        // [ebp-120h] / [ebp-8h] / [ebp-10h]
    WORD nMouseBtn;                        // [esp+11Ch] [ebp-4h]

    ONCELOG("[HNH:SUB] MainMenu_47DF0D\n");

    nMenuState = -3;                       // entry state: character select
    pMouseSprite = NULL;
    pBgmBuffer = NULL;

    wsprintfA(szFileName, "mouse.bmp");
    CHanaObj__GetRealPath_486D9A(szFileName, 1003);         // 1003 = SPR dir
    LoadBmpWithMask_413A5E(&pMouseSprite, szFileName, szFileName);

    wsprintfA(szFileName, "s004.wav");
    CHanaObj__GetRealPath_486D9A(szFileName, 1006);         // 1006 = WAV dir
    pBgmBuffer = LoadWav_422E7B(szFileName);
    if (pBgmBuffer)
    {
        ApplyMenuBgmVolume(pBgmBuffer);
        DSBufferPlay(pBgmBuffer, 1);                         // loop BGM
    }

    // carry the persistent scene flags into the scene state block
    memcpy(g_sceneState_52F7E0.girlsStateBits_98, g_sysDataSave_530170.g_girlStateBits, sizeof(g_sceneState_52F7E0.girlsStateBits_98));

    // dispatch until a sub-menu answers with a non-negative state; the mouse
    // is pumped each round (the previous-button read in the original is dead)
    for (;;)
    {
        DoPeekMessages();
        GetMouseBtn_45A41B(&nMouseBtn);
        GetMouseXY_45A4D8((DWORD *)&xMouse, (DWORD *)&yMouse);

        if (nMenuState == -1)
            nMenuState = MenuMusicSelect(&pBgmBuffer, pMouseSprite);
        else if (nMenuState == -2)
            nMenuState = MenuGallery(&pBgmBuffer, pMouseSprite);
        else if (nMenuState == -3)
            nMenuState = MenuCharSelect(&pBgmBuffer, pMouseSprite);
        else
            break;
    }

    if (pMouseSprite)
    {
        CHanaObj__Free_40C1E4((CHanaBase_S130*)pMouseSprite);
        pMouseSprite = NULL;
    }
    if (pBgmBuffer)
    {
        pBgmBuffer->Stop();
        if (pBgmBuffer)                                     // original re-tests
        {
            pBgmBuffer->Stop();
            pBgmBuffer->Release();
            pBgmBuffer = NULL;
        }
    }
    g_sceneState_52F7E0.bActiveSceneStep = 0;
    memset(g_sceneState_52F7E0.girlsStateBits_98, 0, sizeof(g_sceneState_52F7E0.girlsStateBits_98));
    if (nMenuState < 0)                                     // exited via sub-menu
        PlayScreenFade(0, 0, g_pPrimaryBuffer_4D6C88, 25.0f, 0);
}


// InGameMenu_4799E2 / MainMenu_47DF0D -- the two menu shells around the scene
// chapters (both called only from GameMainLoop_47F013).
//
// InGameMenu is the four-option title menu over Title.bmp/TitleBt.bmp:
//   0 Start from Beginning -> scene step := 1, returns 0
//   1 Continue             -> SystemMenu_4655AB (load/config); -1 or 2 there
//                             returns 0 here, other values fall back to idle
//   2 Bonus (locked while g_sceneProgressFlag_530269 == 0) -> returns 999, which
//                             GameMainLoop maps to MainMenu + op.avi replay
//   3 End                  -> returns 1 = quit
// It keeps rendering while its BGM (s001.wav) plays; when the BGM stops it
// exits with -1 (GameMainLoop then replays op.avi). Option rows are hit-tested
// from the mouse; row 2 unlocks after the backdrop/ending was seen.
//
// MainMenu is the 3-state extra menu entered via option 2 (mouse.bmp cursor +
// s004.wav BGM): -3 character select -> -2 gallery -> -1 music/sound options;
// any state >= 0 exits back to InGameMenu.
//
// Menu BGM volume = g_fVolumeDbTable[g_nVolumeLevel_530266] - 1000, clamped
// to [-10000, 0] dB (note: unlike the UI effects, these buffers CAN be
// volume-controlled -- LoadWav_422E7B creates them without DSBCAPS_CTRLVOLUME,
// so the clamp silently fails too; kept faithful).

int __cdecl hook_InGameMenu_4799E2(void)
{
    CHAR szFileName[256];                  // [esp+D0h] [ebp-174h]
    LPDIRECTDRAWSURFACE7 pTitleSurface;    // [esp+C8h] [ebp-17Ch]
    LPDIRECTDRAWSURFACE7 pButtonStrip;     // [esp+CCh] [ebp-178h]
    CHanaSpriteT3F6_S1FC *pMouseSprite;    // [esp+234h] [ebp-10h]
    LPDIRECTSOUNDBUFFER pBgmBuffer;        // [esp+1D4h] [ebp-70h]
    RECT arrHoverRects[5];                 // [esp+1E4h] [ebp-60h] TitleBt frames
    CSceneState sceneScratch;              // [esp-ECh] [ebp-330h] SystemMenu copy
    DWORD dwAntiAliasSaved, dwAntiAliasCur;
    int nMenuSelected, i;
    int mouseX, mouseY;
    WORD nMouseBtn = 0, nPrevMouseBtn;

    ONCELOG("[HNH:SUB] InGameMenu_4799E2\n");

    nMenuSelected = 0;
    pMouseSprite = NULL;
    pBgmBuffer = NULL;

    // hover-highlight source rects into the TitleBt button strip (frame 4 = 0)
    arrHoverRects[0] = { 0, 0,                                      (int)ConvertFrom640AsFloat(200.0f) - 1,  ConvertFrom1024AsInt(42)  };
    arrHoverRects[1] = { 0, (int)ConvertFrom640AsFloat(26.25f) + 1, (int)ConvertFrom640AsFloat(200.0f) - 1,  ConvertFrom1024AsInt(85)  };
    arrHoverRects[2] = { 0, (int)ConvertFrom640AsFloat(52.5f) + 1,  (int)ConvertFrom640AsFloat(200.0f) - 1,  ConvertFrom1024AsInt(127) };
    arrHoverRects[3] = { 0, (int)ConvertFrom640AsFloat(78.75f) + 1, (int)ConvertFrom640AsFloat(200.0f) - 1,  ConvertFrom1024AsInt(168) };
    arrHoverRects[4] = { 0, 0, 0, 0 };

    // background + button strip, both scaled to the current mode
    wsprintfA(szFileName, "Title.bmp");                     // aTitleBmp @0x4C6CA4
    CHanaObj__GetRealPath_486D9A(szFileName, 1007);         // 1007 = GRP dir
    pTitleSurface = LoadBmpScaled_4203B3(szFileName, ConvertFrom640AsInt(640), ConvertFrom640AsInt(480));
    wsprintfA(szFileName, "TitleBt.bmp");                   // aTitlebtBmp @0x4C6CB0
    CHanaObj__GetRealPath_486D9A(szFileName, 1007);
    pButtonStrip = LoadBmpScaled_4203B3(szFileName, (int)ConvertFrom640AsFloat(200.0f), (int)ConvertFrom640AsFloat(105.0f));
    DebugLog("[HNH:InGameMenu] loaded Title.bmp\n");
    // fresh game: splash the lower-right area of the title art
    if (!g_sysDataSave_530170.g_sceneProgressFlag_530269 && pTitleSurface)
        BltSurface(pTitleSurface, ConvertFrom1024AsInt(600), ConvertFrom1024AsInt(470),
                   ConvertFrom1024AsInt(960), ConvertFrom1024AsInt(525), 0);

    // mouse cursor
    wsprintfA(szFileName, "mouse.bmp");                     // aMouseBmp_2 @0x4C6CBC
    CHanaObj__GetRealPath_486D9A(szFileName, 1003);         // 1003 = SPR dir
    DebugLog("[HNH:InGameMenu] LoadBmpWithMask_413A5E %s\n", szFileName);
    LoadBmpWithMask_413A5E(&pMouseSprite, szFileName, szFileName);
    DebugLog("[HNH:InGameMenu] loaded mouse.bmp\n");

    // title bgm
    wsprintfA(szFileName, "s001.wav");                      // aS001Wav @0x4C6CC8
    CHanaObj__GetRealPath_486D9A(szFileName, 1006);         // 1006 = WAV dir
    pBgmBuffer = LoadWav_422E7B(szFileName);
    DebugLog("[HNH:InGameMenu] loaded s001.wav\n");

    if (pBgmBuffer)
    {
        ApplyMenuBgmVolume(pBgmBuffer);
        DSBufferPlay(pBgmBuffer, 0);
    }

    g_sceneState_52F7E0.bActiveSceneStep = 0;
    PlayScreenFade(1, 0xFF000000, pTitleSurface, 50.0f, 0); // fade in
    RestartInputThread(2);
    g_pD3DDevice_4D6C78->GetRenderState(D3DRENDERSTATE_ANTIALIAS, &dwAntiAliasSaved);
    g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ANTIALIAS, 0);

    DebugLog("[HNH:InGameMenu] start title menu loop\n");
    for (;;)                                 // title menu loop
    {
        DoPeekMessages();
        nPrevMouseBtn = nMouseBtn;
        GetMouseBtn_45A41B(&nMouseBtn);
        GetMouseXY_45A4D8((DWORD *)&mouseX, (DWORD *)&mouseY);

        // hit-test the 4 option rows (x 381.25..581.25, row i y 60i+360..60i+402,
        // design space scaled by 0.625 then converted); row 2 stays locked
        // until the backdrop/ending was seen
        nMenuSelected = -1;
        for (i = 0; i < 4; ++i)
        {
            if ((int)ConvertFrom640AsFloat((60 * i + 360) * 0.625f) < mouseY
                && mouseY < (int)ConvertFrom640AsFloat((60 * i + 402) * 0.625f)
                && (int)ConvertFrom640AsFloat(381.25f) < mouseX
                && mouseX < (int)ConvertFrom640AsFloat(581.25f))
            {
                if (i != 2 || g_sysDataSave_530170.g_sceneProgressFlag_530269)
                    nMenuSelected = i;
                break;
            }
        }

        if (nMenuSelected != -1 && nMouseBtn != nPrevMouseBtn && nMouseBtn == 1)
        {
            // click accepted: play the "On" UI effect (arrUIEffect[2] = 0x52F170)
            if (g_arrUIEffectDSBuffer_52F168[2])
                DSBufferPlay(g_arrUIEffectDSBuffer_52F168[2], 0);

            if (nMenuSelected == 0)                         // Start from Beginning
            {
                g_sceneState_52F7E0.bActiveSceneStep = 1;
                PlayScreenFade(0, 0xFFFFFFFF, pTitleSurface, 25.0f, 0);
                break;
            }
            if (nMenuSelected == 1)                         // Continue (load/config)
            {
                RestartInputThread(0);
                memcpy(&sceneScratch, &g_sceneState_52F7E0, sizeof(sceneScratch));
                nMenuSelected = SystemMenu_4655AB(pBgmBuffer, -1000, 1,
                                                  g_sceneState_52F7E0.protCurrentHP_C0,
                                                  g_sceneState_52F7E0.protMaximumHP_C4,
                                                  sceneScratch);
                g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ANTIALIAS, 0);
                RestartInputThread(2);
                if (nMenuSelected == -1 || nMenuSelected == 2)
                {
                    nMenuSelected = 0;
                    break;
                }
            }
            if (nMenuSelected == 2)                         // -> Bonus / MainMenu (999)
            {
                nMenuSelected = 999;
                PlayScreenFade(0, 0xFFFFFFFF, pTitleSurface, 25.0f, 0);
                break;
            }
            if (nMenuSelected == 3)                         // End -> quit (1)
            {
                nMenuSelected = 1;
                PlayScreenFade(0, 0xFFFFFFFF, pTitleSurface, 25.0f, 0);
                break;
            }
        }

        // idle: keep rendering only while the BGM plays; when it stops the
        // menu auto-exits with -1 (GameMainLoop replays op.avi)
        if (pBgmBuffer && (pBgmBuffer->GetStatus(&g_dwDSStatus_5185C8) != 0
                           || !(g_dwDSStatus_5185C8 & DSBSTATUS_PLAYING)))
        {
            nMenuSelected = -1;
            break;
        }

        if (pTitleSurface)
        {
            g_pD3DDevice_4D6C78->GetRenderState(D3DRENDERSTATE_ANTIALIAS, &dwAntiAliasCur);
            g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ANTIALIAS, 0);
            FlushD3DAndTouchSurface(g_pBackBuffer_4D6C90);
            g_pBackBuffer_4D6C90->Blt(NULL, pTitleSurface, NULL, DDBLT_WAIT, NULL);
            if (pButtonStrip && nMenuSelected >= 0)        // hover highlight
                g_pBackBuffer_4D6C90->BltFast((int)ConvertFrom640AsFloat(381.25f),
                                              (int)ConvertFrom640AsFloat((60 * nMenuSelected + 360) * 0.625f),
                                              pButtonStrip, &arrHoverRects[nMenuSelected],
                                              DDBLTFAST_WAIT);
            FlushD3DAndTouchSurface(g_pBackBuffer_4D6C90);
            g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ANTIALIAS, dwAntiAliasCur);
        }
        if (g_pD3DDevice_4D6C78->BeginScene() >= 0)
        {
            g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
            g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_SRCBLEND, 5);   // D3DBLEND_SRCALPHA
            g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_DESTBLEND, 6);  // D3DBLEND_INVSRCALPHA
            if (pMouseSprite)
            {
                CHanaSpriteT3F6__SetPos_414A5D(pMouseSprite, (float)(mouseX + 16), (float)(mouseY + 16));
                DrawSprite2D(pMouseSprite);
            }
            g_pD3DDevice_4D6C78->EndScene();
        }
        // nop_4863C3();
        PresentFrame();
        HanaVert_DrawBatch(0);
    }

    // teardown
    if (pTitleSurface)
    {
        pTitleSurface->Release();
        pTitleSurface = NULL;
    }
    if (pButtonStrip)
    {
        pButtonStrip->Release();
        pButtonStrip = NULL;
    }
    if (pMouseSprite)
    {
        CHanaObj__Free_40C1E4((CHanaBase_S130*)pMouseSprite);
        pMouseSprite = NULL;
    }
    if (pBgmBuffer)
    {
        pBgmBuffer->Stop();
        if (pBgmBuffer)                                     // original re-tests
        {
            pBgmBuffer->Stop();
            pBgmBuffer->Release();
            pBgmBuffer = NULL;
        }
    }
    g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ANTIALIAS, dwAntiAliasSaved);
    RestartInputThread(0);
    return nMenuSelected;
}

#define WM_YOMICHAR 0x108

BOOL hook_DoPeekMessages()
{
  MSG Msg; // [esp+0h] [ebp-1Ch] BYREF

  ONCELOG("[HNH:SUB] DoPeekMessages_481550\n");

  PeekMessageA(&Msg, 0, WM_KEYDOWN, WM_YOMICHAR, PM_REMOVE);
  PeekMessageA(&Msg, 0, WM_MOUSEFIRST, WM_MBUTTONDBLCLK, PM_REMOVE);
  PeekMessageA(&Msg, 0, 0, 0, PM_REMOVE);
  PeekMessageA(&Msg, g_hwndParent, WM_KEYDOWN, WM_YOMICHAR, PM_REMOVE);
  PeekMessageA(&Msg, g_hwndParent, WM_MOUSEFIRST, WM_MBUTTONDBLCLK, PM_REMOVE);

  return PeekMessageA(&Msg, g_hwndParent, 0, 0, PM_REMOVE);
}

void hook_DSBufferPlay(LPDIRECTSOUNDBUFFER pDSBuf, int dwPlayFlags)
{
  int dwStatus; // [esp+0h] [ebp-4h] BYREF

  ONCELOG("[HNH:SUB] DSBufferPlay_00423BAF\n");

  if ( g_bDSInited_5185C4 )
  {
    if ( pDSBuf->GetStatus((LPDWORD)&dwStatus) == S_OK )
    {
      pDSBuf->SetCurrentPosition(0);
      pDSBuf->Play(0, 0, dwPlayFlags);
    }
  }
}

void __cdecl hook_GetSurfaceWH(LPDIRECTDRAWSURFACE7 pSurface, DWORD *pWidth, DWORD *pHeight)
{
  DDSURFACEDESC2 ddSurfacDesc; // [esp+0h] [ebp-7Ch] BYREF

  ONCELOG("[HNH:SUB] GetSurfaceWH_419A1A\n");

  ddSurfacDesc.dwSize = sizeof(DDSURFACEDESC2); // = 124
  pSurface->GetSurfaceDesc(&ddSurfacDesc);
  *pWidth = ddSurfacDesc.dwWidth;
  *pHeight = ddSurfacDesc.dwHeight;
}

void __cdecl hook_LoadBmpWithMask_413A5E(CHanaSpriteT3F6_S1FC **ppOut, LPCSTR szBmpName, LPCSTR szMaskName)
{
  char szSpriteName[256]; // [esp+10h] [ebp-194h] BYREF
  DWORD width; // [esp+110h] [ebp-94h] BYREF
  CHanaSpriteT3F6_S1FC *pSprite; // [esp+114h] [ebp-90h]
  DWORD height; // [esp+118h] [ebp-8Ch] BYREF
  LPDIRECTDRAWSURFACE7 pSurfaceMask; // [esp+11Ch] [ebp-88h]
  LPDIRECTDRAWSURFACE7 pTexture; // [esp+120h] [ebp-84h]
  LPDIRECTDRAWSURFACE7 pSurfaceBmp; // [esp+124h] [ebp-80h]
  DDSURFACEDESC2 ddSurfaceDesc; // [esp+128h] [ebp-7Ch] BYREF

  ONCELOG("[HNH:SUB] LoadBmpWithMask_413A5E\n");

  pSprite = 0;
  pTexture = 0;
  pSurfaceBmp = GetSurfaceFromBmp_419DE5(szBmpName);
  pSurfaceMask = GetSurfaceFromBmp_419DE5(szMaskName);
  wsprintfA(szSpriteName, "%s & %s", szBmpName, szMaskName);
  if ( pSurfaceBmp )
  {
    pTexture = CreateTextureFromSurfaceWithAlphaMask(pSurfaceBmp, pSurfaceMask);
    GetSurfaceWH(pTexture, &width, &height);
    pSprite = (CHanaSpriteT3F6_S1FC *)MemAlloc_40DEF7(0x1FCu);
    memset(pSprite, 0, sizeof(CHanaSpriteT3F6_S1FC));
    pSprite->dwType = 0x3F6;
    pSprite->pTexture_134 = pTexture;
    ddSurfaceDesc.dwSize = 124;
    ddSurfaceDesc.dwFlags = 4102;
    pTexture->GetSurfaceDesc( &ddSurfaceDesc);
    pSprite->ddSurfaceDesc_170.dwSize = 124;
    pSprite->ddSurfaceDesc_170.dwFlags = 4102;
    pSprite->pTexture_134->GetSurfaceDesc(&pSprite->ddSurfaceDesc_170);
    pSprite->dwRGBBitCount_1EC = pSprite->ddSurfaceDesc_170.ddpfPixelFormat.dwRGBBitCount;
    pSprite->dwWidth_1F0 = pSprite->ddSurfaceDesc_170.dwWidth;
    pSprite->dwHeight_1F4 = pSprite->ddSurfaceDesc_170.dwHeight;
    pSprite->lPitch_1F8 = pSprite->ddSurfaceDesc_170.lPitch;
    pSprite->fAlpha_144 = 1.0;
    pSprite->fScale_148 = 1.0;
    pSprite->pCenter_158 = 0;
    pSprite->fHalfWidth_150 = (float)(width >> 1);
    pSprite->fHalfHeight_154 = (float)(height >> 1);
    pSprite->pRect_16C = 0;
    pSprite->rect_15C.top = 0;
    pSprite->rect_15C.left = 0;
    pSprite->rect_15C.bottom = height;
    pSprite->rect_15C.right = width;
    CHanaObj__AddRef_40BFC3((CHanaBase_S130*)pSprite);
    AttachHanaObj_40BAB8((CHanaBase_S130*)pSprite, szSpriteName);
  }
  else
  {
    *ppOut = 0;
  }
  if ( pSurfaceBmp )
  {
    pSurfaceBmp->Release();
    pSurfaceBmp = 0;
  }
  if ( pSurfaceMask )
  {
    pSurfaceMask->Release();
    pSurfaceMask = 0;
  }
  *ppOut = pSprite;
}

LPDIRECTDRAWSURFACE7 __cdecl hook_CreateTextureFromSurfaceWithAlphaMask(
  LPDIRECTDRAWSURFACE7 surface,
  LPDIRECTDRAWSURFACE7 maskSurface)
{
  WORD pixelARGB4_A; // [esp+0h] [ebp-158h]
  WORD *pixelsARGB4_2A; // [esp+4h] [ebp-154h]
  WORD *pixelsARGB4_1A; // [esp+8h] [ebp-150h]
  WORD pixelRGB5; // [esp+Ch] [ebp-14Ch]
  WORD *pixelsRGB5_2; // [esp+10h] [ebp-148h]
  WORD *pixelsARGB4_1; // [esp+14h] [ebp-144h]
  DWORD pixelARGB8; // [esp+18h] [ebp-140h]
  DWORD *pixelsARGB8_2; // [esp+1Ch] [ebp-13Ch]
  DWORD *pixelsARGB8_1; // [esp+20h] [ebp-138h]
  LONG lPitch2; // [esp+24h] [ebp-134h]
  LONG lPitch; // [esp+28h] [ebp-130h]
  _D3DX_SURFACEFORMAT surfaceFormat2; // [esp+2Ch] [ebp-12Ch] BYREF
  DDSURFACEDESC2 ddSurfaceDesc2; // [esp+30h] [ebp-128h] BYREF
  DWORD nAntialias; // [esp+ACh] [ebp-ACh] BYREF
  unsigned int j; // [esp+B0h] [ebp-A8h]
  DDSURFACEDESC2 ddSurfaceDesc; // [esp+B4h] [ebp-A4h] BYREF
  unsigned int i; // [esp+130h] [ebp-28h]
  HRESULT hr; // [esp+134h] [ebp-24h]
  _D3DX_SURFACEFORMAT surfaceFormat; // [esp+138h] [ebp-20h] BYREF
  DWORD width; // [esp+13Ch] [ebp-1Ch] BYREF
  DWORD dwRGBBitCount; // [esp+140h] [ebp-18h]
  DWORD height; // [esp+144h] [ebp-14h] BYREF
  DWORD flags; // [esp+148h] [ebp-10h] BYREF
  LPDIRECTDRAWSURFACE7 texture; // [esp+14Ch] [ebp-Ch] BYREF
  DWORD bDitherEnable; // [esp+150h] [ebp-8h] BYREF
  LPDIRECTDRAWSURFACE7 texture2; // [esp+154h] [ebp-4h] BYREF

  ONCELOG("[HNH:SUB] CreateTextureFromSurfaceWithAlphaMask_43EA05\n");

  surfaceFormat = D3DX_SF_A8R8G8B8;
  texture = 0;
  flags = 256;
  dwRGBBitCount = g_ddPixFormat.dwRGBBitCount;
  memset(&ddSurfaceDesc, 0, sizeof(ddSurfaceDesc));
  memset(&ddSurfaceDesc2, 0, sizeof(ddSurfaceDesc2));
  if ( !surface )
    return 0;
  if ( maskSurface )
  {
    g_pD3DDevice_4D6C78->GetRenderState(D3DRENDERSTATE_ANTIALIAS, &nAntialias);
    g_pD3DDevice_4D6C78->GetRenderState(D3DRENDERSTATE_DITHERENABLE, &bDitherEnable);
    g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ANTIALIAS, 0);
    g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_DITHERENABLE, 0);
    GetSurfaceWH(surface, &width, &height);
    surfaceFormat = D3DX_SF_A8R8G8B8;
    hr = D3DXCheckTextureRequirements(g_pD3DDevice_4D6C78, &flags, &width, &height, &surfaceFormat);
    if ( hr != S_OK ) // hr
    {
      surfaceFormat = D3DX_SF_A4R4G4B4;
      hr = D3DXCheckTextureRequirements(g_pD3DDevice_4D6C78, &flags, &width, &height, &surfaceFormat);
    }
    if ( hr == S_OK ) // !hr 
    {
      GetSurfaceWH(surface, &width, &height);
      hr = D3DXCreateTexture(g_pD3DDevice_4D6C78, &flags, &width, &height, &surfaceFormat, 0, &texture, 0);
      if ( hr != S_OK ) // hr
      {
        g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ANTIALIAS, nAntialias);
        g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_DITHERENABLE, bDitherEnable);
        return 0;
      }
      D3DXLoadTextureFromSurface(g_pD3DDevice_4D6C78, texture, 0xFFFFFFFF, surface, 0, 0, D3DX_FT_DEFAULT);
      if ( surfaceFormat == D3DX_SF_A8R8G8B8 )
        surfaceFormat2 = D3DX_SF_A8R8G8B8;
      else
        surfaceFormat2 = D3DX_SF_R5G6B5;
      GetSurfaceWH(surface, &width, &height);
      hr = D3DXCheckTextureRequirements(g_pD3DDevice_4D6C78, &flags, &width, &height, &surfaceFormat2);
      if ( hr != S_OK ) // hr
      {
        if ( surfaceFormat == D3DX_SF_A8R8G8B8 )
          surfaceFormat2 = D3DX_SF_A8R8G8B8;
        else
          surfaceFormat2 = D3DX_SF_A4R4G4B4;
      }
      hr = D3DXCreateTexture(g_pD3DDevice_4D6C78, &flags, &width, &height, &surfaceFormat2, 0, &texture2, 0);
      if ( hr == S_OK ) // !hr
      {
        D3DXLoadTextureFromSurface(g_pD3DDevice_4D6C78, texture2, 0xFFFFFFFF, maskSurface, 0, 0, D3DX_FT_DEFAULT);
        GetSurfaceWH(texture, &width, &height);
        ddSurfaceDesc.dwSize = 124;
        ddSurfaceDesc.dwFlags = 2056;
        texture->GetSurfaceDesc(&ddSurfaceDesc);
        ddSurfaceDesc2.dwSize = 124;
        ddSurfaceDesc2.dwFlags = 2056;
        texture2->GetSurfaceDesc(&ddSurfaceDesc2);
        lPitch = ddSurfaceDesc.lPitch;
        lPitch2 = ddSurfaceDesc2.lPitch;
        texture->Lock(0, &ddSurfaceDesc, 1, 0);
        texture2->Lock(0, &ddSurfaceDesc2, 1, 0);
        if ( surfaceFormat == D3DX_SF_A8R8G8B8 && surfaceFormat2 == D3DX_SF_A8R8G8B8 )
        {
          pixelsARGB8_1 = (DWORD *)ddSurfaceDesc.lpSurface;
          pixelsARGB8_2 = (DWORD *)ddSurfaceDesc2.lpSurface;
          for ( i = 0; i < height; ++i )
          {
            for ( j = 0; j < width; ++j )
            {
              pixelARGB8 = ((unsigned __int8)pixelsARGB8_2[j]
                + ((pixelsARGB8_2[j] & 0xFF00) >> 8)
                + ((pixelsARGB8_2[j] & 0xFF0000) >> 16))
                / 3;
              if ( pixelARGB8 > 0xFF )
                pixelARGB8 = 255;
              if ( pixelARGB8 < 0x11 )
                pixelARGB8 = 0;
              pixelsARGB8_1[j] &= 0xFFFFFFu;
              pixelsARGB8_1[j] += pixelARGB8 << 24;
            }
            pixelsARGB8_1 += lPitch / 4;
            pixelsARGB8_2 += lPitch2 / 4;
          }
        }
        else if ( surfaceFormat == D3DX_SF_A4R4G4B4 && surfaceFormat2 == D3DX_SF_R5G6B5 )
        {
          pixelsARGB4_1 = (WORD *)ddSurfaceDesc.lpSurface;
          pixelsRGB5_2 = (WORD *)ddSurfaceDesc2.lpSurface;
          for ( i = 0; i < height; ++i )
          {
            for ( j = 0; j < width; ++j )
            {
              pixelRGB5 = (unsigned __int16)((pixelsRGB5_2[j] & 0x1F)
                + ((pixelsRGB5_2[j] & 0x7E0) >> 5)
                + ((pixelsRGB5_2[j] & 0xF800) >> 11))
                / 3;
              if ( pixelRGB5 > 0xFu )
                pixelRGB5 = 15;
              pixelsARGB4_1[j] &= 0xFFFu;
              pixelsARGB4_1[j] += pixelRGB5 << 12;
            }
            pixelsARGB4_1 += lPitch / 2;
            pixelsRGB5_2 += lPitch2 / 2;
          }
        }
        else if ( surfaceFormat == D3DX_SF_A4R4G4B4 && surfaceFormat2 == D3DX_SF_A4R4G4B4 )
        {
          pixelsARGB4_1A = (WORD *)ddSurfaceDesc.lpSurface;
          pixelsARGB4_2A = (WORD *)ddSurfaceDesc2.lpSurface;
          for ( i = 0; i < height; ++i )
          {
            for ( j = 0; j < width; ++j )
            {
              pixelARGB4_A = (unsigned __int16)((pixelsARGB4_2A[j] & 0xF)
                + ((pixelsARGB4_2A[j] & 0xF0) >> 4)
                + ((pixelsARGB4_2A[j] & 0xF00) >> 8))
                / 3;
              if ( pixelARGB4_A > 0xFu )
                pixelARGB4_A = 15;
              pixelsARGB4_1A[j] &= 0xFFFu;
              pixelsARGB4_1A[j] += pixelARGB4_A << 12;
            }
            pixelsARGB4_1A += lPitch / 2;
            pixelsARGB4_2A += lPitch2 / 2;
          }
        }
        texture->Unlock(0);
        texture2->Unlock(0);
        if ( texture2 )
          texture2->Release();
        texture2 = 0;
      }
    }
    g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ANTIALIAS, nAntialias);
    g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_DITHERENABLE, bDitherEnable);
    return texture;
  }
  else
  {
    GetSurfaceWH(surface, &width, &height);
    surfaceFormat = D3DX_SF_R8G8B8;
    hr = D3DXCheckTextureRequirements(g_pD3DDevice_4D6C78, &flags, &width, &height, &surfaceFormat);
    if ( hr != S_OK ) // hr
    {
      surfaceFormat = D3DX_SF_R5G6B5;
      hr = D3DXCheckTextureRequirements(g_pD3DDevice_4D6C78, &flags, &width, &height, &surfaceFormat);
    }
    if ( hr != S_OK ) // hr
    {
      surfaceFormat = D3DX_SF_R5G5B5;
      hr = D3DXCheckTextureRequirements(g_pD3DDevice_4D6C78, &flags, &width, &height, &surfaceFormat);
    }
    if ( hr != S_OK ) // hr
      surfaceFormat = D3DX_SF_UNKNOWN;
    hr = D3DXCreateTexture(g_pD3DDevice_4D6C78, &flags, &width, &height, &surfaceFormat, 0, &texture, 0);
    if ( hr != S_OK ) // hr
    {
      return 0;
    }
    else
    {
      D3DXLoadTextureFromSurface(g_pD3DDevice_4D6C78, texture, 0xFFFFFFFF, surface, 0, 0, D3DX_FT_DEFAULT);
      return texture;
    }
  }
}

void __cdecl hook_GetMouseBtn_45A41B(LPWORD pBtnMouse)
{
  __int16 btn2on; // [esp+0h] [ebp-14h]
  int i; // [esp+4h] [ebp-10h]
  __int16 btn1on; // [esp+8h] [ebp-Ch]
  CInputState *inputState; // [esp+Ch] [ebp-8h]
  int btn3on; // [esp+10h] [ebp-4h]

  ONCELOG("[HNH:SUB] GetMouseBtn_45A41B\n");

  btn1on = 0;
  btn2on = 0;
  btn3on = 0;
  MutexThreadWait_4815EC(1);
  inputState = GetInputState_481B37();
  for ( i = 0; i < 5; ++i )
  {
    if ( btn3on )
      inputState[i].mouseBtn_4 = 0;
    if ( inputState[i].mouseBtn_4 == 1 )
      btn1on = 1;
    if ( inputState[i].mouseBtn_4 == 2 )
      btn2on = 2;
    if ( inputState[i].mouseBtn_4 == 3 )
      btn3on = 3;
  }
  MutexThreadWait_4815EC(0);
  *pBtnMouse = btn3on | btn2on | btn1on;
}

void __cdecl hook_GetMouseXY_45A4D8(DWORD *pXmouse, DWORD *pYmouse)
{
  CInputState *InputState_481B37; // eax

  ONCELOG("[HNH:SUB] GetMouseXY_45A4D8\n");

  MutexThreadWait_4815EC(1);
  InputState_481B37 = GetInputState_481B37();
  *pXmouse = InputState_481B37->mouseX_0;
  *pYmouse = InputState_481B37->mouseY_2;
  MutexThreadWait_4815EC(0);
}

void __cdecl hook_BltSurface(LPDIRECTDRAWSURFACE7 pSurface, int left, int top, int right, int bottom, int fillColor)
{
  DDBLTFX ddBltFx; // [esp+0h] [ebp-74h] BYREF
  RECT rect; // [esp+64h] [ebp-10h] BYREF

  ONCELOG("[HNH:SUB] BltSurface_419D89\n");

  memset(&ddBltFx, 0, sizeof(ddBltFx));
  rect.left = left;
  rect.top = top;
  rect.right = right;
  rect.bottom = bottom;
  ddBltFx.dwSize = 100;
  ddBltFx.dwFillColor = fillColor;
  pSurface->Blt(&rect, 0, 0, DDBLT_COLORFILL|DDBLT_WAIT, &ddBltFx);
}

// LoadBmpScaled_4203B3(const char *szBmpPath, int nDestW, int nDestH)
// 
// Load a BMP file into a DirectDraw surface and return a surface sized exactly nDestW x
// nDestH, scaling the image if needed. The scale pass is tiled because D3D7 cannot cheaply
// scale-blit large surfaces:
//   1. GetSurfaceFromBmp_419DE5(szBmpPath) loads the BMP; GetSurfaceWH reads its native
//      width/height (nBmpW, nBmpH).
//   2. If it is already nDestW x nDestH, the BMP surface is returned as-is.
//   3. Otherwise create the destination surface (CreateSurfaceWH nDestW,nDestH) and a
//      255x255 staging surface. Save a set of render/texture-stage states, then:
//        - grab the render target; walk the source in 254px steps (nTileX/nTileY);
//        - for each 255x255 tile, DDBLTFast into the staging surface,
//          D3DXLoadTextureFromSurface into a CHanaSpriteT3F6 texture, and draw the tile at
//          its proportional destination rect fDestTile with DrawSpriteAtRect (BeginScene/EndScene).
//        - copy the composited render target into the destination via DDBLTFast(0x10000, WAIT).
//   4. Restore all saved states, release the BMP/staging surfaces and sprite, return
//      pDestSurf.
// NOTE: nDestW/nDestH are the destination dimensions (the decompiler's default xRight/yBottom
// are actually target width/height, not a RECT).
LPDIRECTDRAWSURFACE7 __cdecl hook_LoadBmpScaled_4203B3(LPCSTR szBmpPath, DWORD nDestW, DWORD nDestH)
{
  D2D_RECT_F fTileDst; // [esp+40h] [ebp-17Ch] BYREF
  DWORD dwSavedTexAddr; // [esp+50h] [ebp-16Ch] BYREF
  DWORD nRtH; // [esp+54h] [ebp-168h] BYREF
  DWORD dwSavedAntialias; // [esp+58h] [ebp-164h] BYREF
  DWORD nRtW; // [esp+5Ch] [ebp-160h] BYREF
  LPDIRECTDRAWSURFACE7 pRtSurf; // [esp+60h] [ebp-15Ch] BYREF
  DWORD nTileY; // [esp+64h] [ebp-158h]
  DWORD nSpriteH; // [esp+68h] [ebp-154h] BYREF
  DWORD dwSavedFog; // [esp+6Ch] [ebp-150h] BYREF
  DWORD nBmpW; // [esp+70h] [ebp-14Ch] BYREF
  DWORD nTileX; // [esp+74h] [ebp-148h]
  DWORD nSpriteW; // [esp+78h] [ebp-144h] BYREF
  LPDIRECTDRAWSURFACE7 pStageSurf; // [esp+7Ch] [ebp-140h]
  LPDIRECTDRAWSURFACE7 pDestSurf; // [esp+80h] [ebp-13Ch]
  DWORD nBmpH; // [esp+84h] [ebp-138h] BYREF
  DWORD dwSavedTexAniso; // [esp+88h] [ebp-134h] BYREF
  LPDIRECTDRAWSURFACE7 pBmpSurf; // [esp+8Ch] [ebp-130h]
  DWORD dwSavedDither; // [esp+90h] [ebp-12Ch] BYREF
  CHanaSpriteT3F6_S1FC *pSprite; // [esp+94h] [ebp-128h] BYREF
  struct tagRECT rcTileAbs; // [esp+98h] [ebp-124h] BYREF
  DWORD dwSavedMinFilter; // [esp+A8h] [ebp-114h] BYREF
  D3DDEVICEDESC7 devCaps; // [esp+ACh] [ebp-110h] BYREF
  DWORD dwSavedMagFilter; // [esp+198h] [ebp-24h] BYREF
  tagRECT rcRegion; // [esp+19Ch] [ebp-20h] BYREF
  struct tagRECT rcFull; // [esp+1ACh] [ebp-10h] BYREF

  ONCELOG("[HNH:SUB] LoadBmpScaled_4203B3\n");

  pBmpSurf = 0;
  pDestSurf = 0;
  pStageSurf = 0;
  pRtSurf = 0;
  g_pRenderCtx->Clear(D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER);
  pBmpSurf = GetSurfaceFromBmp_419DE5(szBmpPath);
  if ( !pBmpSurf )
    return 0;
  GetSurfaceWH(pBmpSurf, &nBmpW, &nBmpH);
  if ( nBmpW == nDestW && nBmpH == nDestH )
    return pBmpSurf;
  pDestSurf = CreateSurfaceWH(nDestW, nDestH);
  if ( !pDestSurf )
    return pBmpSurf;
  pStageSurf = CreateSurfaceWH(255u, 255u);
  if ( pStageSurf )
  {
    BltSurface(pStageSurf, 0, 0, 255, 255, 0);
    if ( g_pD3DDevice_4D6C78->GetCaps(&devCaps) >= 0 )
    {
      g_pD3DDevice_4D6C78->GetRenderState(D3DRENDERSTATE_FOGENABLE, &dwSavedFog);
      g_pD3DDevice_4D6C78->GetRenderState(D3DRENDERSTATE_ANTIALIAS, &dwSavedAntialias);
      g_pD3DDevice_4D6C78->GetRenderState(D3DRENDERSTATE_DITHERENABLE, &dwSavedDither);
      g_pD3DDevice_4D6C78->GetTextureStageState(0, D3DTSS_MINFILTER, &dwSavedMinFilter);
      g_pD3DDevice_4D6C78->GetTextureStageState(0, D3DTSS_MAGFILTER, &dwSavedMagFilter);
      g_pD3DDevice_4D6C78->GetTextureStageState(
        0,
        D3DTSS_MAXANISOTROPY,
        &dwSavedTexAniso);
      g_pD3DDevice_4D6C78->GetTextureStageState(0, D3DTSS_ADDRESS, &dwSavedTexAddr);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ANTIALIAS, 0);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_TEXTUREPERSPECTIVE, 0);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_DITHERENABLE, 1);
      g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_MINFILTER, 2);
      g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_MAGFILTER, 2);
      g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_ADDRESS, 3);
      GetSurfaceWH(pBmpSurf, &nBmpW, &nBmpH);
      SetRect(&rcRegion, 0, 0, nDestW, nDestH);
      SetRect(&rcFull, 0, 0, nBmpW, nBmpH);
      CHanaObj__NewSprite3F6byWH(&pSprite, 255, 255);
      GetSurfaceWH(pSprite->pTexture_134, &nSpriteW, &nSpriteH);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 0);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZENABLE, 0);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 0);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZVISIBLE, 0);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_LIGHTING, 0);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_FOGENABLE, 0);
      if ( g_pD3DDevice_4D6C78->GetRenderTarget(&pRtSurf) )
      {
        if ( pBmpSurf )
        {
          pBmpSurf->Release();
          pBmpSurf = 0;
        }
        if ( pStageSurf )
        {
          pStageSurf->Release();
          pStageSurf = 0;
        }
        if ( pSprite )
        {
          CHanaObj__Free_40C1E4((CHanaBase_S130*)pSprite);
          pSprite = 0;
        }
      }
      else
      {
        FlushD3DAndTouchSurface(pRtSurf);
        GetSurfaceWH(pRtSurf, &nRtW, &nRtH);
        BltSurface(pRtSurf, 0, 0, nRtW, nRtH, 0);
        Sleep(1u);
        for ( nTileX = 0; nTileX < nBmpW; nTileX += 254 )
        {
          for ( nTileY = 0; nTileY < nBmpH; nTileY += 254 )
          {
            SetRect(&rcFull, 0, 0, 255, 255);
            SetRect(&rcRegion, nTileX, nTileY, nTileX + 255, nTileY + 255);
            SetRect(&rcTileAbs, nTileX, nTileY, nTileX + 255, nTileY + 255);
            if ( rcRegion.left < nBmpW && rcRegion.top < nBmpH )
            {
              if ( rcRegion.right > nBmpW )
                rcRegion.right = nBmpW;
              if ( rcRegion.bottom > nBmpH )
                rcRegion.bottom = nBmpH;
              BltSurface(pStageSurf, 0, 0, 255, 255, 0);
              if ( !pStageSurf->BltFast(0, 0, pBmpSurf, &rcRegion, 16)
                && !D3DXLoadTextureFromSurface(
                  g_pD3DDevice_4D6C78,
                  pSprite->pTexture_134,
                  0xFFFFFFFF,
                  pStageSurf,
                  0,
                  0,
                  D3DX_FT_POINT) )
              {
                fTileDst.left = (double)(nDestW * rcTileAbs.left) / (double)(unsigned int)nBmpW;
                fTileDst.top = (double)(nDestH * rcTileAbs.top) / (double)(unsigned int)nBmpH;
                fTileDst.right = (double)(nDestW * rcTileAbs.right) / (double)(unsigned int)nBmpW;
                fTileDst.bottom = (double)(nDestH * rcTileAbs.bottom) / (double)(unsigned int)nBmpH;
                if ( g_pD3DDevice_4D6C78->BeginScene() >= 0 )
                {
                  DrawSpriteAtRect(pSprite, &fTileDst);
                  g_pD3DDevice_4D6C78->EndScene();
                }
                FlushD3DAndTouchSurface(pRtSurf);
              }
            }
          }
        }
        SetRect(&rcRegion, 0, 0, nDestW, nDestH);
        pDestSurf->BltFast(0, 0, pRtSurf, &rcRegion, 16);
        BltSurface(pRtSurf, 0, 0, nRtW, nRtH, 0);
      }
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_FOGENABLE, dwSavedFog);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ANTIALIAS, dwSavedAntialias);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_TEXTUREPERSPECTIVE, 1);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_DITHERENABLE, dwSavedDither);
      g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_MINFILTER, dwSavedMinFilter);
      g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_MAGFILTER, dwSavedMagFilter);
      g_pD3DDevice_4D6C78->SetTextureStageState(
        0,
        D3DTSS_MAXANISOTROPY,
        dwSavedTexAniso);
      g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_ADDRESS, dwSavedTexAddr);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZENABLE, 1);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 1);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZVISIBLE, 1);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_LIGHTING, 1);
      if ( pBmpSurf )
      {
        pBmpSurf->Release();
        pBmpSurf = 0;
      }
      if ( pStageSurf )
      {
        pStageSurf->Release();
        pStageSurf = 0;
      }
      if ( pSprite )
      {
        CHanaObj__Free_40C1E4((CHanaBase_S130*)pSprite);
        pSprite = 0;
      }
      return pDestSurf;
    }
    else
    {
      if ( pBmpSurf )
      {
        pBmpSurf->Release();
        pBmpSurf = 0;
      }
      if ( pDestSurf )
      {
        pDestSurf->Release();
        pDestSurf = 0;
      }
      if ( pStageSurf )
      {
        pStageSurf->Release();
        pStageSurf = 0;
      }
      return pBmpSurf;
    }
  }
  else
  {
    if ( pDestSurf )
    {
      pDestSurf->Release();
      pDestSurf = 0;
    }
    return pBmpSurf;
  }
}

// CHanaSpriteT3F6::SetPos(pSprite, nPosX, nPosY)
// Sets the sprite's screen position: destWHZ_138 dword0 (0x138) = nPosX, dword1 (0x13C) = nPosY.
// Returns nPosY in eax. Callers pass ConvertFrom640AsInt/Float() virtual-unit coords.
void __cdecl hook_CHanaSpriteT3F6__SetPos_414A5D(CHanaSpriteT3F6_S1FC *pSprite, float fPosX, float fPosY)
{
  ONCELOG("[HNH:SUB] CHanaSpriteT3F6__SetPos_414A5D\n");

  pSprite->destWHZ_138.x = fPosX;
  pSprite->destWHZ_138.y = fPosY;
}

void __cdecl hook_FlushD3DAndTouchSurface(LPDIRECTDRAWSURFACE7 pSurface)
{
  HRESULT hr; // [esp+0h] [ebp-80h]
  DDSURFACEDESC2 ddSurfaceDesc; // [esp+4h] [ebp-7Ch] BYREF

  ONCELOG("[HNH:SUB] FlushD3DAndTouchSurface_43BF6F\n");

  hr = g_pD3DDevice_4D6C78->BeginScene();
  g_pD3DDevice_4D6C78->DrawPrimitive(D3DPT_TRIANGLEFAN, D3DFVF_TLVERTEX, 0, 0, 1);
  if ( hr == S_OK )
    g_pD3DDevice_4D6C78->EndScene();
  ddSurfaceDesc.dwSize = 124;
  pSurface->Lock(0, &ddSurfaceDesc, 1, 0);
  pSurface->Unlock(0);
}

// DrawSprite2D - Draw a CHanaSpriteT3F6 in screen space at its own size
//   Uses D3DXDrawSpriteSimple (2D counterpart of D3DXDrawSprite3D_4902CF)
//   
//   Arguments:
//     pSprite: sprite; reads pTexture_134, destWHZ_138 (w/h/z), fAlpha_144,
//              fScale_148, fRotation_14C, pCenter_158, pRect_16C (src rect)
//   
//   Behavior:
//     1. SetTexture(stage 0, pSprite->pTexture_134)
//     2. Texture stage: COLOROP/ALPHAOP = BLEND on DIFFUSE (plain textured quad)
//     3. Lighting off, fog off (restored afterwards)
//     4. D3DXDrawSpriteSimple(pTexture, device, {w,h,0}, fAlpha, fScale, fRotation,
//                   pCenter, pSrcRect) -> textured 4-vertex triangle fan
//     5. Clear g_pCurMatObj (write-only D3D bookkeeping flag, also cleared
//        by sibling helpers DrawSprite2DCenter/DrawSprite3D/DrawSpriteLTRB/DrawSpriteAtRect)
//     6. Lighting back on; returns D3D result
//   
//   Size setters: CHanaSpriteT3F6__SetPos_414A5D (-> destWHZ_138), 
//   scale setter: CHanaSpriteT3F6__SetScale_414B09 (-> fScale_148)
//   Sibling: DrawSprite2DCenter = same draw but centered on the viewport; DrawSprite3D = 3D version
void __cdecl hook_DrawSprite2D(CHanaSpriteT3F6_S1FC *pSprite)
{
  DWORD dwSavedFog; // [esp+0h] [ebp-14h] BYREF
  HRESULT hr; // [esp+4h] [ebp-10h]
  D3DXVECTOR3 vec3Dest; // [esp+8h] [ebp-Ch] BYREF

  ONCELOG("[HNH:SUB] DrawSprite2D_414191\n");

  vec3Dest.x = pSprite->destWHZ_138.x;
  vec3Dest.y = pSprite->destWHZ_138.y;
  vec3Dest.z = 0.0;
  g_pD3DDevice_4D6C78->SetTexture(0, pSprite->pTexture_134);
  g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_ALPHAARG1, 2);
  g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_ALPHAARG2, 0);
  g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_ALPHAOP, 4);
  g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_COLORARG1, 2);
  g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_COLORARG2, 0);
  g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_COLOROP, 4);
  g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_LIGHTING, 0);
  g_pD3DDevice_4D6C78->GetRenderState(D3DRENDERSTATE_FOGENABLE, &dwSavedFog);
  g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_FOGENABLE, 0);
  hr = D3DXDrawSpriteSimple(
    pSprite->pTexture_134,
    g_pD3DDevice_4D6C78,
    &vec3Dest,
    pSprite->fAlpha_144,
    pSprite->fScale_148,
    pSprite->fRotation_14C,
    pSprite->pCenter_158,
    pSprite->pRect_16C);
  g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_FOGENABLE, dwSavedFog);
  g_pCurMatObj = 0;
  g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_LIGHTING, 1);
}

LPDIRECTDRAWSURFACE7 __cdecl hook_CreateSurfaceWH(DWORD width, DWORD height)
{
  LPDIRECTDRAWSURFACE7 pSurface; // [esp+0h] [ebp-84h] BYREF
  int hr; // [esp+4h] [ebp-80h]
  DDSURFACEDESC2 ddSurfaceDesc; // [esp+8h] [ebp-7Ch] BYREF

  ONCELOG("[HNH:SUB] CreateSurfaceWH_418905\n");

  memset(&ddSurfaceDesc, 0, sizeof(ddSurfaceDesc));
  ddSurfaceDesc.dwSize = 124;
  ddSurfaceDesc.dwFlags = 7;
  ddSurfaceDesc.dwWidth = width;
  ddSurfaceDesc.dwHeight = height;
  ddSurfaceDesc.ddsCaps.dwCaps = 0x840;
  hr = g_pDD_4D6C7C->CreateSurface(&ddSurfaceDesc, &pSurface, 0);
  if ( !hr )
    return pSurface;
  g_szLastDDError_51836C = DDErrToString_41898E(hr);
  return 0;
}

// RecoverLostDevice(): DDraw lost-cooperative-level recovery (called from
//   PresentFrame on DDERR_SURFACELOST / DDERR_SURFACEBUSY).
//   - TestCooperativeLevel(g_pDD):
//       >= 0                   -> RestoreAllSurfaces(), done
//       DDERR_WRONGMODE        -> full re-init
//       DDERR_EXCLUSIVEMODEALREADYSET -> spin Sleep(0) re-testing until the
//                                        exclusive owner (OS / screensaver) releases,
//                                        then restore; re-init instead if wrong mode
//   - re-init: D3DDeinit() teardown (release D3D/DDraw/buffers/frames, D3DXUninitialize)
//              + D3DInit(&g_D3DDevParams)
void hook_RecoverLostDevice()
{
  HRESULT hr; // [esp+0h] [ebp-4h]
  
  ONCELOG("[HNH:SUB] RecoverLostDevice_40BE03\n");

  hr = g_pDD_4D6C7C->TestCooperativeLevel();

  if (hr == DDERR_EXCLUSIVEMODEALREADYSET)
  {
    // Wait until exclusive mode is released or cooperative level changes
    do
    {
      Sleep(0);
      hr = g_pDD_4D6C7C->TestCooperativeLevel();
    } while (hr == DDERR_EXCLUSIVEMODEALREADYSET);
  }

  if ( hr >= 0 )
  {
    // Device is fine or successfully restored
    g_pDD_4D6C7C->RestoreAllSurfaces();
  } else if ( hr == DDERR_WRONGMODE )
  {
    // Resolution or display mode changed out from under the app
    D3DDeinit();
    D3DInit_40A894(&g_D3DDevParams);
  }
}

// PresentFrame(): end-of-frame commit, called at the end of every scene/menu.
//   - if g_nObjCount: HanaVert_DrawBatch(0) -> reset the CHana object batch
//     (g_nObjCount=0, clear cached g_pCurMatObj / g_pCurTexObj, g_bObjBatchActive=0)
//   - g_pRenderCtx->lpVtbl->UpdateFrame(g_pRenderCtx, 1): present/commit the frame
//   - if DDERR_SURFACELOST / DDERR_SURFACEBUSY: RecoverLostDevice() device-loss recovery
//     (TestCooperativeLevel -> RestoreAllSurfaces; exclusive-mode spin;
//      wrong-mode -> D3DDeinit + D3DInit re-init)
void hook_PresentFrame()
{
  HRESULT hr; // [esp+0h] [ebp-4h]

  ONCELOG("[HNH:SUB] PresentFrame_40BF01\n");

  if ( g_nObjCount )
    HanaVert_DrawBatch(0);
  hr = g_pRenderCtx->UpdateFrame(D3DX_UPDATE_NOVSYNC);
  if ( hr == DDERR_SURFACELOST || hr == DDERR_SURFACEBUSY )
    RecoverLostDevice();
}

void __cdecl hook_DrawSpriteAtRect(CHanaSpriteT3F6_S1FC *pSprite, D2D_RECT_F *rc)
{
  int quadNums; // [esp+0h] [ebp-54h]
  D3DXVECTOR4 *i; // [esp+8h] [ebp-4Ch]
  DWORD dwSavedFog; // [esp+Ch] [ebp-48h] BYREF
  HRESULT hr; // [esp+10h] [ebp-44h]
  D3DXVECTOR4 quad[4]; // [esp+14h] [ebp-40h] BYREF

  ONCELOG("[HNH:SUB] DrawSpriteAtRect_4147ED\n");

  quadNums = 4;
  for ( i = quad; --quadNums >= 0; ++i )
    ;
  quad[0].x = rc->left;
  quad[0].y = rc->top;
  quad[0].z = 0.0;
  quad[0].w = 0.0;
  quad[1].x = rc->right;
  quad[1].y = rc->top;
  quad[1].z = 0.0;
  quad[1].w = 0.0;
  quad[2].x = rc->right;
  quad[2].y = rc->bottom;
  quad[2].z = 0.0;
  quad[2].w = 0.0;
  quad[3].x = rc->left;
  quad[3].y = rc->bottom;
  quad[3].z = 0.0;
  quad[3].w = 0.0;
  g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_LIGHTING, 0);
  g_pD3DDevice_4D6C78->GetRenderState(D3DRENDERSTATE_FOGENABLE, &dwSavedFog);
  g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_FOGENABLE, 0);
  g_pD3DDevice_4D6C78->SetTexture(0, pSprite->pTexture_134);
  g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_ALPHAARG1, 2);
  g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_ALPHAARG2, 0);
  g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_ALPHAOP, 4);
  g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_COLORARG1, 2);
  g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_COLORARG2, 0);
  g_pD3DDevice_4D6C78->SetTextureStageState(0, D3DTSS_COLOROP, 2);
  g_pD3DDevice_4D6C78->SetTexture(1, 0);
  g_pD3DDevice_4D6C78->SetTextureStageState(1, D3DTSS_ALPHAOP, 1);
  g_pD3DDevice_4D6C78->SetTextureStageState(1, D3DTSS_COLOROP, 1);
  hr = D3DXDrawSprite3D(pSprite->pTexture_134, g_pD3DDevice_4D6C78, quad, pSprite->fAlpha_144, pSprite->pRect_16C);
  g_pCurMatObj = 0;
  g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_FOGENABLE, dwSavedFog);
  g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_LIGHTING, 1);
}

// HanaVert_DrawBatch(bDraw): render the queued CStructObject batch on the D3D device,
//   or (bDraw==0) clear the queue + cached state.
//   bDraw==1: three sorted passes over g_pObjPool[0..g_nObjCount), each object drawn
//   on both cull faces; fNeedsDraw_48 is cleared after an object is drawn so later
//   passes skip it:
//     PASS 1 opaque:    material.a==1 / no blend / !flg_1E8 / no tex mask;
//                       blend OFF, ZWRITE on        -> HanaVert_DrawByType
//     PASS 2 translucent: remaining !flg_1E8;
//                       SRCALPHA/INVSRCALPHA, ZWRITE off -> HanaVert_DrawByType
//     PASS 3 glow/mask:  flg_1E8; white ambient, no fog/lights -> UpdateVertTextureFromFrame
//     per object: SetTransform(WORLD,&obj); ambient=nAmbient;
//       lights via SetLightEnableMask(bitLightEnables); fog from pFrame
//       (flag_134 / fFogStart / fFogEnd / dwFogColor); skip if pFrame->flag_130
//   bDraw==0: g_bObjBatchActive=0, g_nObjCount=0, g_pCurMatObj=g_pCurTexObj=0
//   restore: g_bObjBatchActive=0, g_nObjCount=0, Z/ZWRITE/FOG on, CULL=BACK, ambient=saved
void __cdecl hook_HanaVert_DrawBatch(BOOL bDraw)
{
  CHanaVertT3EA_S1FC *pVertGlow; // [esp+0h] [ebp-18h]
  CHanaVertT3EA_S1FC *pVertTrans; // [esp+4h] [ebp-14h]
  CHanaVertT3EA_S1FC *pVert; // [esp+8h] [ebp-10h]
  DWORD dwAmbientSaved; // [esp+Ch] [ebp-Ch] BYREF
  int j; // [esp+10h] [ebp-8h]
  int i; // [esp+14h] [ebp-4h]

  ONCELOG("[HNH:SUB] HanaVert_DrawBatch_40CEEC\n");

  if ( bDraw )
  { 
    SortObjectsByDepth();
    g_pD3DDevice_4D6C78->GetRenderState(D3DRENDERSTATE_AMBIENT, &dwAmbientSaved);
    g_bObjBatchActive = 1;

    // PASS 1 opaque:
    for ( i = 0; i < g_nObjCount; ++i )
    {
      pVert = g_pObjPool[i].pVert;
      if ( g_pObjPool[i].fNeedsDraw_48
        && (!pVert->pMateT3EE || pVert->pMateT3EE->d3dMaterial_130.diffuse.a == 1.0)
        && !pVert->nBlendMode_1D0
        && !pVert->bAlphaPass2_1E8
        && (!pVert->pTexT3EB || !pVert->pTexT3EB->bHasMask) )
      {
        g_pD3DDevice_4D6C78->SetTransform(
          D3DTRANSFORMSTATE_WORLD,
          (LPD3DMATRIX)&g_pObjPool[i].mat_0);
        if ( !g_pObjPool[i].pFrame->bAlphaDeferred_130 )
        {
          if ( g_pObjPool[i].pFrame->pAttachedObj_20C )
          {
            g_pD3DDevice_4D6C78->SetRenderState(
              D3DRENDERSTATE_AMBIENT,
              g_pObjPool[i].nAmbient);
            SetLightEnableMask(g_pObjPool[i].bitLightEnables);
            if ( g_pObjPool[i].pFrame->bDisableFog_134 == 1 && g_dwFogEnable_4D6CF4 == 1
              || g_pObjPool[i].pFrame->fFogStart == g_pObjPool[i].pFrame->fFogEnd )
            {
              g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_FOGENABLE, 0);
            }
            else
            {
              g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_FOGENABLE, 1);
              g_pD3DDevice_4D6C78->SetRenderState(
                D3DRENDERSTATE_FOGCOLOR,
                g_pObjPool[i].pFrame->dwFogColor);
              g_pD3DDevice_4D6C78->SetRenderState(
                D3DRENDERSTATE_FOGTABLESTART,
                LODWORD(g_pObjPool[i].pFrame->fFogStart));
              g_pD3DDevice_4D6C78->SetRenderState(
                D3DRENDERSTATE_FOGTABLEEND,
                LODWORD(g_pObjPool[i].pFrame->fFogEnd));
            }
            for ( j = 1; j >= 0; --j )
            {
              if ( j )
                g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_CULLMODE, 3);
              else
                g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_CULLMODE, 2);
              g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 0);
              g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_SRCBLEND, 3);
              g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_DESTBLEND, 1);
              g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZENABLE, 1);
              g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZVISIBLE, 1);
              g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 1);
              if ( pVert->bForceAlphaPass_1CC == 1 || j )
                HanaVert_DrawByType(g_pObjPool[i].pVert);
            }
            g_pObjPool[i].fNeedsDraw_48 = 0;
            g_pD3DDevice_4D6C78->SetRenderState(
              D3DRENDERSTATE_FOGENABLE,
              g_dwFogEnable_4D6CF4);
          }
        }
      }
    }

    // PASS 2 translucent:
    for ( i = 0; i < g_nObjCount; ++i )
    {
      pVertTrans = g_pObjPool[i].pVert;
      if ( g_pObjPool[i].fNeedsDraw_48 )
      {
        if ( !pVertTrans->bAlphaPass2_1E8 )
        {
          g_pD3DDevice_4D6C78->SetTransform(
            D3DTRANSFORMSTATE_WORLD,
            (LPD3DMATRIX)&g_pObjPool[i].mat_0);
          if ( !g_pObjPool[i].pFrame->bAlphaDeferred_130 )
          {
            if ( g_pObjPool[i].pFrame->pAttachedObj_20C )
            {
              SetLightEnableMask(g_pObjPool[i].bitLightEnables);
              g_pD3DDevice_4D6C78->SetRenderState(
                D3DRENDERSTATE_AMBIENT,
                g_pObjPool[i].nAmbient);
              if ( g_pObjPool[i].pFrame->bDisableFog_134 == 1 && g_dwFogEnable_4D6CF4 == 1
                || g_pObjPool[i].pFrame->fFogStart == g_pObjPool[i].pFrame->fFogEnd )
              {
                g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_FOGENABLE, 0);
              }
              else
              {
                g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_FOGENABLE, 1);
                g_pD3DDevice_4D6C78->SetRenderState(
                  D3DRENDERSTATE_FOGCOLOR,
                  g_pObjPool[i].pFrame->dwFogColor);
                g_pD3DDevice_4D6C78->SetRenderState(
                  D3DRENDERSTATE_FOGTABLESTART,
                  LODWORD(g_pObjPool[i].pFrame->fFogStart));
                g_pD3DDevice_4D6C78->SetRenderState(
                  D3DRENDERSTATE_FOGTABLEEND,
                  LODWORD(g_pObjPool[i].pFrame->fFogEnd));
              }
              for ( j = 0; j < 2; ++j )
              {
                if ( j )
                  g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_CULLMODE, 3);
                else
                  g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_CULLMODE, 2);
                g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
                g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_SRCBLEND, 5);
                g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_DESTBLEND, 6);
                g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZENABLE, 1);
                g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 0);
                g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZVISIBLE, 1);
                if ( pVertTrans->bForceAlphaPass_1CC == 1 || j )
                  HanaVert_DrawByType(g_pObjPool[i].pVert);
              }
              g_pObjPool[i].fNeedsDraw_48 = 0;
              g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_FOGENABLE, 1);
            }
          }
        }
      }
    }

    // PASS 3 glow/mask:
    for ( i = 0; i < g_nObjCount; ++i )
    {
      pVertGlow = g_pObjPool[i].pVert;
      if ( g_pObjPool[i].fNeedsDraw_48 )
      {
        g_pD3DDevice_4D6C78->SetTransform(
          D3DTRANSFORMSTATE_WORLD,
          (LPD3DMATRIX)&g_pObjPool[i].mat_0);
        if ( !g_pObjPool[i].pFrame->bAlphaDeferred_130
          && g_pObjPool[i].pFrame->pAttachedObj_20C
          && g_pObjPool[i].pVert->bAlphaPass2_1E8 )
        {
          g_pD3DDevice_4D6C78->SetTransform(
            D3DTRANSFORMSTATE_WORLD,
            (LPD3DMATRIX)&g_pObjPool[i].mat_0);
          g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_AMBIENT, 0xFFFFFF);
          g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_FOGENABLE, 0);
          SetLightEnableMask(0);
          for ( j = 0; j < 2; ++j )
          {
            if ( j )
              g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_CULLMODE, 3);
            else
              g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_CULLMODE, 2);
            if ( pVertGlow->bForceAlphaPass_1CC == 1 || j )
              UpdateVertTextureFromFrame(g_pObjPool[i].pVert, g_pObjPool[i].pFrame);
          }
          g_pObjPool[i].fNeedsDraw_48 = 0;
          g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_FOGENABLE,
            g_dwFogEnable_4D6CF4);
        }
      }
    }

    g_bObjBatchActive = 0;
    g_nObjCount = 0;
    g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZENABLE, 1);
    g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZWRITEENABLE, 1);
    g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ZVISIBLE, 1);
    g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_CULLMODE, 3);
    g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_AMBIENT, dwAmbientSaved);
  }
  else
  {
    g_bObjBatchActive = 0;
    g_nObjCount = 0;
    g_pCurMatObj = 0;
    g_pCurTexObj = 0;
  }
}

void register_InGameMenu_4799E2(int cfg) {
  if (cfg == 1) {
    DSBufferPlay = hook_DSBufferPlay;
    DoPeekMessages = hook_DoPeekMessages;
    GetMouseBtn_45A41B = hook_GetMouseBtn_45A41B;
    GetMouseXY_45A4D8 = hook_GetMouseXY_45A4D8;
    LoadBmpScaled_4203B3 = hook_LoadBmpScaled_4203B3;
    FlushD3DAndTouchSurface = hook_FlushD3DAndTouchSurface;
    CHanaSpriteT3F6__SetPos_414A5D = hook_CHanaSpriteT3F6__SetPos_414A5D;
    DrawSprite2D = hook_DrawSprite2D;
    LoadBmpWithMask_413A5E = hook_LoadBmpWithMask_413A5E;
    GetSurfaceWH = hook_GetSurfaceWH;
    CreateTextureFromSurfaceWithAlphaMask = hook_CreateTextureFromSurfaceWithAlphaMask;
    BltSurface = hook_BltSurface;
    CreateSurfaceWH = hook_CreateSurfaceWH;
    RecoverLostDevice = hook_RecoverLostDevice;
    PresentFrame = hook_PresentFrame;
    DrawSpriteAtRect = hook_DrawSpriteAtRect;
    HanaVert_DrawBatch = hook_HanaVert_DrawBatch;
    MainMenu_47DF0D = hook_MainMenu_47DF0D;
    InGameMenu_4799E2 = hook_InGameMenu_4799E2; // somehow make stack corrupts
  }
  else {
    hnh_Hook(0x481550, hook_DoPeekMessages, "DoPeekMessages_481550"); // [OK] 

  }

  if (cfg != 2) hnh_HookOff();
  hnh_Hook(0x4799E2, hook_InGameMenu_4799E2, "InGameMenu_4799E2"); // [OK] 

  hnh_Hook(0x40BE03, hook_RecoverLostDevice, "RecoverLostDevice_40BE03");
  hnh_Hook(0x414191, hook_DrawSprite2D, "DrawSprite2D_414191"); // [OK] 
  hnh_Hook(0x413A5E, hook_LoadBmpWithMask_413A5E, "LoadBmpWithMask_413A5E"); // [OK] 
  hnh_Hook(0x4203B3, hook_LoadBmpScaled_4203B3, "LoadBmpScaled_4203B3"); // [OK] 
  hnh_Hook(0x40CEEC, hook_HanaVert_DrawBatch, "HanaVert_DrawBatch_40CEEC"); // [OK]
  hnh_Hook(0x419D89, hook_BltSurface, "BltSurface_419D89"); // [OK] 
  hnh_Hook(0x418905, hook_CreateSurfaceWH, "CreateSurfaceWH_418905");   // [OK] 
  hnh_Hook(0x40BF01, hook_PresentFrame, "PresentFrame_40BF01"); // [OK] 
  hnh_Hook(0x419A1A, hook_GetSurfaceWH, "GetSurfaceWH_419A1A"); // [OK] 
  hnh_Hook(0x43EA05, hook_CreateTextureFromSurfaceWithAlphaMask, "CreateTextureFromSurfaceWithAlphaMask_43EA05"); // [OK] 

  hnh_Hook(0x47DF0D, hook_MainMenu_47DF0D, "MainMenu_47DF0D"); // [OK]
  hnh_Hook(0x423BAF, hook_DSBufferPlay, "DSBufferPlay_423BAF"); // [OK] 
  hnh_Hook(0x45A41B, hook_GetMouseBtn_45A41B, "GetMouseBtn_45A41B"); // [OK] 
  hnh_Hook(0x45A4D8, hook_GetMouseXY_45A4D8, "GetMouseXY_45A4D8"); // [OK] 
  hnh_Hook(0x414A5D, hook_CHanaSpriteT3F6__SetPos_414A5D, "CHanaSpriteT3F6__SetPos_414A5D"); // [OK] 
  hnh_Hook(0x43BF6F, hook_FlushD3DAndTouchSurface, "FlushD3DAndTouchSurface_43BF6F"); // [OK] 

  hnh_Hook(0x4147ED, hook_DrawSpriteAtRect, "DrawSpriteAtRect_4147ED"); // [OK]
 
  hnh_HookOn();
}
