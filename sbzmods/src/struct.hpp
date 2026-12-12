#pragma once

#include <string_view>
#include <type_traits>
#include "d3d9.h"

typedef D3DVECTOR D3DXVECTOR3;

namespace sbz {
#pragma pack(push, 1)

  enum ESBZScene
  {
    POP_SCENE = -1,
    LOGO_SCENE = 0,
    TITLE_SCENE = 1,
    MAP_SCENE = 2,
    ROOM_SCENE = 3,
    SHOP_SCENE = 4,
    NIGHTSHOP_SCENE = 5,
    PRESENT_SCENE = 6,
    COSTUME_SCENE = 7,
    LOAD0_SCENE = 8,
    LOAD2_SCENE = 9,
    CONFIG_SCENE = 18,
    STATUS_SCENE = 22,
    ESCAPE_SCENE = 25,
    CHECK_SCENE = 24,
    DIALOG_SCENE = 20,
    LOAD1_SCENE = 10,
    CUSTOM_SCENE = 31,
    EXTRA_SCENE = 21,
    OILCOATING_SCENE = 11,
    HCHECK_SCENE = 12,
    H_SCENE = 13,
    DATE_SCENE = 14,
    PLAY_SCENE = 15,
    KISS_SCENE = 16,
    RESULT_SCENE = 17,
    LOADING_SCENE = 19,
    EDIT_BODY_SCENE = 23,
    SPECIAL_SCENE = 26,
    SP_TITLE_SCENE = 27,
    SP_CHA_SEL_SCENE = 28,
    SP_MAP_SEL_SCENE = 29,
    SP_EMERGENCY_SCENE = 30,
    TEST_SCENE = 999,
    COL_TEST_SCENE = 1000,
    DATE_TEST_SCENE = 1001,
    TEST_PARENT_SCENE = 1002,
    TEST_PLAY_SCENE = 1003,
    TEST_TTY_SCENE = 1004,
    TOOL_SCENE = 1005,
  };


  enum EInputState
  {
    InputState_IDLE = 0x0,
    InputState_HOLD = 0x1,
    InputState_RELEASE = 0x2,
    InputState_TRIGGER = 0x3,
  };

  struct CSBZGlobal;
  
  struct CSceneCallbacks
  {
    int nID;
    char bEnableAnaglyph;
    char _gap5[3];
    bool(__cdecl* pfnNew_08)(CSBZGlobal*);
    bool(__cdecl* pfnMainScene_0C)(CSBZGlobal*);
    bool(__cdecl* pfnChildScene_10)(CSBZGlobal*);
    bool(__cdecl* pfn3DRender_14)(CSBZGlobal*);
    bool(__cdecl* pfnMainUIRender_18)(CSBZGlobal*);
    bool(__cdecl* pfnChildUIRender_1C)(CSBZGlobal*);
    bool(__cdecl* pfnCleanUp_20)(CSBZGlobal*);
  };


  struct CSceneEntry
  {
    char nPhase;
    char bKilled;
    char nChildCount;
    char childIndices[10];
    char _gapD[3];
    CSceneCallbacks cb;
  };


  struct CSceneStack
  {
    char nCount;
    char nTopIdx;
    char nPhase;
    char _gap3;
    CSceneEntry scenes[10];
    bool(__cdecl* pfnPreFrame)(CSBZGlobal* pSBZGlobal_a1);
    bool(__cdecl* pfnPostUpdate)(CSBZGlobal*);
    bool(__cdecl* pfnPostUpdate2)(CSBZGlobal*);
    bool(__cdecl* pfnMidRender)(CSBZGlobal*);
    bool(__cdecl* pfnPostRender)(CSBZGlobal*);
    char bFrameDirty;
    char bAnaglyphPass;
    char bRender3D;
    char bRenderUI;
  };


  struct CSceneOp
  {
    char field_0;
    char _gap1[3];
    CSceneCallbacks Scene;
    int nSceneState;
  };

  struct CSceneObject;
  struct CStructImage_5C;
  struct CScnSubLight_174;
  struct CFXUnk;
  struct CEffectFixedFunctionParams;
  struct CEffectAnaglyphParams;
  struct CEffectSpecularParams;

  struct CSceneRenderMgr
  {
    int field_0;
    CSceneObject* arrSceneObjects[1280];
    int nCountImages_1404;
    CStructImage_5C* arrImages_1408[1024];
    char bools_2408[256];
    CScnSubLight_174* arrLights_2508[64];
    int nCountOpaque_2608;
    void* arrOpaqueQueue_260C[4096];
    int field_660C;
    int nCountAlpha_6610;
    int arrAlphaQueue_6614[4096];
    int _gapA614;
    D3DCOLOR clearColor_A618;
    int _gapA61C;
    BYTE field_A620;
    char _gapA621[3];
    int _gapA624;
    char field_A628;
    char _gapA629[3];
    int _gapA62C[4];
    char _gapA63C;
    BYTE field_A63D;
    char _gapA63E[2];
    int _gapA640[1648];
    char _gapC000[1604];
    int pDX9ScreenBlend_C644;
    int pDX9GaussScreen_C648;
    char byte_C64C;
    char _gapC64D[3];
    CFXUnk* ptr1byte_C650;
    CEffectFixedFunctionParams* pEffectFixedFuncParams_C654;
    char bool_C658;
    char _gapC659[3];
    CEffectAnaglyphParams* pEffectAnaglyphParams_C65C;
    CEffectSpecularParams* pEffectSpecularParams_C660;
    int field_C664;
  };

