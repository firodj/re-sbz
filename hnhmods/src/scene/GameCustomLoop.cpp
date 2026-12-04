#include "../core/dx7.hpp"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "console.hpp"
#include "../core/shared.hpp"
#include "../core/hnh_hook.hpp"
#include "hnh_intern.hpp"

#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_win32.h"

// === EXPERIMENT 1: render the otoko hero body ===
//
// Minimal custom scene loop, dispatched from WinMain_485CE0 like GameMainLoop.
// Loads the hero pair (otoko\otoko.sek + .odf, same as PlayExploring/PlayHunting),
// parks it in front of an aimed camera, and plays the idle timeline (SEK item 1)
// until ESC. Render skeleton copied from the scene players:
// UpdateAnim -> MtxStackStartMultLocal -> Clear(3) -> BeginScene ->
// HanaFrame_Draw + HanaVert_DrawBatch -> PresentFrame.
//
// === EXPERIMENT 2: orbit camera ===
//
// Hold LMB and drag to orbit around the hero's mid-body; arrow Up/Down zooms.
// NOTE: the otoko rig hangs DOWNWARD from its frame origin (the origin sits at
// the top of the ~16-unit body), so the orbit target is BELOW y=0 - aiming at
// y=+8 renders empty sky. Initial state: dist 25, pitch +0.37 -> eye near
// (0, 1, 1.8) aiming down-forward, i.e. the proven visible framing.
//
// === EXPERIMENT 3: live timeline switching ===
//
// Number keys 0..9 hard-cut the hero SEK timeline item (SekBody__UpdateTo).
// Caution: item slots that are empty in otoko.sek zero the step count, so the
// play-rate recompute divides by zero - the clock NaNs and the pose freezes.

/**
 THE ISSUE ON RELATED VERTEX BUFFER ERROR AND DXWRAPPER

 In a DX7-to-DX9 wrapper using D3DXContext (from the legacy DirectX 7 utility library d3dx.h), a vertex buffer error occurs if the primary buffer is never blitted before UpdateFrame
 because the wrapper relies on the primary surface blit or flip call to lazily initialize, bind, or synchronize the underlying Direct3D 9 device state and swap chain.
 Without that initial blit, UpdateFrame attempts to lock, draw, or flush vertex buffers against an uninitialized or out-of-sync rendering pipeline.

 Root Causes in DX7-to-DX9 Wrappers

 * Lazy Device and Swap Chain Initialization. Many DX7 wrappers (such as dgVoodoo2 or dxwrapper) defer creating or resetting the underlying IDirect3DDevice9 until the application attempts to present a frame. 
   When IDirectDrawSurface7::Blt or Flip is skipped on the primary surface, the D3D9 device remains unready when ID3DXContext::UpdateFrame executes.
 * Implicit BeginScene and EndScene Tracking. In DirectX 7, D3DXContext manages the frame lifecycle internally. Wrappers often hook primary surface blits to trigger IDirect3DDevice9::EndScene() and Present(),
   then reset state for the next BeginScene(). Skipping the blit breaks this state machine, causing subsequent vertex buffer operations (Lock or DrawPrimitive) to fail with invalid call errors (D3DERR_INVALIDCALL).
 * Surface-to-Texture Synchronization. DX7 games frequently render 2D elements via DirectDraw blits to the primary or back buffer before 3D geometry is drawn.
   Wrappers intercept the primary blit to upload system-memory surface changes into D3D9 textures and set up stream sources. If the blit never happens, the wrapper's internal vertex buffer used for screen-space quads
   or transformed vertices may remain unallocated or locked.
 * Viewport and Render Target Binding. ID3DXContext::UpdateFrame expects a valid render target matching the primary surface dimensions.
   Wrappers typically bind the D3D9 back buffer as the active render target during the first primary surface operation.

 How to Fix or Work Around It

 * Trigger a Dummy Primary Blit. Perform a 1x1 transparent or color-keyed Blt (or BltFast) to the primary surface during initialization before entering your UpdateFrame loop.
   This forces the wrapper to complete its D3D9 device setup.
 * Call Clear Before UpdateFrame. Explicitly call ID3DXContext::Clear before your first UpdateFrame. This often forces the wrapper to validate the render target and initialize internal state buffers.
 * Verify Wrapper Configuration. If you are using an existing wrapper rather than writing your own, check its configuration file (such as dxwrapper.ini or dgVoodoo.conf) for options like ForceDirect3D9On12, 
   DdrawUseNativeResolution, or forced flip/blit emulation modes that bypass lazy initialization.

*/
static CSekBody *s_pHeroBody = NULL;

// frame selected in the SCENE TREE, shown in the Frame Inspector window.
// Cleared on every (re)load - the old frame tree is freed on a swap.
static CHanaFrameT3EC_S354 *s_pSelectedFrame = NULL;

// animation channel selected in the ANIMATION INSPECTOR window (one
// CHanaAnimT3F0 per animated frame). Cleared with the frame selection -
// the channel array is owned by the body's animset, freed on a swap.
static CHanaAnimT3F0_S240 *s_pSelChannel = NULL;

// placement constants (world units; the ~16-unit body hangs BELOW the frame
// origin, cf. g_fHitY_4C6F48, so the orbit target is at negative Y)
#define CUSTOM_HERO_Z   25.0f
static float s_fTargetY = 0.0f;        // orbit target height (UI slider)

// === EXPERIMENT 5: character chooser ===
// Loadable body pairs (dir 1005): the hero, the 12 duel foes (arrDuelEntries)
// and the 10 assault-mode girls (arrModeBodyNames). Foe/girl SEKs carry the
// duel/act timelines, so the ANIMATION browser shows each one's real items.
static const struct
{
  const char *szName;
  const char *szPair;                   // base path: %s.sek + %s.odf
} s_arrChars[] = {
  { "otoko (hero)", "otoko\\otoko" },
  { "foe o2a",      "run\\o2\\o2a" }, { "foe o2b", "run\\o2\\o2b" },
  { "foe o5a",      "run\\o5\\o5a" }, { "foe o5b", "run\\o5\\o5b" },
  { "foe o4a",      "run\\o4\\o4a" }, { "foe o4b", "run\\o4\\o4b" },
  { "foe o3a",      "run\\o3\\o3a" }, { "foe o3b", "run\\o3\\o3b" },
  { "foe o3c",      "run\\o3\\o3c" },
  { "foe o1a",      "run\\o1\\o1a" }, { "foe o1b", "run\\o1\\o1b" },
  { "foe o1c",      "run\\o1\\o1c" },
  { "girl hh02_01", "h\\h02\\hh02_01" }, { "girl hh02_02", "h\\h02\\hh02_02" },
  { "girl hh05_01", "h\\h05\\hh05_01" }, { "girl hh05_02", "h\\h05\\hh05_02" },
  { "girl hh04_01", "h\\h04\\hh04_01" }, { "girl hh04_02", "h\\h04\\hh04_02" },
  { "girl hh03_01", "h\\h03\\hh03_01" }, { "girl hh03_02", "h\\h03\\hh03_02" },
  { "girl hh01_01", "h\\h01\\hh01_01" }, { "girl hh01_02", "h\\h01\\hh01_02" },
};
static int s_nCharSel = 0;