  struct CSceneManager
  {
    int nFadePhase_3CC;
    int nFadePhaseCur_3D0;
    char bQuitAfterFade_3D4;
    char nQueuedSceneOps_3D5;
    char _gapA[2];
    CSceneOp QueuedSceneOps_3D8[5];
    int nFadeStateA_4B4;
    int nFadeStateB_4B8;
    int nFadeState_4BC;
    int fFadeDoneThreshold_4C0;
    int nFadeInMs_4C4;
    int nFadeOutMs_4C8;
    int nFadeDurMs_4CC;
    int nFadeElapsedMs_4D0;
    float fFadeAlpha_4D4;
    float fFadeAlphaStart_4D8;
    float fFadeAlphaEnd_4DC;
    int field_4E0;
    CSceneRenderMgr renderMgr_4E4;
    int pGameFadeCtrl;
    int pFadeSpriteQuad;
    char nFadeWarmupFrames_C788;
    char _gapC789[3];
  };

  struct CSetting_448
  {
    int field_0;
    int Width_4;
    int Height_8;
    int ColorBit_C;
    char field_10;
    char field_11[2];
    char _gap13;
    char bUseSoftwareRasterizer_14;
    char bHideMessageBoxOnError_CB6D;
    char nMipFilter_16;
    char field_17;
    char field_18;
    char _gap19;
    char field_1A;
    char field_1B;
    char bFogEnabled;
    char field_1D;
    char field_1E;
    char field_1F;
    char field_20;
    char field_21;
    char field_22;
    char field_23;
    char field_24;
    char field_25;
    char field_26;
    char field_27;
    char field_28;
    char field_29;
    char field_2A;
    char field_2B;
    char field_2C;
    char field_2D;
    char _gap2E;
    char bWithoutMouse_CB87;
    char field_30;
    char field_31;
    char _gap32[2];
    char _gap34[1024];
    char field_434;
    char _gap435[3];
    char _gap438[16];
  };

  // From: dcommon.h (include D2d1.h)
  typedef struct D2D_POINT_2F {
    FLOAT x;
    FLOAT y;
  } D2D_POINT_2F;

  struct CVectorT4
  {
    int _Alval;
    void *pFirst;
    void *pLast;
    void *pEnd;
  };

  struct CString
  {
    const char* pszData;
  };

  struct CInteger
  {
    int num;
  };

  struct CStructImage_5C;
  struct CStructImage2D_80;

  struct CSpriteSheet
  {
    char bLoaded_0;
    char paths[4][260];
    char _gap411[3];
    int field_414;
    int gap_418[64];
    int nTexCount_518;
    int nSpCount_51C;
    int nColCount_520;
    CStructImage_5C** pTex_524;           ///< Tex=Texture
    CStructImage2D_80** pSp_528;          ///< Sp=Sprite
    CStructImage2D_80** pCol_52C;         ///< Col=Colission
  };

  struct CPackFormatSecret
  {
    char packMode_D500;                   ///< = 0x02
    char nKeyLength;
    char _gap2[2];
    int dwDecryptKey[8];
    char nPackType;
    char _gap25[3];
  };


  struct CPackItem
  {
    char szName[260];
    int dwSize;
    int dwOffset;
  };


  struct CPack
  {
    void* lpVtbl;
    DWORD hFile;
    int nFormat;
    int nCount;
    CPackItem* lpData;
    int nEndHeader;
    CPackFormatSecret* lpPackFormatSecret;
    BYTE nType;
    char field_1D;
    char field_1E;
    char field_1F;
  };
  struct CSB_CameraBase;
  struct CSB_CameraNormal;
  struct CSB_Key;
  struct CSpriteSheet;
  struct CSB_BackgroundSprite;
  struct CSB_CursorCtrl;

  struct CSB_Path;
  struct CPackFormatSecret;
  struct CSB_Setting;
  struct CSB_Sound;
  struct CIME_Manager;
  struct CSB_GameInfo;
  struct CSB_CharFemale;
  struct CSB_CharMale;
  struct CSB_Map;
  struct CSB_ThreadCtrl;

  struct CSBGameCore
  {
    char nWAAtive;
    char _gap1[3];
    CSB_CameraBase* SBCameraBase;
    CSB_Key* Key_CFBC;
    CSpriteSheet struct530_C;
    CSB_BackgroundSprite* pBackgroundSprite;
    CSB_CursorCtrl* CursorCtrl_D4F4;
    IDirect3DSurface9* pDepthStencilSurface9_D4F8;
    CSB_Path* Path_D4FC;
    CPackFormatSecret PackFormatSecret;
    CSB_Setting* Setting_D528;
    CSB_Sound* Sound_D52C;
    CIME_Manager* pCIME_Manager_D530;
    CSB_GameInfo* GameInfo_D534;
    CSB_CharFemale* arrSBCharFemales_D538[5];
    CSB_CharMale* SBCharMale_598;
    CSB_Map* pMap_59C;
    char _gap5A0[4];
    CSB_ThreadCtrl* ThreadCtrl_D558;
    int _gap5A8[5];
    void(__cdecl* pDropFileHandler_5BC)(CSBZGlobal*, WPARAM);
  };


  struct SBLogoScene;
  struct SBTitleScene;
  struct SBMainMapScene;
  struct SBRoomScene;
  struct SBShopScene;
  struct SBNightShopScene;
  struct SBCosChangeScene;
  struct SBPresentScene;
  struct SBDateScene;
  struct SBPlayScene;
  struct SBKissScene;
  struct SBScriptScene;
  struct SBResultScene;
  struct SBOilCoatingScene;
  struct SBHScene;
  struct SBHCheckScene;
  struct SBExtraScene;
  struct SBStatusScene;
  struct SBEditBodyScene;
  struct SBConfigScene;
  struct SBLoadScene;
  struct SBCheckScene;
  struct SBEscapeScene;
  struct SBLoadingScene;
  struct CBPTestScene;
  struct CSB_ColTestScene;
  struct CSB_DateTestScene;
  struct CTCTestParent;
  struct CTCTestPlayScene;
  struct CTCTestTTY;
  struct CIS_TestScene;
  struct SBToolScene;
  struct SBSpecialScene;
  struct SBSpTitleScene;
  struct SBSpChaSelScene;
  struct SBSpMapSelScene;
  struct CSBSPEmergency;

  struct CDXSoundManager;
  struct CMouseState;

  struct CGameData
  {
    CSBGameCore gameCore_CFB4;
    SBLogoScene* pSBLogoScene_D574;
    SBTitleScene* pSBTitleScene_D578;
    SBMainMapScene* pSBMainMapScene_D57C;
    SBRoomScene* pSBRoomScene;
    SBShopScene* pSBShopScene_D584;
    SBNightShopScene* pSBNightShopScene;
    SBCosChangeScene* pSBCostumeChangeScene_D58C;
    SBPresentScene* pSBPresentScene_D590;
    SBDateScene* pSB_DateScene_D594;
    SBPlayScene* pSBPlayScene;
    SBKissScene* pSBKissScene_D59C;
    SBScriptScene* pSBScriptScene_D5A0;
    SBResultScene* pSBResultScene_D5A4;
    SBOilCoatingScene* pSBOilCoatingScene_D5A8;
    SBHScene* pSB_HScene_D5AC;
    SBHCheckScene* pSBHentaiCheckScene_5FC;
    SBExtraScene* pSBExtraScene_600;
    SBStatusScene* pSBStatusScene_604;
    SBEditBodyScene* pSBEditBodyScene_608;
    SBConfigScene* pSBConfigScene_60C;
    int field_610;
    SBLoadScene* pSBLoadScene_614;
    SBCheckScene* pSBCheckScene_618;
    SBEscapeScene* pSBEscapeScene_61C;
    SBLoadingScene* pSBLoadingScene_620;
    CBPTestScene* pCBPTestScene_D5D8;
    CSB_ColTestScene* pSBColTestScene_628;
    CSB_DateTestScene* pCSBDateTestScene_62C;
    CTCTestParent* pTestParentScene_630;
    CTCTestPlayScene* pTestPlayScene_634;
    CTCTestTTY* pTestTTYScene_638;
    CIS_TestScene* pIS_TestScene;
    SBToolScene* pSBToolScene_640;
    SBSpecialScene* pSBSpecialScene_644;
    SBSpTitleScene* pSBSpTitleScene_648;
    SBSpChaSelScene* pSBSpChaSelScene_64C;
    SBSpMapSelScene* pSBSpMapSelScene_650;
    CSBSPEmergency* pSBSpEmergencyScene_654;
    float fFPS_D60C;
    int nDeltaMs_D610;
    WORD wGpuCaps_660;                  // Assigned at 0x6428BD
    char _gap662[2];
    CSceneRenderMgr pSceneRenderMgr;
    CDXSoundManager* pDXSoundMgr;
    CMouseState* pMouseState0;
    CMouseState* pMouseState1;
    float fMouseScale_19C8C;
    D2D_POINT_2F cursorPos_19C90;
    D2D_POINT_2F cursorRawPos_19C98;
    int arrSceneIDsStack[6];
    char field_CD04;
    char bCaptureScreen_CD05;
    char _gapCD06[2];
    int field_CD08;
  };

  // From: ID3DXFont (D3dx9core.h)
  typedef struct ID3DXFont* LPD3DXFONT;
  struct CInput_70;
  struct CDlgCtrl;

  struct CSBZGlobal
  {
    HINSTANCE hInstance;
    int hMutex;
    HWND hWnd;
    int hMenu;
    int gap_10[2];
    char szWindowName[128];
    char szClassName[128];
    RECT Rect_118;
    RECT Rect_128;
    RECT rcWindowArea_138;
    RECT Rect_148;
    int nWidth_158;
    int nHeight_15C;
    int nWidth_160;
    int nHeight_164;
    int dwStyle;
    int dwExStyle;
    int nCursorX;
    int nCursorY;
    WNDCLASSEXA WndClassExA;
    CSceneStack sceneStack_1A8;
    CSceneManager sceneMgr_3CC;
    CSetting_448 setting_CB58;
    float fTexScale_CFA0;
    char field_CFA4;
    char _gapCFA5[3];
    D2D_POINT_2F scrollSpeed;
    char bRequestQuit_CFB0;
    char _gapCFB1[3];
    CGameData gameData_CFB4;
    int nFontSize_19CC0;
    D3DCOLOR textColor_19CC4;
    LPD3DXFONT pFontMSGothic_19CC8;
    CInput_70* pInput70;
    CDlgCtrl* pDlgCtrl_19CD0;
  };
  struct CColorFBGA_C
  {
    float cDB;
    float cDG;
    float cDR;
  };

  struct CStructImage2D_80
  {
    char bFlipV;
    BYTE _gap1[3];
    IDirect3DVertexBuffer9 *p_D3DVertexBuffer_2;
    CStructImage_5C *pImage5C_8;
    float srcWidth;
    float srcHeight;
    float posX;
    float posY;
    int posZ;
    float originX;
    float originY;
    float scaleX;
    float scaleY;
    float cA;
    float cSB;
    float cSG;
    float cSR;
    float Pitch;
    float Yaw;
    float Roll;
    CColorFBGA_C cdRGB;
    float tuLeft;
    float tuRight;
    float tvTop;
    float tvBottom;
    BYTE nMaterialID;
    BYTE _gap69[3];
    float fTexScale;
    char bHidden;
    char flags_71;
    char _gap72[2];
    D2D_POINT_2F scrollSpeed;
    char scrollOffsetX;
    char scrollOffsetY;
    char field_7E;
    char field_7F;
  };

  struct CScnMaterialAttr_44
  {
    DXGI_RGBA diffuse;
    DXGI_RGBA ambient;
    DXGI_RGBA specular;
    DXGI_RGBA emmisive;
    float power;
  };