// orbit state (spherical around the target at (0, CUSTOM_TARGET_Y, CUSTOM_HERO_Z))
static float s_fCamYaw = 0.0f;          // radians, 0 = eye on the -Z side
static float s_fCamPitch = 0.37f;       // eye above the target, aiming down
static float s_fCamDist = 25.0f;        // eye ~ (0, 1.1, 1.8)

// input plumbing: ImGui capture state + wheel from the previous frame, so the
// pre-render input pass can gate itself against the menu overlay
static bool  s_bWantMouse = false;
static bool  s_bWantKbd   = false;
static float s_fWheelDelta = 0.0f;

// manual camera mode: free eye / look-at / up driven by the UI. While in
// orbit mode these are refreshed every frame from the orbit state, so
// switching to manual starts exactly where the camera currently is.
static bool  s_bManualCam = false;
static float s_fEye[3] = { 0.0f, 1.1f, 1.8f };
static float s_fAt[3]  = { 0.0f, 0.0f, 25.0f };
static float s_fUp[3]  = { 0.0f, 1.0f, 0.0f };

static CHanaFrameT3EC_S354 *HeroFrame(void)
{
  return s_pHeroBody ? s_pHeroBody->pSekHeader_220->pFrameT3EC : NULL;
}

// the body's animset: every channel (frame anims, material anims, sound/
// morph triggers) the SEK timeline drives through SetTime_403D61
static CHanaAnimSetT3F1_S150 *HeroAnimSet(void)
{
  return s_pHeroBody ? s_pHeroBody->pSekHeader_220->pAnimSetT3F1 : NULL;
}

// re-place the camera: orbit (spherical around the target) or manual
// (free eye / look-at / up from the UI). The orbit branch keeps the manual
// values in sync, so a mode switch is seamless.
static void UpdateOrbitCamera(void)
{
  if ( s_bManualCam )
  {
    float fDx = s_fAt[0] - s_fEye[0];
    float fDy = s_fAt[1] - s_fEye[1];
    float fDz = s_fAt[2] - s_fEye[2];
    float fLen = sqrtf(fDx * fDx + fDy * fDy + fDz * fDz);
    float fUpLen = sqrtf(s_fUp[0] * s_fUp[0] + s_fUp[1] * s_fUp[1]
                         + s_fUp[2] * s_fUp[2]);

    SetFramePosRel_4069DD(g_pCameraFrame,
                          (CHanaFrameT3EC_S354 *)g_pSceneFrame,
                          s_fEye[0], s_fEye[1], s_fEye[2]);
    if ( fLen >= 0.0001f && fUpLen >= 0.0001f )
      UpdateBoneLookAtTransform(g_pCameraFrame,
                                (CHanaFrameT3EC_S354 *)g_pSceneFrame,
                                fDx / fLen, fDy / fLen, fDz / fLen,
                                s_fUp[0] / fUpLen, s_fUp[1] / fUpLen,
                                s_fUp[2] / fUpLen);
    return;
  }

  const float fTx = 0.0f;
  const float fTy = s_fTargetY;
  const float fTz = CUSTOM_HERO_Z;

  float fCosPitch = cosf(s_fCamPitch);
  float fX = fTx + s_fCamDist * sinf(s_fCamYaw) * fCosPitch;
  float fY = fTy + s_fCamDist * sinf(s_fCamPitch);
  float fZ = fTz - s_fCamDist * cosf(s_fCamYaw) * fCosPitch;

  // look direction = normalized (target - eye)
  float fDx = fTx - fX, fDy = fTy - fY, fDz = fTz - fZ;
  float fLen = sqrtf(fDx * fDx + fDy * fDy + fDz * fDz);
  if ( fLen < 0.0001f )
    return;

  // keep the manual-mode sliders in sync with the live orbit camera
  s_fEye[0] = fX;  s_fEye[1] = fY;  s_fEye[2] = fZ;
  s_fAt[0] = fTx;  s_fAt[1] = fTy;  s_fAt[2] = fTz;

  SetFramePosRel_4069DD(g_pCameraFrame, (CHanaFrameT3EC_S354 *)g_pSceneFrame,
                        fX, fY, fZ);
  UpdateBoneLookAtTransform(g_pCameraFrame, (CHanaFrameT3EC_S354 *)g_pSceneFrame,
                            fDx / fLen, fDy / fLen, fDz / fLen,
                            0.0f, 1.0f, 0.0f);
}

static BOOL GameCustomSetup(void)
{
  char szSekPath[256];
  char szOdfPath[256];

  // character body pair (see s_arrChars), resolved through the ODF dir (1005)
  wsprintfA(szSekPath, "%s.sek", s_arrChars[s_nCharSel].szPair);
  CHanaObj__GetRealPath_486D9A(szSekPath, 1005);
  wsprintfA(szOdfPath, "%s.odf", s_arrChars[s_nCharSel].szPair);
  CHanaObj__GetRealPath_486D9A(szOdfPath, 1005);
  if ( !LoadSekAndOdf_4445DD(szSekPath, szOdfPath, &s_pHeroBody) )
  {
    DebugLog("[HNH][Custom] error LoadSekAndOdf %s\n", s_arrChars[s_nCharSel].szPair);
    return FALSE;
  }

  // park the hero in front of the origin, facing back towards the camera
  // (corrected: the rig's face-the-camera direction is +Z here)
  SetFramePosRel_4069DD(HeroFrame(), (CHanaFrameT3EC_S354 *)g_pSceneFrame,
                        0.0f, 0.0f, CUSTOM_HERO_Z);
  UpdateBoneLookAtTransform(HeroFrame(), (CHanaFrameT3EC_S354 *)g_pSceneFrame,
                            0.0f, 0.0f, +1.0f, 0.0f, 1.0f, 0.0f);

  // the orbit camera owns placement from here on (first call below frames the
  // corrected static view); the view matrix is rebuilt from this frame's world
  // pose on every HanaFrame_Draw
  UpdateOrbitCamera();

  // widen the boot FOV (0.5 rad crops a 16-unit body at this distance);
  // 0.9 rad fits it fully at dist 25 (visible height ~19 units)
  SetProjectionFov_40DCA3(0.9f);

  // idle timeline (the duel round-start pose) + sane time base + menu cursor
  CHanaFrameT3EC_S354 *pMosaic = FindFrameByName_47E999(s_pHeroBody->pSekHeader_220->pFrameT3EC, "NULL_MOSAIC");
  if (pMosaic) pMosaic->bAlphaDeferred_130 = 1;

  CSekBody__PlayAnim_40179D(s_pHeroBody, 1);
  FrameTimer_BeginFrame();
  RestartInputThread(2);

  // the previous tree is gone after a swap/reload - drop the stale selection
  s_pSelectedFrame = NULL;
  s_pSelChannel = NULL;

  return TRUE;
}

static void ShowWarning() {
  char szPathBuf[152];

  // --- one-time intro ----------------------------------------------------
  // war.bmp splash stretched over the primary surface (640x480 design
  // resolution, scaled to the current mode).
  wsprintfA(szPathBuf, "war.bmp");                  // aWarBmp @0x4C72F8
  CHanaObj__GetRealPath_486D9A(szPathBuf, 1007);    // 1007 = GRP dir
  LPDIRECTDRAWSURFACE7 pWarSurface = GetSurfaceFromBmp_419DE5(szPathBuf);
  if (pWarSurface)
  {
    RECT rc;
    SetRect(&rc, 0, 0, ConvertFrom640AsInt(640), ConvertFrom640AsInt(480));
    g_pPrimaryBuffer_4D6C88->Blt(&rc, pWarSurface, NULL, DDBLT_WAIT, NULL);
    pWarSurface->Release();
  }
}

// experiment 2 input: LMB-drag orbit + arrow-key zoom
static void HandleOrbitInput(float fDeltaTime)
{
  static DWORD s_dwPrevX = 0;
  static DWORD s_dwPrevY = 0;
  static BOOL s_bHavePrev = FALSE;

  WORD wBtn = 0;
  DWORD dwX = 0, dwY = 0;
  GetMouseBtn_45A41B(&wBtn);
  GetMouseXY_45A4D8(&dwX, &dwY);

  if ( s_bHavePrev && (wBtn & 1) )                     // LMB held: orbit
  {

    s_fCamYaw += ((float)(LONG)dwX - (LONG)s_dwPrevX) * 0.005f;
    s_fCamPitch -= ((float)(LONG)dwY - (LONG)s_dwPrevY) * 0.005f;
    // full sphere around the body: top and under views. Capped short of
    // +-90 deg because the look-at up-vector cross degenerates at the pole.
    if ( s_fCamPitch > 1.45f )
      s_fCamPitch = 1.45f;                             // ~83 deg above: top view
    if ( s_fCamPitch < -1.45f )
      s_fCamPitch = -1.45f;                            // ~83 deg below: under view

  }
  s_dwPrevX = dwX;
  s_dwPrevY = dwY;
  s_bHavePrev = TRUE;

  if ( GetAsyncKeyState(VK_UP) & 0x8000 )              // zoom in/out
    s_fCamDist -= 1.0f * fDeltaTime;
  if ( GetAsyncKeyState(VK_DOWN) & 0x8000 )
    s_fCamDist += 1.0f * fDeltaTime;
  if ( s_fWheelDelta != 0.0f )                         // mouse wheel zoom
  {
    s_fCamDist -= s_fWheelDelta * 4.0f;
    s_fWheelDelta = 0.0f;
  }
  if ( s_fCamDist < 12.0f )
    s_fCamDist = 12.0f;
  if ( s_fCamDist > 80.0f )
    s_fCamDist = 80.0f;
}


// === EXPERIMENT 4: scene-frame hierarchy in ImGui ===
//
// Walks g_pSceneFrame's child tree (CHanaNode lists) and shows every frame:
// name, local/world translation, flags, the attached object (by dwType tag),
// its light/anim hooks, and recursive children. Node identity is the frame
// pointer (names repeat), so each node is PushID'ed before TreeNode.

static const char *TypeNameFromTag(int dwType)
{
  switch ( dwType )
  {
    case 0x3EA: return "Vert";
    case 0x3EB: return "Texture";
    case 0x3EC: return "Frame";
    case 0x3ED: return "FrameArray";
    case 0x3EE: return "Mate";
    case 0x3EF: return "Light";
    case 0x3F0: return "Anim";
    case 0x3F1: return "AnimSet";
    case 0x3F2: return "TexCoord";
    case 0x3F3: return "TexAnim";
    case 0x3F4: return "TexAnimSet";
    case 0x3F5: return "Mesh";
    case 0x3F6: return "Sprite";
    case 0x3F7: return "MateAnim";
    case 0x3F8: return "MateAnimSet";
    case 0x3F9: return "LightAnim";
    case 0x3FA: return "LightAnimSet";
    case 0x457: return "Morp";
    case 0x458: return "Scene";
    default:     return "?";
  }
}

static void DrawAttachedObject(CHanaBase_S130 *pObj)
{
  if ( !pObj )
    return;

  ImGui::PushID((const void *)pObj);
  const char *szName = pObj->szName_8[0] ? pObj->szName_8 : "(unnamed)";
  if ( ImGui::TreeNode("obj", "obj: %s [%s T3%X/T4%X] x%d",
                       szName, TypeNameFromTag(pObj->dwType),
                       pObj->dwType & 0xFFF, pObj->dwType >> 12,
                       pObj->nCount_12C) )
  {
    switch ( pObj->dwType )
    {
      case 0x3EA:                                       // vertex buffer
      {
        CHanaVertT3EA_S1FC *pVert = (CHanaVertT3EA_S1FC *)pObj;
        ImGui::Text("verts=%lu indices=%lu prim=%d",
                    pVert->dwNumVertices_134, pVert->dwNumIndices_140,
                    pVert->nPrimType_154[1]);
        break;
      }
      case 0x3F5:                                       // mesh
        ImGui::Text("vert objects=%d",
                    ((CHanaMeshT3F5_S138 *)pObj)->nCountVertT3EA_130);
        break;
      case 0x457:                                       // morph (vertex anim)
      {
        CHanaMorpT457_S40C *pMorp = (CHanaMorpT457_S40C *)pObj;
        // live param: HanaMorp_ApplyTree blends the mesh at fMorpParam_130
        // (HanaMorpT457_Interp) on every HanaFrame_Draw, and Animate() writes
        // the same value right back while no ease/time tween is armed - so
        // dragging steers the morph directly until the SEK timeline drives it.
        ImGui::DragFloat("morp param", &pMorp->fMorpParam_130, 1.0f, 0.0f,
                         1000.0f, "%.1f");
        ImGui::TextDisabled("mesh verts=%u subs=%u ease en=%d %d..%d time state=%d %d..%d",
                            pMorp->nCountVertT3EA_138, pMorp->nCount_344,
                            pMorp->dwEaseEnabled_358, pMorp->nEaseFrom_35C,
                            pMorp->nEaseTo_360, pMorp->nTimeState_36C,
                            pMorp->nTimeFrom_370, pMorp->nTimeTo_374);

        // sub-objects: each blends a source vert set into this morp's mesh;
        // click a row to select its target frame (pFrame_118) in the inspector
        for ( unsigned int i = 0; i < pMorp->nCount_344 && i < 64; ++i )
        {
          CHanaSubObj_S120 *pSub = pMorp->arrSubObj_144[i].pSubObj_0;
          if ( !pSub )
            continue;
          const char *szFrame = pSub->pFrame_118 && pSub->pFrame_118->szName_8[0]
                              ? pSub->pFrame_118->szName_8
                              : "?";
          char szSub[160];
          snprintf(szSub, sizeof(szSub), "sub%02u %-16.16s -> %-12.12s keys=%d",
                   i, pSub->szName_18[0] ? pSub->szName_18 : "-",
                   szFrame, pSub->nCountS2C_0);
          if ( ImGui::Selectable(szSub) && pSub->pFrame_118 )
            s_pSelectedFrame = pSub->pFrame_118;
        }
        break;
      }
      default:
        break;
    }
    ImGui::TreePop();
  }
  ImGui::PopID();
}

// show/hide: sets bAlphaDeferred_130 (the engine's own hide flag, the same
// one the duel camera and wana reveal use) on the frame and its whole subtree
static void SetFrameHiddenRecursive(CHanaFrameT3EC_S354 *pFrame, int bHidden)
{
  pFrame->bAlphaDeferred_130 = bHidden;
  CHanaNode *pNode = pFrame->pFirstChildNode;
  for ( unsigned int i = 0; i < pFrame->nCountChild && pNode; ++i )
  {
    SetFrameHiddenRecursive(pNode->pData, bHidden);
    pNode = pNode->pNext;
  }
}