  struct CScnAnimMaterialColorKey_48
  {
    CScnMaterialAttr_44 attr_0;
    int nTime_44;
  };

  struct CScnFace
  {
    WORD idx_0;
    WORD idx_2;
    WORD idx_4;
  };

 

  struct CScnBaseVertex_34
  {
    __int16 index;
    char _gap2[2];
    D3DXVECTOR3 position;
    int weights[3];
    char boneIndices[4];
    D3DXVECTOR3 normal;
    float u;
    float v;
  };

  struct  CScnVertex_54 : public CScnBaseVertex_34
  {
    float flt_34;
    float flt_38;
    float flt_3C;
    float flt_40;
    int field_44;
    int field_48;
    char _gap4C[8];
  };

  struct D3DXVECTOR2
  {
    FLOAT x;
    FLOAT y;
  };

  struct CScnSubMeshStruct_18
  {
    int field_0;
    int field_4;
    int field_8;
    int field_C;
    int field_10;
    char byte_14;
    char _gap15[3];
  };

  struct CScnMaterialTex_1C
  {
    int nLen_0;
    char *name_4;
    CStructImage_5C *pImage_8;
    char bIsTga;
    char _gapD[3];
    int field_10;
    int field_14;
    int field_18;
  };
  struct CScnMaterial_134
  {
    int nNameLen;
    char *pName;
    CScnMaterialAttr_44 attr1;
    CScnMaterialTex_1C textures1[4];
    int field_BC;
    CScnMaterialTex_1C textures2[4];
    int field_130;
  };
  struct CScnSubMesh_11C
  {
    char bNonFill_0;
    char field_1;
    char bIsCull;
    char nIdx_3;
    char field_4;
    char field_5;
    char _gap6[2];
    char field_8;
    char field_9;
    char flags_A;
    char field_B;
    int field_C;
    int nMaterialIdx_10;
    int nFacesVexCount_14;
    CScnFace *pfacesVexIndices_18;
    IDirect3DIndexBuffer9 *pIndexBuffer_1C;
    CScnMaterial_134 *pMaterial_20;
    int nVerticesCount_24;
    IDirect3DVertexBuffer9 *pVertexBuf_28;
    CScnVertex_54 *pVertexes_2C;
    D3DXVECTOR2 *pVecs2_30;
    D3DXVECTOR2 *pVecs2_34;
    D3DXVECTOR2 *pVecs2_38;
    char _gap3C[4];
    float field_40[5];
    IDirect3DVertexBuffer9 *pVertexBuf_54;
    LPDIRECT3DTEXTURE9 pTexture_58;
    int field_5C;
    int field_60;
    int field_64;
    int field_68;
    LPDIRECT3DTEXTURE9 pTexture_6C;
    LPDIRECT3DTEXTURE9 pTexture_70;
    LPDIRECT3DCUBETEXTURE9 pCubeTexture_74;
    float flt_78;
    CScnSubMeshStruct_18 objs_18_7C[4];
    float floats_DC[16];
  };

  typedef D3DMATRIX D3DXMATRIX;

  struct CScnBone_50
  {
    int nLen_0;
    char *name_4;
    int index;
    D3DXMATRIX mat4x4;
    D3DXMATRIX *pMat4x4_4C;
  };

  struct CScnFrame_21C
  {
    int nNameLen;
    char *pName;
    int nChildCount;
    CScnFrame_21C *pFirstChild;
    CScnFrame_21C *pParent;
    D3DMATRIX mat4x4_14;
    D3DMATRIX localMat4x4_54;
    D3DMATRIX mat4x4_94;
    D3DMATRIX invMat4x4_D4;
    D3DMATRIX worldMat4x4_114;
    int nMatCombineMode_154;
    char nMatOps_158;
    char bForceAlphaQueue_159;
    char _gap15A[2];
    int _gap15C[3];
    int nSubMeshCount;
    D3DXVECTOR3 bounds[2];
    CScnSubMesh_11C *pSubMeshes;
    __int16 nCountVertexDups;
    char _gap18A[2];
    int nMode_18C;                        ///< 0x141C
    ///< 0x111C
    ///< 0x112
    ///< 0x412
    int field_190;
    CScnVertex_54 *pVertexes_194;
    BYTE meshNumVec2PerVex;
    char _gap199[3];
    int nCountBones_19C;
    CScnBone_50 *pBones_1A0;
    float fAlpha_1A4;
    int nFillMode_1A8;
    BYTE byte_1AC;
    BYTE byte_1AD;
    char _gap1AE[2];
    BYTE byFxIdx_1B0;
    BYTE field_1B1;
    char _gap1B2;
    char byte_1B3;
    char _gap1B4;
    char byte_1B5;
    char _gap1B6[2];
    char byte_1B8;
    char _gap1B9[3];
    CSceneObject *pScbObj_1BC;
    char nSubMeshFunNo_1C0;
    char field_1C1;
    char field_1C2;
    char _gap1C3;
    int dwFlags_1C4;
    char bSkipMatCalc_1C8;
    char bSita_1C9;
    char dwTreeFlags_1CA;
    char _gap1CB;
    int _gap1CC[3];
    float fColorAlpha_1D8;
    int _gap1DC[13];
    char bCheckFrameAlpha_210;
    char _gap211[7];
    char field_218;
    char _gap219[3];
  };


  struct CScnAnimMorphIndexSet_18;
  struct CScnAnimMorphKeyFrame_14;
  struct CScnAnimMorphClip_44;

  struct CScnMaterialSect_58; // forward decl.

  struct CScnXASection2Block_8
  {
    int field_0;
    BYTE byte_4;
    char _gap5[3];
  };