// reverse lookup: which frame in the scene tree attaches this object directly
// (pAttachedObj_20C)? Frames themselves are returned by identity instead.
static CHanaFrameT3EC_S354 *FrameOwningObj(CHanaFrameT3EC_S354 *pRoot, void *pObj)
{
  if ( !pRoot )
    return NULL;
  if ( (void *)pRoot == pObj )
    return pRoot;
  if ( (void *)pRoot->pAttachedObj_20C == pObj )
    return pRoot;
  CHanaNode *pNode = pRoot->pFirstChildNode;
  for ( unsigned int i = 0; i < pRoot->nCountChild && pNode; ++i )
  {
    CHanaFrameT3EC_S354 *pHit = FrameOwningObj(pNode->pData, pObj);
    if ( pHit )
      return pHit;
    pNode = pNode->pNext;
  }
  return NULL;
}

static void DrawFrameNode(CHanaFrameT3EC_S354 *pFrame)
{
  if ( !pFrame )
    return;

  ImGui::PushID((const void *)pFrame);
  const char *szName = pFrame->szName_8[0] ? pFrame->szName_8 : "(unnamed)";
  const char *szTag = "Frame";
  if ( pFrame == g_pCameraFrame )
    szTag = "CAMERA";
  else if ( pFrame == g_pLightFrame )
    szTag = "LIGHT";

  // click on the row selects the frame for the inspector; the arrow (or a
  // double click) expands - single clicks on the label never toggle
  ImGuiTreeNodeFlags nodeFlags = ImGuiTreeNodeFlags_OpenOnArrow
                               | ImGuiTreeNodeFlags_OpenOnDoubleClick;
  if ( pFrame == s_pSelectedFrame )
    nodeFlags |= ImGuiTreeNodeFlags_Selected;

  // attached-object tag, so frames carrying a Morp/Mesh/Vert stand out in the
  // tree (the engine's own "has morp" test is dwType == 0x457 on this pointer)
  char szObjTag[24] = "";
  if ( pFrame->pAttachedObj_20C )
    snprintf(szObjTag, sizeof(szObjTag), " obj=%s",
             TypeNameFromTag(pFrame->pAttachedObj_20C->dwType & 0xFFF));

  bool bOpen = ImGui::TreeNodeEx("frame", nodeFlags, "%s [%s]%s +%d ch",
                                 szName, szTag, szObjTag,
                                 pFrame->nCountChild) != 0;
  if ( ImGui::IsItemClicked() )
    s_pSelectedFrame = pFrame;

  if ( bOpen )
  {
    CHanaNode *pNode = pFrame->pFirstChildNode;
    for ( unsigned int i = 0; i < pFrame->nCountChild && pNode; ++i )
    {
      DrawFrameNode(pNode->pData);
      pNode = pNode->pNext;
    }
    ImGui::TreePop();
  }
  ImGui::PopID();
}

// frame inspector - separate window on the right side of the screen, fed by
// the SCENE TREE selection. Holds the per-frame details that used to render
// inline in the tree nodes.
static void DrawFrameInspector(void)
{
  ImGuiIO &io = ImGui::GetIO();
  ImGui::SetNextWindowSize(ImVec2(400.0f, 500.0f), ImGuiCond_FirstUseEver);
  ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - 410.0f, 25.0f),
                          ImGuiCond_FirstUseEver);

  if ( !ImGui::Begin("Frame Inspector") )
  {
    ImGui::End();
    return;
  }

  CHanaFrameT3EC_S354 *pFrame = s_pSelectedFrame;
  if ( !pFrame )
  {
    ImGui::TextDisabled("(click a frame row in SCENE TREE)");
    ImGui::End();
    return;
  }

  const char *szName = pFrame->szName_8[0] ? pFrame->szName_8 : "(unnamed)";
  const char *szTag = "Frame";
  if ( pFrame == g_pCameraFrame )
    szTag = "CAMERA";
  else if ( pFrame == g_pLightFrame )
    szTag = "LIGHT";

  ImGui::Text("%s  [%s]  +%d children", szName, szTag, pFrame->nCountChild);
  ImGui::Separator();

  // show/hide toggle (same recursive hide as the tree row checkbox)
  bool bVisible = pFrame->bAlphaDeferred_130 == 0;
  if ( ImGui::Checkbox("show (subtree)", &bVisible) )
    SetFrameHiddenRecursive(pFrame, bVisible ? 0 : 1);

  ImGui::Text("local (%.2f, %.2f, %.2f)", pFrame->matLocal_138._41,
              pFrame->matLocal_138._42, pFrame->matLocal_138._43);
  ImGui::Text("world (%.2f, %.2f, %.2f)", pFrame->matWorld_178._41,
              pFrame->matWorld_178._42, pFrame->matWorld_178._43);
  ImGui::TextDisabled("flags:%s%s%s%s",
                      pFrame->bAlphaDeferred_130 ? " HIDE" : "",
                      pFrame->bUpdateBone_218    ? " BONE" : "",
                      pFrame->bHasLight_214      ? " HASLIGHT" : "",
                      pFrame->bDisableFog_134    ? " NOFOG" : ""
  );
  ImGui::Separator();

  DrawAttachedObject((CHanaBase_S130 *)pFrame->pAttachedObj_20C);

  if ( pFrame->pHanaLight_210 )
    ImGui::TextDisabled("light idx=%d type=%d",
                        pFrame->pHanaLight_210->dwLightIndex_130,
                        (int)pFrame->pHanaLight_210->d3dLight_134.dltType);
  if ( pFrame->pHanaAnim_2C0 )
    ImGui::TextDisabled("anim: %s",
                        ((CHanaBase_S130 *)pFrame->pHanaAnim_2C0)->szName_8[0]
                            ? ((CHanaBase_S130 *)pFrame->pHanaAnim_2C0)->szName_8
                            : "(unnamed)");

  ImGui::End();
}

static void DrawSceneTree(void)
{
  if ( !g_pSceneFrame )
  {
    ImGui::Text("(no scene frame)");
    return;
  }
  DrawFrameNode((CHanaFrameT3EC_S354 *)g_pSceneFrame);
}

// === EXPERIMENT 6: g_pObjectTable browser ===
//
// The engine's name-keyed object registry (D3DInit allocates 256-slot pages
// and grows on demand): every New*/Attach registers { name, obj, dwType }.
// Freed slots keep their index but blank the name, so empty names are holes.
// Clicking a row resolves the object to a frame for the Frame Inspector -
// frames by identity, attached objects (e.g. a Morp) via a scene-tree walk -
// which is the reverse direction of the tree's "obj=" tags.

// case-insensitive substring match; szFilterLower is a pre-lowercased copy
static bool NameMatchesFilter(const char *szName, const char *szFilterLower)
{
  if ( !szFilterLower[0] )
    return true;
  for ( const char *p = szName; *p; ++p )
  {
    const char *a = p;
    const char *b = szFilterLower;
    while ( *a && *b && tolower((unsigned char)*a) == *b )
    {
      ++a;
      ++b;
    }
    if ( !*b )
      return true;
  }
  return false;
}

static void DrawObjectTableUI(void)
{
  static char s_szFilter[64] = "";

  if ( !g_pObjectTable )
  {
    ImGui::TextDisabled("(no object table)");
    return;
  }

  ImGui::Text("registry: %d / %d slots", g_nObjectTableCount,
              g_nObjectTableCapacity_4B009C);

  // pre-lowercase the filter once so row matching stays a plain compare
  char szFilterLower[64];
  for ( int j = 0; j < (int)sizeof(szFilterLower); ++j )
    szFilterLower[j] = (char)tolower((unsigned char)s_szFilter[j]);
  ImGui::InputTextWithHint("##objfilter", "filter by name", s_szFilter,
                           sizeof(s_szFilter));

  ImGui::BeginChild("##objlist", ImVec2(0.0f, 200.0f), true);
  for ( int i = 0; i < g_nObjectTableCount; ++i )
  {
    CObjItemRef_S208 *pRef = &g_pObjectTable[i];
    if ( !pRef->szName_0[0] )                       // freed slot
      continue;
    if ( !NameMatchesFilter(pRef->szName_0, szFilterLower) )
      continue;

    char szLabel[96];
    snprintf(szLabel, sizeof(szLabel), "%3d %-28.28s %-8.8s", i,
             pRef->szName_0, TypeNameFromTag(pRef->dwObjType_204 & 0xFFF));
    if ( ImGui::Selectable(szLabel) && pRef->pObj_200 )
    {
      CHanaFrameT3EC_S354 *pHit = NULL;
      if ( (pRef->dwObjType_204 & 0xFFF) == 0x3EC )   // frames select directly
        pHit = (CHanaFrameT3EC_S354 *)pRef->pObj_200;
      else
        pHit = FrameOwningObj((CHanaFrameT3EC_S354 *)g_pSceneFrame,
                              pRef->pObj_200);
      if ( pHit )
        s_pSelectedFrame = pHit;
    }
  }
  ImGui::EndChild();
}

// === EXPERIMENT 7: animation inspector window ===
//
// The hero's whole CHanaAnimSetT3F1 (SEK header -> pAnimSetT3F1) in one
// window. The SEK timeline drives it through CHanaAnimSetT3F1__SetTime:
// that call stores the live set time (field_130), advances every channel
// (refsAnimT3F0_138 via InterpolateHanaAnimFrame, which also refreshes each
// channel's live interpolated pose in keyCur_14C), applies the material
// anims, and fires the sound/morph trigger windows.
//
// Sections: the channel list (one CHanaAnimT3F0 per animated frame - name,
// target frame, kind, key count, duration), the raw keyframes of the
// selected channel (time + pos/scale/quat + per-key channel flags), the
// material anims (T3F7 linked color keys) and the sound/morph triggers.
// Clicking a channel or trigger also selects its frame in the inspector.

// one raw keyframe row: time, keyed channels (P/S/R flags), then the values.
// bCurrent highlights the pair the live interpolator is blending between.
static void DrawAnimKeyRow(int nIdx, const CHanaAnimKeyT3F0_S78 *pKey,
                           bool bCurrent)
{
  char szCh[4] = "";
  if ( pKey->bKeyPos )
    strcat(szCh, "P");
  if ( pKey->bKeyScale )
    strcat(szCh, "S");
  if ( pKey->bKeyRot )
    strcat(szCh, "R");

  char szRow[160];
  snprintf(szRow, sizeof(szRow),
           "%2d t=%7.2f [%s] p(%7.2f,%7.2f,%7.2f) s(%5.2f,%5.2f,%5.2f)"
           " q(%+.3f,%+.3f,%+.3f,%+.3f)",
           nIdx, pKey->fTime, szCh,
           pKey->fPosX, pKey->fPosY, pKey->fPosZ,
           pKey->fScaleX, pKey->fScaleY, pKey->fScaleZ,
           pKey->quatRot.x, pKey->quatRot.y,
           pKey->quatRot.z, pKey->quatRot.w);
  if ( bCurrent )
    ImGui::TextColored(ImVec4(1.0f, 1.0f, 0.35f, 1.0f), "%s", szRow);
  else
    ImGui::TextUnformatted(szRow);
}