  struct CScnXASection2_38
  {
    int field_0;
    int nLen_4;
    char *name_8;
    CScnFrame_21C *pScnFrame_C;
    char field_10;
    char field_11;
    char _gap12[2];
    int field_14;
    char field_18;
    char field_19;
    char _gap1A[2];
    int nSize_1C;
    CScnXASection2Block_8 *pBlocks_20;
    int field_24;
    int field_28;
    char field_2C;
    char field_2D;
    char _gap2E[2];
    int field_30;
    int field_34;
  };


  struct CScnXASection4Item_AC
  {
    int field_0[26];
    char field_68[64];
    int field_A8;
  };
  struct CScnXASection4_10
  {
    int nCount_0;
    CScnXASection4Item_AC *pItems_4;
    char _gap8[8];
  };

  struct CScnAnimTrack_18;
  struct CScnSub_S90;
  struct CScnSubObject_F4;
  struct CNeckStruct_18;
  struct CNeckStruct_E14;

  struct CScnSubObject_10
  {
    int field_0;
    int field_4;
    char field_8;
    char field_9;
    char _gapA[2];
    CScnSubObject_F4 *ptr_C;
  };
  struct CScnAnimAnimationClip_70
  {
    char name[44];
    DWORD field_2C;
    char _gap30[16];
    float speed_40;
    int field_44;
    float start_48;
    float end_4C;
    char field_50;
    char field_51;
    char field_52;
    char field_53;
    int next_54;
    char field_58;
    char _gap59[3];
    int field_5C;
    char char_60[16];
  };

  struct CScnAnimAnimationClips_1C034
  {
    CScnAnimAnimationClip_70 arrAnimClips_39C[1024];
    int field_1C39C;
    int field_1C3A0;
    int nFadeState_1C3A4;
    float field_1C00C;
    float field_1C010;
    int fFadeDone_1C014;
    int field_1C018;
    int field_1C01C;
    int nDeltaMs_1C020;
    float fTimeScale_1C024;
    int field_1C028;
    int field_1C02C;
    float fields_1C030;
  };

  struct CNeckData
  {
    DWORD field_0;
    int field_4;
    CSceneRenderMgr *pSceneRenderMgr_8;
    CScnFrame_21C *pScnSubObj_C;
    CScnFrame_21C *pParentFrame;
    int field_14;
    CNeckStruct_18 *pNeckStruct18_18;
    __int16 wCount_1C;
    char _gap1E[2];
    CNeckStruct_E14 *pNeckE14_20;
    int field_24;
    int field_28;
    int field_2C;
    int field_30;
    int field_34;
    char bool_38;
    char byte_39;
    char _gap3A[2];
    char field_3C;
    char field_3D;
    char byte_3E;
    char field_3F;
    char field_40;
    char _gap41[3];
    int field_44;
    int field_48;
    int field_4C;
    D3DMATRIX matLocal_50;
    D3DMATRIX mat4x4_90;
    D3DMATRIX mat4x4_D0;
    D3DMATRIX matParent_110;
    D3DMATRIX matWorld_150;
    char gap190[8];
    float yawAngle_198;
    float pitchAngle_19C;
    float pitchAngleClamp_1A0;
    float yawAngleClamp_1A4;
    D3DXVECTOR3 yawRotAxis_1A8;
    D3DXVECTOR3 pitchRotAxis_1B4;
  };

  struct CEyesData
  {
    int field_0;
    CNeckData eyesData_4;
    CNeckData eyesData_1C4;
    char gap384[8];
    __int16 wCount_38C;
    char _gap38E[2];
    CNeckStruct_E14 *pEyesE14_20_390;
    char gap394[20];
    char field_3A8;
    char gap3A9[7];
  };

  struct CScnAnimMorphKeyFrame_14
  {
    int nNameLen;
    char *pName;
    int nCountVertices;
    D3DXVECTOR3 *pPositionList;
    D3DXVECTOR3 *pNormalList;
  };

  struct D3DXQUATERNION
  {
    FLOAT x;
    FLOAT y;
    FLOAT z;
    FLOAT w;
  };

  struct CScnAnimKeyFrame_34
  {
    int index;
    D3DXQUATERNION rotation;
    char bytes_14[8];
    D3DXVECTOR3 translation;
    D3DXVECTOR3 scaling;
  };

  struct CScnFrameLister_2004
  {
    int nSize;
    CScnFrame_21C *arrPtrFrames[2048];
  };

  struct CScnAnimTrack_18
  {
    int nNameLen;
    char *pName;
    int nCountKeyframes;
    int bMatrixKeys_C;
    CScnAnimKeyFrame_34 *pAnimKeyframes;
    CScnFrame_21C *pFrame;
  };

  struct CScnMaterialSect_58
  {
    int nNameLen;
    char *szName;
    CScnMaterial_134 *pMaterial;
    CScnMaterialAttr_44 materialAttr;
    int nCountColors;
    CScnAnimMaterialColorKey_48 *pAnimMateColorKeys;
  };

  struct CScnAnimMorphKeyFrameRef_14
  {
    int index;
    int nNameLen;
    char byte_8;
    char byte_9;
    char _gapA[2];
    char *pName;
    CScnAnimMorphKeyFrame_14 *pMorphKeyFrame;
  };

  struct CScnAnimMorphClip_44
  {
    int index;
    int nMeshNameLen;
    char *pMeshName;
    CScnFrame_21C *pFrame;
    int nNameLen;
    char *pName;
    CScnAnimMorphIndexSet_18 *pMorphIndexSet;
    int nCountKeyFrameRefs;
    CScnAnimMorphKeyFrameRef_14 *pMorphKeyFrameRefs;
    int gap_24[8];
  };


  struct CScnAnimMorphIndexSet_18
  {
    int nNameLen;
    char *pName;
    int field_8;
    int nCountVertices;
    WORD *pMeshIndices;
    WORD *pMorphIndices;
  };