static void DrawAnimationInspector(void)
{
  static char s_szFilter[64] = "";
  static bool s_bSelFrameOnly = false;

  ImGuiIO &io = ImGui::GetIO();
  ImGui::SetNextWindowSize(ImVec2(420.0f, 560.0f), ImGuiCond_FirstUseEver);
  // left of the Frame Inspector, right of the menu - clamped for narrow modes
  float fX = io.DisplaySize.x - 840.0f;
  if ( fX < 480.0f )
    fX = 480.0f;
  ImGui::SetNextWindowPos(ImVec2(fX, 25.0f), ImGuiCond_FirstUseEver);

  if ( !ImGui::Begin("Animation Inspector") )
  {
    ImGui::End();
    return;
  }

  CHanaAnimSetT3F1_S150 *pSet = HeroAnimSet();
  if ( !pSet )
  {
    ImGui::TextDisabled("(no body loaded)");
    ImGui::End();
    return;
  }

  // === NOW PLAYING: live state of the SEK item on the clock ===
  // Re-read every frame: the item clock, the step/loop counters UpdateAnim
  // advances, the crossfade, and which trigger windows the SetTime pass is
  // currently inside.
  CSekItem *pItem = &s_pHeroBody->items_250[s_pHeroBody->nCurItem_200];
  char szNext[32] = "";
  if ( pItem->bAutoNext_70 )
    snprintf(szNext, sizeof(szNext), "  next=%d", pItem->nNextItem_74);

  ImGui::Text("NOW PLAYING  item %d '%s'  %s%s",
              s_pHeroBody->nCurItem_200,
              pItem->szName_4[0] ? pItem->szName_4 : "-",
              pItem->nMode_0 == 1 ? "LOOP" : "1SHT",
              s_pHeroBody->bDisabled_24C ? "  (body disabled)" : "");

  // progress through the item's [start,end] anim window. Guarded: an empty
  // slot zeroes the step count and the rate recompute NaNs the clock (cf.
  // the experiment 3 note at the top of this file)
  float fLen = pItem->fEndTime_58 - pItem->fStartTime_54;
  float fProg = fLen > 0.0001f
              ? (pItem->fCurTime_60 - pItem->fStartTime_54) / fLen
              : 0.0f;
  if ( !(fProg >= 0.0f && fProg <= 1.0f) )    // NaN or out of range
    fProg = 0.0f;
  char szBar[96];
  snprintf(szBar, sizeof(szBar), "t=%.2f / %.2f..%.2f", pItem->fCurTime_60,
           pItem->fStartTime_54, pItem->fEndTime_58);
  ImGui::ProgressBar(fProg, ImVec2(0.0f, 0.0f), szBar);

  ImGui::TextDisabled("step %d/%d  loops=%d  rate=%.2f  blend=%.2f (req %.2f)"
                      "%s%s",
                      pItem->nCurStep_44, pItem->nEndStep_50,
                      pItem->nLoopCount_64, pItem->fPlayRate_5C,
                      s_pHeroBody->fBlendWeight_224,
                      s_pHeroBody->fBlendReq_21C,
                      pItem->bNoBlend_7C ? "  noblend" : "", szNext);

  // animset side: field_130 is the live clock of the last SetTime pass, and
  // the trigger count is how many sound/morph windows contain it right now
  int nTrigOn = 0;
  for ( unsigned int i = 0; i < pSet->nCount_148; ++i )
    if ( pSet->field_130 >= pSet->arrSounds_14C[i].fPlayStart_104
      && pSet->field_130 <= pSet->arrSounds_14C[i].fPlayEnd_108 )
      ++nTrigOn;
  ImGui::TextDisabled("set '%s' t=%.2f  channels=%d matAnims=%u"
                      " snd/morph=%u (on=%d)",
                      pSet->szName_8[0] ? pSet->szName_8 : "-",
                      pSet->field_130, pSet->nAnimCount_134,
                      pSet->nManmCount_140, pSet->nCount_148, nTrigOn);
  ImGui::Separator();

  // filter matches the anim name OR the target frame name
  char szFilterLower[64];
  for ( int j = 0; j < (int)sizeof(szFilterLower); ++j )
    szFilterLower[j] = (char)tolower((unsigned char)s_szFilter[j]);
  ImGui::InputTextWithHint("##chanfilter", "filter anim/frame name", s_szFilter,
                           sizeof(s_szFilter));
  ImGui::SameLine();
  ImGui::Checkbox("sel frame", &s_bSelFrameOnly);

  ImGui::BeginChild("##chanlist", ImVec2(0.0f, 170.0f), true);
  for ( int i = 0; i < pSet->nAnimCount_134; ++i )
  {
    CHanaAnimT3F0_S240 *pAnim = pSet->refsAnimT3F0_138[i];
    if ( !pAnim )
      continue;
    const char *szAnim = pAnim->szName_8[0] ? pAnim->szName_8 : "-";
    const char *szFrame = pAnim->pHanaFram_130
                              && pAnim->pHanaFram_130->szName_8[0]
                          ? pAnim->pHanaFram_130->szName_8
                          : "-";
    if ( s_bSelFrameOnly && s_pSelectedFrame
         && pAnim->pHanaFram_130 != s_pSelectedFrame )
      continue;
    if ( s_szFilter[0] && !NameMatchesFilter(szAnim, szFilterLower)
         && !NameMatchesFilter(szFrame, szFilterLower) )
      continue;

    // keyed-channel union across all keys = "what kind" of anim this is
    char szKind[4] = "";
    int bPos = 0, bScl = 0, bRot = 0;
    for ( int k = 0; k < pAnim->nKeyCount_138 && pAnim->arrKeys_13C; ++k )
    {
      bPos |= pAnim->arrKeys_13C[k].bKeyPos;
      bScl |= pAnim->arrKeys_13C[k].bKeyScale;
      bRot |= pAnim->arrKeys_13C[k].bKeyRot ;
    }
    if ( bPos ) strcat(szKind, "P");
    if ( bScl ) strcat(szKind, "S");
    if ( bRot ) strcat(szKind, "R");

    char szLabel[128];
    snprintf(szLabel, sizeof(szLabel),
             "%3d [%s] %-16.16s -> %-14.14s %3dk %7.2f%s", i, szKind,
             szAnim, szFrame, pAnim->nKeyCount_138, pAnim->fDuration_134,
             pAnim->field_140 ? " loop" : "");
    if ( ImGui::Selectable(szLabel, pAnim == s_pSelChannel) )
    {
      s_pSelChannel = pAnim;
      if ( pAnim->pHanaFram_130 )
        s_pSelectedFrame = pAnim->pHanaFram_130;   // sync the frame inspector
    }
  }
  ImGui::EndChild();

  if ( s_pSelChannel )
  {
    CHanaAnimT3F0_S240 *pAnim = s_pSelChannel;
    const char *szAnim = pAnim->szName_8[0] ? pAnim->szName_8 : "-";
    const char *szFrame = pAnim->pHanaFram_130
                              && pAnim->pHanaFram_130->szName_8[0]
                          ? pAnim->pHanaFram_130->szName_8
                          : "-";
    ImGui::Separator();
    ImGui::Text("'%s' -> frame '%s'  %d keys  dur=%.2f%s", szAnim, szFrame,
                pAnim->nKeyCount_138, pAnim->fDuration_134,
                pAnim->field_140 ? " loop" : "");
    // live pose the last InterpolateHanaAnimFrame pass baked (lerp + slerp
    // of the bracketing keys) - refreshes while the timeline plays
    ImGui::TextDisabled("cur t=%.2f p(%.2f,%.2f,%.2f) s(%.2f,%.2f,%.2f)"
                        " q(%.2f,%.2f,%.2f,%.2f)",
                        pAnim->keyCur_14C.fTime,
                        pAnim->keyCur_14C.fPosX, pAnim->keyCur_14C.fPosY,
                        pAnim->keyCur_14C.fPosZ,
                        pAnim->keyCur_14C.fScaleX, pAnim->keyCur_14C.fScaleY,
                        pAnim->keyCur_14C.fScaleZ,
                        pAnim->keyCur_14C.quatRot.x,
                        pAnim->keyCur_14C.quatRot.y,
                        pAnim->keyCur_14C.quatRot.z,
                        pAnim->keyCur_14C.quatRot.w);

    // locate the key pair the live interpolator is blending between (the
    // same bracketing FindInterpolationFrame resolves by binary search):
    // last key <= cur time plus the following one - highlighted below
    int nKeyA = -1, nKeyB = -1;
    float fT = pAnim->keyCur_14C.fTime;
    if ( pAnim->arrKeys_13C )
    {
      for ( int k = 0; k < pAnim->nKeyCount_138; ++k )
      {
        if ( pAnim->arrKeys_13C[k].fTime <= fT )
          nKeyA = k;
        else if ( nKeyA >= 0 )
        {
          nKeyB = k;
          break;
        }
      }
    }

    ImGui::BeginChild("##keys", ImVec2(0.0f, 150.0f), true);
    for ( int k = 0; k < pAnim->nKeyCount_138 && pAnim->arrKeys_13C; ++k )
      DrawAnimKeyRow(k, &pAnim->arrKeys_13C[k], k == nKeyA || k == nKeyB);
    ImGui::EndChild();
  }

  if ( ImGui::CollapsingHeader("MATERIAL ANIMS") )
  {
    for ( unsigned int i = 0; i < pSet->nManmCount_140; ++i )
    {
      CHanaMateAnimT3F7_S148 *pManm = pSet->pRefsManmT3F7[i];
      if ( !pManm )
        continue;
      ImGui::PushID((const void *)pManm);
      const char *szMate = pManm->pMateT3EE && pManm->pMateT3EE->szName_8[0]
                             ? pManm->pMateT3EE->szName_8
                             : "-";
      if ( ImGui::TreeNode("manm", "%-18.18s -> mate %-14.14s %dk end=%.1f",
                           pManm->szName_8[0] ? pManm->szName_8 : "-",
                           szMate, pManm->nKeyCount_138, pManm->fLoopEnd_134) )
      {
        // keys are a linked list (pKeyHead -> pNextKey), diffuse RGBA per key
        CHanaMateAnimKeyT3F7_S50 *pKey = pManm->pKeyHead_13C;
        for ( int k = 0; k < pManm->nKeyCount_138 && pKey;
              ++k, pKey = pKey->pNextKey )
          ImGui::Text("%2d t=%7.2f  diffuse(%.2f,%.2f,%.2f,%.2f)", k,
                      pKey->fTime, pKey->d3dMat7_4.diffuse.r,
                      pKey->d3dMat7_4.diffuse.g, pKey->d3dMat7_4.diffuse.b,
                      pKey->d3dMat7_4.diffuse.a);
        ImGui::TreePop();
      }
      ImGui::PopID();
    }
  }

  if ( ImGui::CollapsingHeader("SOUND / MORPH TRIGGERS") )
  {
    // arrSounds doubles as the morph-driver list: SetTime feeds each entry's
    // pFrame_114 into HanaMorpT457_Animate inside its play window. ">>" marks
    // the windows the live set clock (field_130) is inside right now
    for ( unsigned int i = 0; i < pSet->nCount_148; ++i )
    {
      CHanaAnimSound_S118 *pSnd = &pSet->arrSounds_14C[i];
      const char *szFrame = pSnd->pFrame_114
                                && pSnd->pFrame_114->szName_8[0]
                            ? pSnd->pFrame_114->szName_8
                            : "-";
      bool bOn = pSet->field_130 >= pSnd->fPlayStart_104
              && pSet->field_130 <= pSnd->fPlayEnd_108;
      char szLabel[128];
      snprintf(szLabel, sizeof(szLabel),
               "%s%3u %-24.24s %7.2f-%-7.2f play %d/%d -> %s",
               bOn ? ">>" : "  ", i,
               pSnd->szName_4[0] ? pSnd->szName_4 : "-",
               pSnd->fPlayStart_104, pSnd->fPlayEnd_108,
               pSnd->nCurPlayCnt_110, pSnd->nMaxPlayCnt_10C, szFrame);
      if ( ImGui::Selectable(szLabel) && pSnd->pFrame_114 )
        s_pSelectedFrame = pSnd->pFrame_114;
    }
  }

  ImGui::End();
}