  struct CSceneObject
  {
    int field_0;
    char name_4[64];
    int field_44;
    int _gap48[2];
    int field_50;
    float floats_54[16];
    char _gap94[72];
    char field_DC;
    char _gapDD[3];
    char field_E0;
    char _gapE1[35];
    char bParseFlag_104;
    char _gap105;
    char szPath_106[256];
    char field_206;
    char field_207;
    CScnFrame_21C *pScnSubObj21C_208;
    CScnFrame_21C *pScnSubObj21C_20C;
    CSceneObject *pScnObj_210;
    char byte_214;
    char field_215;
    char _gap216[2];
    CScnFrame_21C *pScnFrame_218;
    int field_21C;
    int nCountMorphIndexSets;
    CScnAnimMorphIndexSet_18 *pMorphIndexSets;
    int nCountMorphKeyframes;
    CScnAnimMorphKeyFrame_14 *pMorphKeyFrames;
    int nCountMorphClips;
    CScnAnimMorphClip_44 *pMorphClips;
    int _gap238[6];
    int field_250;
    int _gap254[6];
    int field_26C;
    int field_270;
    int _gap274[5];
    float flt_288;
    int field_28C;
    float flt_290;
    int field_294;
    char field_298;
    char _gap299;
    char field_29A;
    char _gap29B[37];
    char field_2C0;
    char _gap2C1[3];
    char nCount_2C4;
    char _gap2C5[3];
    CScnSubLight_174 *ptr_2C8;
    int field_2CC;
    int field_2D0;
    int field_2D4;
    int field_2D8;
    int field_2DC;
    int field_2E0;
    int field_2E4;
    CScnSubObject_10 field_2E8;
    float fogStart_2F8;
    float fogEnd_2FC;
    DWORD fogColor_300;
    float sum_304;
    int nCountMaterials_308;
    CScnMaterial_134 *pMaterials_30C;
    int nCountMaterials_310;
    CScnMaterialSect_58 *pMaterialSect_314;
    int nCountSection2_318;
    CScnXASection2_38 *pSection2_31C;
    int nCountSection4_320;
    CScnXASection4_10 *pSections4_324;
    int _gap328;
    int nCountTracks_32C;
    CScnAnimTrack_18 *pAnimationTracks_330;
    int field_334;
    void *ptr_338;
    int field_33C;
    int field_340;
    void *ptr_344;
    int field_348;
    int field_34C;
    int _gap350[15];
    int field_38C;
    int field_390;
    int field_394;
    float flt_398;
    CScnAnimAnimationClips_1C034 scnAnimClipz_39C;
    int nCountArrFrames;
    CScnFrame_21C *pArrFrames;
    int field_1C3D8;
    CScnSub_S90 *pScnSub_S90_1C3DC;
    D3DMATRIX mat4x4_1C3E0;
    float fAlpha_1C420;
    int nAlphaFlags_1C424;
    CNeckData neck_1C428;
    CEyesData eyes_1C5E8;
    int nXxFormat;
    int nXAFormat_1C99C;
    int xlType_1C9A0;
    int field_1C9A4;
    char bRenderable_1C9A8;
    char _gap1C9A9[3];
  };


  struct ISBLogoSceneVtbl
  {
    void (__fastcall *SBLogoScene__Destroy_544C90)(SBLogoScene *This, int edx, char);
  };

  struct SBLogoScene
  {

    ISBLogoSceneVtbl *lpVtbl;
    CStructImage2D_80 *spriteLogos_4[2];
    int nTimeMs_C;
    char bSoundLoaded_10;
    char field_11;
    char _gap12[2];
    CSBZGlobal *pGlobal;
    CGameData *pGameData;
    CSBGameCore *pGameCore1;
    CSBGameCore *pGameCore2;
    CSceneRenderMgr *pSceneRenderMgr;
    CMouseState *pMouseState0;
    CSB_CameraBase *pCameraBase;
    CSB_Key *pKey;
    CSB_Path *pPath;
    CSB_Sound *pSound;
  };

  // Sprite list controller embedded in SBTitleScene (LoadLst_492060 target).
  struct CISE_SpriteCtrl
  {
    void *lpVtbl;                       // CSpriteCtrlVtbl*
    CSpriteSheet *pSpriteSheet_4;       // loaded tex/sp/col arrays
    int struct_collis_8;
    int field_C;
    int field_10;
    int field_14;
    int field_18;
    int nSpLstCount_1C;
    int field_20;
  };

  struct CSB_SpriteCtrl
  {
    CISE_SpriteCtrl spriteCtrl_0;
    CVectorT4 vec4_24;
  };

  // Camera setup block passed to CCameraNormal::SetCameraCalc (vtable+0x50).
  struct CCameraCalc
  {
    void *lpVtbl;                       // ICameraCalcVtbl*
    float fPitch_4;
    float fYaw_8;
    float fRoll_C;
    float fEyePullbackZ_10;             // camera pull-back distance
    float flt_14;                       // unknown scale factor
    float fPosX_18;
    float fPosY_1C;
    float fPosZ_20;
    D3DMATRIX mat4x4_24;                // orientation
    D3DMATRIX *pMatOverride_64;         // optional matrix override
  };

  struct CCameraKeyParam // size 0x10
  {
    void *lpVtbl;
    float flt_4;
    float flt_8;
    float flt_C;
  };

  struct CCameraNormal;
  struct ICameraNormalVtbl
  {
    void (__thiscall *Destroy_485EC0)(CCameraNormal *This, char);
    int (__thiscall *CCameraNormal__method_4_6475B0)(CCameraNormal *This);
    char (__thiscall *CCameraNormal__method_8_647830)(CCameraNormal *This, int, CString *, CPackFormatSecret *, char, CString *, char);
    char (__thiscall *CCameraNormal__method_C_6478D0)(CCameraNormal *This);
    int (__thiscall *CCameraNormal__method_10_647930)(CCameraNormal *This, BYTE *, int, int, int, int);
    char (__thiscall *CCameraNormal__method_14_647A80)(CCameraNormal *This, BYTE *, unsigned int);
    char (__thiscall *CCameraNormal__method_18_648030)(CCameraNormal *This, int, int, float, float, float);
    char (__thiscall *CCameraNormal__method_1C_6486A0)(CCameraNormal *This, float, float, float);
    char (__thiscall *CCameraNormal__method_20_648870)(CCameraNormal *This, float);
    char (__thiscall *CCameraNormal__method_24_648900)(CCameraNormal *This, float);
    char (__thiscall *CCameraNormal__method_28_648A10)(CCameraNormal *This, float);
    char (__thiscall *CCameraNormal__method_2C_648B20)(CCameraNormal *This, float);
    char (__thiscall *CCameraNormal__method_30_648C30)(CCameraNormal *This, float);
    char (__thiscall *CCameraNormal__method_34_648CD0)(CCameraNormal *This, float);
    char (__thiscall *Update_648D70)(CCameraNormal *This);
    char (__stdcall *CCameraNormal__method_3C_6491A0)(int, int, char);
    int (__thiscall *ApplyCalc_485CF0)(CCameraNormal *This);
    int (__thiscall *CCameraNormal__method_44_485E00)(CCameraNormal *This, int);
    int (__thiscall *CCameraNormal__method_48_485E20)(CCameraNormal *This, int);
    int (__thiscall *CCameraNormal__method_4C_485E40)(CCameraNormal *This, int);
    int (__thiscall *SetCameraCalc_485E60)(CCameraNormal *This, CCameraCalc*);
    int (__thiscall *CCameraNormal__method_54_485E80)(CCameraNormal *This, int);
    int (__thiscall *CCameraNormal__method_58_485EA0)(CCameraNormal *This, int);
  };
   
  struct CCameraInfo // size 0x40
  {
    void *lpVtbl;
    int field_4;
    int field_8;
    int field_C;
    int field_10;
    int field_14;
    int field_18;
    int field_1C;
    int field_20;
    int field_24;
    int field_28;
    int field_2C;
    float field_30;
    float field_34;
    char field_38;
    char field_39;
    char field_3A;
    char field_3B;
    char field_3C;
    char field_3D;
    char field_3E;
    char field_3F;
  };


  struct CCameraNormal // size 0x26C
  {
    ICameraNormalVtbl *lpVtbl;
    char field_4;
    char _gap5[3];
    int field_8;
    char field_C;
    char bNotDrawCenter;
    char field_E;
    char _gapF;
    void *field_10;
    D3DMATRIX mat4x4_14;
    D3DMATRIX mat4x4_54;
    D3DMATRIX mat4x4_94;
    CCameraKeyParam camKeyParam_D4;
    CCameraKeyParam camKeyParam_E4;
    CCameraKeyParam camKeyParam_F4;
    CCameraKeyParam camKeyParam_104;
    CCameraKeyParam camKeyParam_114;
    CCameraKeyParam camKeyParam_124;
    CCameraKeyParam camKeyParam_134;
    CCameraKeyParam camKeyParam_144;
    CCameraInfo CamInfo_154;
    CCameraCalc *pCameraCalc_194;
    CCameraCalc CameraCalc_198;
    CCameraCalc CameraCalc_200;
    int field_268;
  };

  struct CSB_CameraInfo;
  struct ISB_CameraInfoVtbl
  {
    CSB_CameraInfo *(__thiscall *Destroy_41B590)(CSB_CameraInfo *This, char bFree);
    CSB_CameraInfo *(__stdcall *Copy_41B340)(CSB_CameraInfo *pDest, CSB_CameraInfo *pSrc);
  };


  struct CSB_CameraInfo
  {
    ISB_CameraInfoVtbl *lpVtbl;
    float field_4;
    int field_8;
    int field_C;
    int field_10;
    float field_14;
    int field_18;
    int field_1C;
    int field_20;
    int field_24;
    int field_28;
    int field_2C;
    float flt_30;
    float flt_34;
    char field_38;
    char field_39;
    char field_3A;
    char field_3B;
    char field_3C;
    char field_3D;
    char field_3E;
    char field_3F;
    char field_40;
    char field_41;
    char field_42;
    char field_43;
    char field_44;
    char field_45;
    char _gap46[2];
  };

  struct CSB_CameraNormal : public CCameraNormal // size 0x2BC
  {
    CSB_CameraInfo CameraInfo;
    int field_2B4;
    char field_2B8;
    char _gap2B9[2];
    char field_2BB;
  };

  struct CCameraKeyCfg;

  struct ICameraKeyCfgVtbl
  {
    void (__thiscall *Destroy_403140)(CCameraKeyCfg *This, char);
    char (__thiscall *CCameraKeyCfg__method_4_647270)(CCameraKeyCfg *This);
    char (__thiscall *CCameraKeyCfg__method_8_6472C0)(CCameraKeyCfg *This);
  };


  struct CCameraKeyCfg
  {
    ICameraKeyCfgVtbl *lpVtbl;
    char field_4;
    char field_5;
    char field_6;
    char field_7;
    char field_8;
    char field_9;
    char field_A;
    char field_B;
    char field_C;
    char field_D;
    char field_E;
    char field_F;
    char field_10;
    char field_11;
    char field_12;
    char field_13;
    char field_14;
    char field_15;
    char field_16;
    char field_17;
    char field_18;
    char field_19;
    char field_1A;
    char _gap1B;
  };