// SEK timeline browser: all 128 item slots of the hero body, live state.
// A slot is playable when its step count is non-zero (empty slots would make
// the play-rate recompute divide by zero and NaN the clock). Click plays the
// item with a crossfade (PlayAnim); the number keys hard-cut via UpdateTo.
static void DrawAnimationUI(void)
{
  if ( !s_pHeroBody )
    return;

  CSekItem *pItems = s_pHeroBody->items_250;
  int nCur = s_pHeroBody->nCurItem_200;

  ImGui::Text("item %d '%s'  t=%.1f  rate=%.2f  blend=%.2f%s",
              nCur,
              pItems[nCur].szName_4[0] ? pItems[nCur].szName_4 : "-",
              pItems[nCur].fCurTime_60, pItems[nCur].fPlayRate_5C,
              s_pHeroBody->fBlendWeight_224,
              s_pHeroBody->bDisabled_24C ? "  (body disabled)" : "");
  ImGui::Separator();

  ImGui::BeginChild("##animlist", ImVec2(0.0f, 0.0f), true);
  for ( int i = 0; i < 128; ++i )
  {
    CSekItem *pIt = &pItems[i];
    BOOL bPlayable = pIt->nEndStep_50 != 0;

    char szLabel[112];
    snprintf(szLabel, sizeof(szLabel),
             "%s%3d %-18.18s %s %6.1f-%-6.1f st=%3d",
             i == nCur ? "* " : "  ",
             i,
             pIt->szName_4[0] ? pIt->szName_4 : "-",
             pIt->nMode_0 == 1 ? "LOOP" : "1SHT",
             pIt->fStartTime_54, pIt->fEndTime_58,
             pIt->nEndStep_50);
    if ( pIt->bAutoNext_70 )
      snprintf(szLabel + strlen(szLabel), sizeof(szLabel) - strlen(szLabel),
               " -> %d", pIt->nNextItem_74);

    if ( !bPlayable )
      ImGui::TextDisabled("%s   (empty)", szLabel);
    else if ( ImGui::Selectable(szLabel, i == nCur) )
      CSekBody__PlayAnim_40179D(s_pHeroBody, i);
  }
  ImGui::EndChild();
}

// swap the loaded character: full teardown of the old body (CSekBody__Release
// frees the SEK body, its header, the frame tree and the animset via the
// engine's own refcount chain), then rebuild through the normal setup
static BOOL LoadCharacter(int nSel)
{
  if ( s_pHeroBody )
  {
    CSekBody__Release_4012FE(s_pHeroBody);
    s_pHeroBody = NULL;
  }
  s_nCharSel = nSel;
  return GameCustomSetup();
}

// character chooser + framing tweak: the orbit-target height is a slider
// because rigs hang differently (the hero origin sits at the top of the body,
// the girls/foes differ)
static void DrawCharacterUI(void)
{
  static int s_nPending = -1;          // deferred: load after the combo closes

  if ( ImGui::BeginCombo("character", s_arrChars[s_nCharSel].szName) )
  {
    for ( int i = 0;
          i < (int)(sizeof(s_arrChars) / sizeof(s_arrChars[0])); ++i )
    {
      bool bSelected = i == s_nCharSel;
      if ( ImGui::Selectable(s_arrChars[i].szName, bSelected) && i != s_nCharSel )
        s_nPending = i;
      if ( bSelected )
        ImGui::SetItemDefaultFocus();
    }
    ImGui::EndCombo();
  }
  ImGui::TextDisabled("dir: %s.sek / %s.odf", s_arrChars[s_nCharSel].szPair,
                      s_arrChars[s_nCharSel].szPair);
  ImGui::SliderFloat("orbit target Y", &s_fTargetY, -20.0f, 20.0f);

  if ( s_nPending >= 0 )
  {
    int n = s_nPending;
    s_nPending = -1;
    if ( !LoadCharacter(n) )
      DebugLog("[HNH][Custom] LoadCharacter(%d) failed\n", n);
  }
}

// camera panel: orbit parameters as sliders, or full manual placement
// (eye / look-at / up). The mode checkbox switches seamlessly because the
// orbit branch syncs the manual values to the live camera every frame.
static void DrawCameraUI(void)
{
  if ( ImGui::Checkbox("manual (free camera)", &s_bManualCam) )
    DebugLog("[HNH][Custom] camera mode: %s\n", s_bManualCam ? "manual" : "orbit");

  if ( !s_bManualCam )
  {
    ImGui::SliderFloat("yaw", &s_fCamYaw, -3.1416f, 3.1416f, "%.2f rad");
    ImGui::SliderFloat("pitch", &s_fCamPitch, -1.45f, 1.45f, "%.2f rad");
    ImGui::SliderFloat("distance", &s_fCamDist, 12.0f, 80.0f);
    ImGui::SliderFloat("target Y", &s_fTargetY, -20.0f, 20.0f);
  }
  else
  {
    ImGui::DragFloat3("eye", s_fEye, 0.25f);
    ImGui::DragFloat3("look at", s_fAt, 0.25f);
    ImGui::DragFloat3("up", s_fUp, 0.05f);
    if ( ImGui::Button("reset up") )
    {
      s_fUp[0] = 0.0f;
      s_fUp[1] = 1.0f;
      s_fUp[2] = 0.0f;
    }
    ImGui::SameLine();
    if ( ImGui::Button("aim at body") )
    {
      s_fAt[0] = 0.0f;
      s_fAt[1] = s_fTargetY;
      s_fAt[2] = CUSTOM_HERO_Z;
    }
  }

  ImGui::TextDisabled("eye (%.1f, %.1f, %.1f)   at (%.1f, %.1f, %.1f)",
                      s_fEye[0], s_fEye[1], s_fEye[2],
                      s_fAt[0], s_fAt[1], s_fAt[2]);
}