  struct CCameraBase;
  struct ICameraBaseVtbl
  {
    CSB_CameraBase *(__thiscall *CCameraBase__method_0_403530)(CCameraBase *This, char);
    char (__thiscall *CCameraBase__method_4_649330)(CCameraBase *This, CSB_CameraNormal *pSBCameraNormal, CCameraKeyCfg *pCameraKeyCfg);
    char (__thiscall *CCameraBase__method_8_6493E0)(CCameraBase *This);
    int (__thiscall *CCameraBase__method_C_649490)(CCameraBase *This, int, int, int, int);
    int (__thiscall *CCameraBase__method_10_6494E0)(CCameraBase *This, int);
    int (__thiscall *CCameraBase__method_14_4034B0)(CCameraBase *This, int, int, int, int, int);
    int (__thiscall *Update_4034F0)(CCameraBase *This);
    int (__thiscall *CCameraBase__method_1C_403510)(CCameraBase *This);
  };


  struct CCameraBase
  {
    ICameraBaseVtbl *lpVtbl;
    CSB_CameraNormal *pSBCameraNormal;
    CCameraKeyCfg *pCameraKeyCfg;
  };

  struct CSB_CameraBase: public CCameraBase
  {
    char field_C;
    char field_D;
    char _gapE[2];
  };

  struct ISBTitleSceneVtbl
  {
    void *(__thiscall *Destroy_501000)(void *This, char);
  };

  struct SBTitleScene
  {
    ISBTitleSceneVtbl *lpVtbl;                       // ISBTitleSceneVtbl*
    CSB_SpriteCtrl pSpriteCtrl;         // title sprite lists (LoadLst_492060)
    CSceneObject *pScnObj_38;       // scene_title.xx object (+ .xa animation)
    char bSaveFlag_3C;                  // LoadSave_500E10: any save data found
    char bGirlFlag_3D;                  // LoadSave_500E10: a save has girl data
    char nPhase_3E;                     // title state machine: 0=intro anim, 1=menu, 2=item picked, 3=fade back, 4=quit confirm
    char nMenuItem_3F;                  // selected title menu item (0..4)
    float fSwitchTime_40;               // anim time threshold set when a menu item is picked
    int nGirlIndex_44;                  // random title-voice girl (0..4, -1 = load failed)
    CSBZGlobal *pGlobal;                // +0x48, same context tail as SBLogoScene
    CGameData *pGameData;               // +0x4C
    CSBGameCore *pGameCore1;            // +0x50
    CSBGameCore *pGameCore2;            // +0x54
    CSceneRenderMgr *pSceneRenderMgr;   // +0x58
    CMouseState *pMouseState0;          // +0x5C
    CSB_CameraBase *pCameraBase;        // +0x60
    CSB_Key *pKey;                      // +0x64
    CSB_Path *pPath;                    // +0x68
    CSB_Sound *pSound;                  // +0x6C
    CSB_GameInfo *pGameInfo;            // +0x70
    CSB_CursorCtrl *pCursorCtrl;        // +0x74
    char field_78;
    char _gap79[3];
  };


#pragma pack(pop)

  void AssertStructSize();

  std::string_view SceneToString(ESBZScene scene);

  typedef bool(*EnumerateSceneCb)(ESBZScene scene, std::string_view name);

  void EnumerateScenes(EnumerateSceneCb callback);

  extern CSBZGlobal &g_SBZGlobal;
  extern int &g_nTestSceneMode_86EA5C;

  extern char(__cdecl*InitScene_4951A0)( ESBZScene nNextSceneID, unsigned __int8 nStackOp, unsigned __int8 nSceneState, unsigned __int8 nTransition, int nFadeInMs, int nFadeOutMs);
  extern CSBZGlobal* (__cdecl* GetSBZGlobal_4052B0)(int nUnused);
  extern void(__thiscall* CSB_GameInfo__SetLoadSceneMode_4981B0)(CSB_GameInfo* pGameInfo, char nMode);
  extern void(__thiscall* CString__SetStringOrByResID_402C50)(CString* This, const char* Str);
  extern CString*(__thiscall* CString__SetStringOrByResourceID)(CString*, const char*);
 
  extern void(__thiscall* CString__Destructor1)(CString* This);
  extern LPVOID(__cdecl*MemAllocate_719FA0)(SIZE_T dwBytes);
  extern void(__cdecl* MemFree_71A030)(void* lpMem);
  extern bool (*LogPrintF_416630)(char nSeverity, char nLevel, bool bLogging, const char* Format, ...);
  extern void(__cdecl* DebugPrintSource_416940)(const char* SourceFilePath, int nLineNo);
  extern void (__cdecl *ShowErrors_416810)(int, const char*, char *, char *);

  // Path builders + end-of-Init frame setup, defined in logoscene.cpp.
  extern char* (*CSB_Path__AppendFileNameFormat)(CSB_Path* pPath, char* pOut, unsigned int nSize, const char* Format, ...);
  extern char* (*CSB_Path__AppendFormat2)(CSB_Path* This, char* pOut, unsigned int nSize, const char* Format, ...);
  extern HRESULT(__cdecl* SetFogEnable_6F32A0)(DWORD value_a1);
  extern void(__cdecl* SetupSceneFog_6F3330)(CSceneRenderMgr* pSceneRenderMgr);
  extern void (*Do3D_6FA2A0)(CSceneRenderMgr* pRenderMgr, int nDeltaMs, char a4, char a5);
  extern void (*UpdateTimeDelta_709820)();
  extern int (__cdecl *GetTimeComulative_709940)();
  extern void (__cdecl *UpdateFrameTiming_696220)(float *pOutFPS, int *pOutDeltaMs, int dwCurrentTime);
  extern HRESULT(__thiscall* CSB_Sound__PlaySound_49FB50)(CSB_Sound* This, int Category, int nIndex, char bMode, char bLoop);

  // Key polling, defined in logoscene.cpp.
  extern bool(__thiscall* CSB_Key__PollLogicalKeys)(CSB_Key* This);
  extern bool (*CSB_Key__AnyKeyTriggered)(CSB_Key* pKey, int nKeyCount, ...);

};