void ResetGameData(void) {
  // reset the UI-effect DirectSound buffers and both footstep-sound tables
  memset(g_arrUIEffectDSBuffer_52F168, 0, sizeof(g_arrUIEffectDSBuffer_52F168));
  memset(g_arrFootstepSound_52F18C, 0, sizeof(g_arrFootstepSound_52F18C));
  memset(g_arrFootstepSound_52F17C, 0, sizeof(g_arrFootstepSound_52F17C));

  // reset the data0.dat save image, default AVI volume (2), byte_530267 := 1
  memset(&g_sysDataSave_530170, 0, sizeof(g_sysDataSave_530170));

  g_sysDataSave_530170.g_nVolumeLevel_530266 = 2;
  g_sysDataSave_530170.g_nTextSpeed_530267 = 1;

  // load the previous save if present: <DATA>\data0.dat
  CHAR szPathBuf[152];               // [esp+4h] [ebp-B4h]

  wsprintfA(szPathBuf, "data0.dat");                // aData0Dat @0x4C7300
  CHanaObj__GetRealPath_486D9A(szPathBuf, 1010);    // 1010 = DATA dir
  if (IsFileExists_47E8EE(szPathBuf))
    ReadFileToBuffer(szPathBuf, &g_sysDataSave_530170, sizeof(g_sysDataSave_530170));

  RestartInputThread(0);
  ReleaseSoundEffects();
}

// mouse cursor sprite - device-dependent (D3DX texture), so it must be
// re-created after any device re-init; NULL it to force a reload
static CHanaSpriteT3F6_S1FC *s_pMouseSprite = NULL;

CHanaSpriteT3F6_S1FC * MouseCursor() {
  if (!s_pMouseSprite) {
    CHAR szFileName[256];                  // [esp+D0h] [ebp-174h]

    wsprintfA(szFileName, "mouse.bmp");                     // aMouseBmp_2 @0x4C6CBC
    CHanaObj__GetRealPath_486D9A(szFileName, 1003);         // 1003 = SPR dir
    LoadBmpWithMask_413A5E(&s_pMouseSprite, szFileName, szFileName);
  }
  return s_pMouseSprite;
}

void GameCustomLoop(void)
{

  ResetGameData();
  ShowWarning();

  if ( !s_pHeroBody && !GameCustomSetup() )
    return;

  bool bEscPress = false;
  int mouseX = 0, mouseY = 0;

  while ( 1 )
  {
    DoPeekMessages();

    if (bEscPress) break;

    float fDeltaTime = (float)GetFrameTime();
    if ( fDeltaTime > 5.0f )
      fDeltaTime = 5.0f;
    FrameTimer_EndFrame();

    // input FIRST (gated by last frame's ImGui capture state), so the camera
    // reacts in the same frame it is dragged - then place camera, simulate,
    // render. Orbiting is blocked only while the pointer is over the menu.
    if ( !s_bWantMouse )
    {
      GetMouseXY_45A4D8((DWORD *)&mouseX, (DWORD *)&mouseY);
      if ( !s_bManualCam )                            // orbit input only
        HandleOrbitInput(fDeltaTime);
    }
    if ( !s_bWantKbd )
    {
      bEscPress = IsMenuKeyPressed_481170();           // ESC exits
    }
    if ( bEscPress )
      break;

    CHanaSpriteT3F6_S1FC* pMouseCursor = MouseCursor();

    UpdateOrbitCamera();

    // advance the hero timeline (writes matLocal_138), then rebuild world mats
    CSekBody__UpdateAnim_4019E1(s_pHeroBody, fDeltaTime);

    MtxStackStartMultLocal_4074EF();
    // 3D pass - the canonical scene render skeleton
    g_pRenderCtx->Clear(D3DCLEAR_TARGET | D3DCLEAR_ZBUFFER);

    if (SUCCEEDED(g_pD3DDevice_4D6C78->BeginScene()))
    {
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 0);
      HanaFrame_Draw((CHanaFrameT3EC_S354*)g_pSceneFrame);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
      HanaVert_DrawBatch(1);
      g_pD3DDevice_4D6C78->EndScene();
    }

    if (SUCCEEDED(g_pD3DDevice_4D6C78->BeginScene()))
    {
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_ALPHABLENDENABLE, 1);
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_SRCBLEND, 5);   // D3DBLEND_SRCALPHA
      g_pD3DDevice_4D6C78->SetRenderState(D3DRENDERSTATE_DESTBLEND, 6);  // D3DBLEND_INVSRCALPHA
      if (pMouseCursor) {
        CHanaSpriteT3F6__SetPos_414A5D(pMouseCursor, (float)(mouseX + 16), (float)(mouseY + 16));
        DrawSprite2D(pMouseCursor);
      }
      g_pD3DDevice_4D6C78->EndScene();
    }

    if (ImGuiBlockBegin()) {
      ImGuiIO& io = ImGui::GetIO();
      io.MouseDrawCursor = true;
      io.ConfigFlags &= ~(ImGuiConfigFlags_NoMouse | ImGuiConfigFlags_NoKeyboard | ImGuiConfigFlags_NoMouseCursorChange);

      // stash capture state + wheel for the next frame's pre-render input pass
      s_bWantMouse = io.WantCaptureMouse;
      s_bWantKbd   = io.WantCaptureKeyboard;
      if ( !io.WantCaptureMouse )
        s_fWheelDelta = io.MouseWheel;

      static bool bMenuOpen = true;
      ImGui::NewFrame();
     
      ImGuiWindowFlags flags = ImGuiWindowFlags_NoCollapse;
      ImGui::SetNextWindowSize(ImVec2(450, 600), ImGuiCond_FirstUseEver);
      ImGui::SetNextWindowPos(ImVec2(25, 25), ImGuiCond_FirstUseEver);

      if (ImGui::Begin("ImGui Menu", &bMenuOpen, flags)) {

        if ( ImGui::CollapsingHeader("CHARACTER", ImGuiTreeNodeFlags_DefaultOpen) )
          DrawCharacterUI();

        if ( ImGui::CollapsingHeader("CAMERA", ImGuiTreeNodeFlags_DefaultOpen) )
          DrawCameraUI();

        if ( ImGui::CollapsingHeader("SCENE TREE") )
        {
          ImGui::BeginChild("##scenetree", ImVec2(0.0f, 250.0f), true);
          DrawSceneTree();
          ImGui::EndChild();
        }

        if ( ImGui::CollapsingHeader("OBJECT TABLE") )
          DrawObjectTableUI();

        if ( ImGui::CollapsingHeader("ANIMATION") )
        {
          DrawAnimationUI();
        }
      }
      ImGui::End();

      // frame details in their own window, docked to the right edge;
      // animset channels/keys in a second one beside it
      DrawFrameInspector();
      DrawAnimationInspector();

      ImGui::EndFrame();
      ImGui::Render();


      ImGuiBlockEnd();
    }
    PresentFrame();
    HanaVert_DrawBatch(0);
  }

  RestartInputThread(0);
  DebugLog("[HNH][Custom] loop end\n");
}
