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
// Extracted from: ScnObj_ParseXAFromMem_6EBAC0 @ 0x6EBAC0
//
// Parses a scene object's .xa animation data from a memory buffer (the .xa
// entry already unpacked from a .pp archive; reached via
// ScnObjLoadXAFromPP_70E050). The stream is a sequence of tagged sections;
// each section is preceded by a 1-byte "has" flag that is itself only
// present when the corresponding stream flag is set:
//
//   1. optional flag quintet (only when bReadFlags): 5 bytes, one per
//      section gate below (material / section2 / morph / section4 / track);
//      when bReadFlags is 0 all five default to 1,
//   2. DWORD nXAFormat (format version, stored to CSceneObject::nXAFormat_1C99C),
//   3. 1 unknown byte (read and skipped),
//   4. material section  (flag 1): byte bHas; == 1 -> XAParseMaterialSection,
//   5. section 2         (flag 2): byte bHas; == 1 -> XAParseSection2,
//   6. morph section     (flag 3): byte bHas; == 1 -> XAParseMorphSection,
//   7. section 4         (flag 4, nXAFormat >= 2 only): byte bHas;
//      == 1 -> XAParseSection4,
//   8. animation: byte bHas;
//        nXAFormat >= 3 && bHas == 0 -> XAParseAnimation,
//        bHas == 1                   -> XAParseAnimation, then
//                                      (flag 5) XAParseTrack,
//   9. ListFrames rebuilds the frame list from the parsed clips; its result
//      is the return value.
//
// Every read advances nPos by Size (the byte reads go through memcpy with
// Size == 1 - faithful to the original, which always routes through Size
// even where a constant would do).
// ----------------------------------------------------------------------------

namespace sbz {

  // --- Helper references (game code, called by address) ---------------------

  // memcpy(pDestMem, &pSrc[*nOffset], Size); *nOffset += Size; optionally
  // runs MaskUnMaskData_6ED920 (obfuscation XOR pass) when bMasked != 0.
  extern char(__cdecl* MemCopyOptMasked_695300)(BYTE* pSrc, DWORD* nOffset, BYTE* pDestMem, size_t Size, char bMasked) =
      reinterpret_cast<char(__cdecl*)(BYTE*, DWORD*, BYTE*, size_t, char)>(0x695300);

  // Per-section .xa parsers; all share the (scnObj, lpMem, &nPos) protocol
  // and update nPos past the section they consume.
  
  void (__cdecl *XAParseMaterialSection_6EE190)(CSceneObject *pScnObj, LPBYTE lpMem, DWORD *pnPos)
    = reinterpret_cast<void (__cdecl*)(CSceneObject *pScnObj, LPBYTE lpMem, DWORD *pnPos)>(0x6ee190);

  void (__cdecl *XAParseSection2_6EE580)(CSceneObject *pScnObj, LPBYTE lpData, DWORD *pnPos)
    = reinterpret_cast<void (__cdecl*)(CSceneObject *pScnObj, LPBYTE lpData, DWORD *pnPos)>(0x6ee580);

  extern int(__cdecl* XAParseMorphSection_6EEB70)(CSceneObject* pScnObj, LPBYTE lpMem, DWORD* nPos) =
      reinterpret_cast<int(__cdecl*)(CSceneObject*, LPBYTE, DWORD*)>(0x6EEB70);
  extern int(__cdecl* XAParseSection4_6F0560)(CSceneObject* pScnObj, LPBYTE lpMem, DWORD* nPos) =
      reinterpret_cast<int(__cdecl*)(CSceneObject*, LPBYTE, DWORD*)>(0x6F0560);
  extern int(__cdecl* XAParseAnimation_6EDEA0)(CSceneObject* pScnObj, LPBYTE lpMem, DWORD* nPos) =
      reinterpret_cast<int(__cdecl*)(CSceneObject*, LPBYTE, DWORD*)>(0x6EDEA0);
  extern char(__cdecl* XAParseTrack_6EBD90)(CSceneObject* pScnObj, LPBYTE lpMem, DWORD* nPos) =
      reinterpret_cast<char(__cdecl*)(CSceneObject*, LPBYTE, DWORD*)>(0x6EBD90);

  // Rebuilds the scene object's frame list from the parsed clips.
  extern int(__cdecl* ListFrames_6B4270)(CSceneObject* pScnObj) =
      reinterpret_cast<int(__cdecl*)(CSceneObject*)>(0x6B4270);

  CScnFrame_21C * (__cdecl *ScnGetFrameByNameAndChildren_6F6C40)(CSceneObject *pScnObj, char *szName)
    = reinterpret_cast<CScnFrame_21C * (__cdecl*)(CSceneObject *pScnObj, char *szName)>(0x6f6c40);
  CScnFrame_21C * (__cdecl *ScnGetSubFrameNameAndChildren_6F6CD0)(CScnFrame_21C *pScnFrame, char *szName)
    = reinterpret_cast<CScnFrame_21C * (__cdecl*)(CScnFrame_21C *pScnFrame, char *szName)>(0x6f6cd0);

  WORD (__cdecl *GetGpuCaps_6AC230)(WORD *pwOutGpuCaps)
    = reinterpret_cast<WORD (__cdecl*)(WORD *pwOutGpuCaps)>(0x6ac230);

  void (__cdecl *MaskUnMaskData_6ED920)(BYTE *pMem, unsigned int nSize)
    = reinterpret_cast<void (__cdecl*)(BYTE *pMem, unsigned int nSize)>(0x6ed920);
  void (__cdecl *AssignAnimTrackFrame_6F6B50)(CSceneObject *pScnObj)
    = reinterpret_cast<void (__cdecl*)(CSceneObject *pScnObj)>(0x6f6b50);
  bool (__cdecl *ListActiveFrames_6AC250)(CScnFrameLister_2004 *scnFrameLister_a1, CSceneObject *scnObj, bool bCheck, int nFxIdx)
    = reinterpret_cast<bool (__cdecl*)(CScnFrameLister_2004 *scnFrameLister_a1, CSceneObject *scnObj, bool bCheck, int nFxIdx)>(0x6ac250);
  bool (__cdecl *ListFilteredFrames_6AC0F0)(CScnFrameLister_2004 *subAnim2004, CScnFrame_21C *scnFrame, BOOL bCheck, int nFxIdx, bool (__cdecl *cb)(CScnFrameLister_2004 *, CScnFrame_21C *, BOOL, int))
    = reinterpret_cast<bool (__cdecl*)(CScnFrameLister_2004 *subAnim2004, CScnFrame_21C *scnFrame, BOOL bCheck, int nFxIdx, bool (__cdecl *cb)(CScnFrameLister_2004 *, CScnFrame_21C *, BOOL, int))>(0x6ac0f0);
 
  bool (__cdecl *ScnObjCallback_6AC2D0)(CScnFrameLister_2004 *a1, CScnFrame_21C *scnFrame, BOOL bCheck, int nFxIdx)
    = reinterpret_cast<bool (__cdecl*)(CScnFrameLister_2004 *a1, CScnFrame_21C *scnFrame, BOOL bCheck, int nFxIdx)>(0x6ac2d0);

  // --- Extracted function ----------------------------------------------------

  void __cdecl hook_MaskUnMaskData_6ED920(BYTE *pMem, unsigned int nSize)
  {
    ONCELOG("[SBZ:HOOK] MaskUnMaskData_6ED920\n");

    unsigned int i; // [esp+8h] [ebp-4h]

    for ( i = 0; i < nSize; ++i )
    {
      *pMem = ~*pMem;
      ++pMem;
    }
  }

  void __cdecl hook_ScnObj_ParseXAFromMem_6EBAC0(CSceneObject* pScnObj, BYTE* lpMem, char bReadFlags)
  {
    ONCELOG("[SBZ:HOOK] ScnObj_ParseXAFromMem_6EBAC0\n");

    char bFlag1;             // gate: material section "has" byte present
    char bFlag3;             // gate: morph section "has" byte present
    char bHasSection4_v6;    // "has" byte of section 4
    size_t Size;             // size of the current read, also advances nPos
    char bFlag4;             // gate: section 4 "has" byte present
    DWORD nPos;              // read cursor into lpMem
    char bHasMaterialSect_v10; // "has" byte of the material section
    char byteData_11;        // unknown byte after the format DWORD (skipped)
    char bHasSect2_v12;      // "has" byte of section 2
    char bFlag5;             // gate: track section present after animation
    char bFlag2;             // gate: section 2 "has" byte present
    char bHasAnimation_15;   // "has" byte of the animation section
    char bHasMorphSect_v16;  // "has" byte of the morph section
    unsigned int nXAFormat_17; // .xa format version

    Size = 0;
    bFlag1 = 1;
    bFlag2 = 1;
    bFlag3 = 1;
    bFlag4 = 1;
    bFlag5 = 1;
    nPos = 0;
    if (bReadFlags)
    {
      MemCopyOptMasked_695300(lpMem, &nPos, (BYTE*)&bFlag1, 1, 0);
      MemCopyOptMasked_695300(lpMem, &nPos, (BYTE*)&bFlag2, 1, 0);
      MemCopyOptMasked_695300(lpMem, &nPos, (BYTE*)&bFlag3, 1, 0);
      MemCopyOptMasked_695300(lpMem, &nPos, (BYTE*)&bFlag4, 1, 0);
      MemCopyOptMasked_695300(lpMem, &nPos, (BYTE*)&bFlag5, 1, 0);
    }

    Size = 4;
    memcpy(&nXAFormat_17, &lpMem[nPos], Size);
    nPos += Size;
    pScnObj->nXAFormat_1C99C = nXAFormat_17;

    Size = 1;
    memcpy(&byteData_11, &lpMem[nPos], Size);
    nPos += Size;

    if (bFlag1)
    {
      Size = 1;
      memcpy(&bHasMaterialSect_v10, &lpMem[nPos], Size);
      nPos += Size;
      if (bHasMaterialSect_v10 == 1)
        XAParseMaterialSection_6EE190(pScnObj, lpMem, &nPos);
    }
    if (bFlag2)
    {
      Size = 1;
      memcpy(&bHasSect2_v12, &lpMem[nPos], Size);
      nPos += Size;
      if (bHasSect2_v12 == 1)
        XAParseSection2_6EE580(pScnObj, lpMem, &nPos);
    }
    if (bFlag3)
    {
      Size = 1;
      memcpy(&bHasMorphSect_v16, &lpMem[nPos], Size);
      nPos += Size;
      if (bHasMorphSect_v16 == 1)
        XAParseMorphSection_6EEB70(pScnObj, lpMem, &nPos);
    }
    if (nXAFormat_17 >= 2)
    {
      if (bFlag4)
      {
        Size = 1;
        memcpy(&bHasSection4_v6, &lpMem[nPos], Size);
        nPos += Size;
        if (bHasSection4_v6 == 1)
          XAParseSection4_6F0560(pScnObj, lpMem, &nPos);
      }
    }

    Size = 1;
    memcpy(&bHasAnimation_15, &lpMem[nPos], Size);
    nPos += Size;

    // Format >= 3 always carries the animation section; the "has" byte only
    // decides whether the track section follows it.
    if (nXAFormat_17 >= 3 && !bHasAnimation_15)
      XAParseAnimation_6EDEA0(pScnObj, lpMem, &nPos);
    if (bHasAnimation_15 == 1)
    {
      XAParseAnimation_6EDEA0(pScnObj, lpMem, &nPos);
      if (bFlag5)
        XAParseTrack_6EBD90(pScnObj, lpMem, &nPos);
    }

    ListFrames_6B4270(pScnObj);
  }

  void __cdecl hook_XAParseMaterialSection_6EE190(CSceneObject *pScnObj, LPBYTE lpMem, DWORD *pnPos)
  {
    ONCELOG("[SBZ:HOOK] XAParseMaterialSection_6EE190\n");
    CScnMaterialSect_58 *pMaterialSect_314; // [esp+0h] [ebp-18h]
    int j; // [esp+4h] [ebp-14h]
    int k; // [esp+4h] [ebp-14h]
    int Size; // [esp+8h] [ebp-10h]
    int i; // [esp+Ch] [ebp-Ch]
    CScnMaterial_134 *pMaterials_30C; // [esp+10h] [ebp-8h]
    CScnAnimMaterialColorKey_48 *pAnimMateColorKey; // [esp+14h] [ebp-4h]

    memcpy(&pScnObj->nCountMaterials_310, &lpMem[*pnPos], sizeof(pScnObj->nCountMaterials_310));
    *pnPos += 4;
    pScnObj->pMaterialSect_314 = (CScnMaterialSect_58*) MemAllocate_719FA0(0x58 * pScnObj->nCountMaterials_310);
    pMaterialSect_314 = pScnObj->pMaterialSect_314;
    for ( i = 0; i < pScnObj->nCountMaterials_310; ++i )
    {
      memcpy(pMaterialSect_314, &lpMem[*pnPos], 4u);
      *pnPos += 4;
      Size = pMaterialSect_314->nNameLen;
      pMaterialSect_314->szName = (char*)MemAllocate_719FA0(pMaterialSect_314->nNameLen);
      memcpy(pMaterialSect_314->szName, &lpMem[*pnPos], Size);
      MaskUnMaskData_6ED920((BYTE*)pMaterialSect_314->szName, Size);
      *pnPos += Size;
      pMaterials_30C = pScnObj->pMaterials_30C;
      for ( j = 0; j < pScnObj->nCountMaterials_308; ++j )
      {
        if ( !strcmp(pMaterials_30C->pName, pMaterialSect_314->szName) )
        {
          pMaterialSect_314->pMaterial = pMaterials_30C;
          memcpy(&pMaterialSect_314->materialAttr, &pMaterials_30C->attr1, sizeof(pMaterialSect_314->materialAttr));
          break;
        }
        ++pMaterials_30C;
      }
      memcpy(&pMaterialSect_314->nCountColors, &lpMem[*pnPos], sizeof(pMaterialSect_314->nCountColors));
      *pnPos += 4;
      pMaterialSect_314->pAnimMateColorKeys = (CScnAnimMaterialColorKey_48*)MemAllocate_719FA0(0x48 * pMaterialSect_314->nCountColors);
      pAnimMateColorKey = pMaterialSect_314->pAnimMateColorKeys;
      for ( k = 0; k < pMaterialSect_314->nCountColors; ++k )
      {
        memcpy(pAnimMateColorKey, &lpMem[*pnPos], 0x44u);
        *pnPos += 0x44;
        memcpy(&pAnimMateColorKey->nTime_44, &lpMem[*pnPos], sizeof(pAnimMateColorKey->nTime_44));
        *pnPos += 4;
        ++pAnimMateColorKey;
      }
      ++pMaterialSect_314;
    }
  }

  void __cdecl hook_XAParseSection2_6EE580(CSceneObject *pScnObj, LPBYTE lpData, DWORD *pnPos)
  {
    ONCELOG("[SBZ:HOOK] XAParseSection2_6EE580\n");

    int j; // [esp+8h] [ebp-14h]
    CScnXASection2_38 *pSection2_31C; // [esp+Ch] [ebp-10h]
    size_t Size; // [esp+10h] [ebp-Ch]
    int i; // [esp+14h] [ebp-8h]
    CScnXASection2Block_8 *pBlocks_20; // [esp+18h] [ebp-4h]

    memcpy(&pScnObj->nCountSection2_318, &lpData[*pnPos], sizeof(pScnObj->nCountSection2_318));
    *pnPos += 4;
    pScnObj->pSection2_31C = (CScnXASection2_38*)MemAllocate_719FA0(0x38 * pScnObj->nCountSection2_318);
    pSection2_31C = pScnObj->pSection2_31C;
    for ( i = 0; i < pScnObj->nCountSection2_318; ++i )
    {
      memcpy(pSection2_31C, &lpData[*pnPos], 4u);
      *pnPos += 4;
      memcpy(&pSection2_31C->nLen_4, &lpData[*pnPos], sizeof(pSection2_31C->nLen_4));
      *pnPos += 4;
      Size = pSection2_31C->nLen_4;
      pSection2_31C->name_8 = (char*)MemAllocate_719FA0(Size);
      memcpy(pSection2_31C->name_8, &lpData[*pnPos], Size);
      MaskUnMaskData_6ED920((BYTE*)pSection2_31C->name_8, Size);
      *pnPos += Size;
      pSection2_31C->pScnFrame_C = ScnGetFrameByNameAndChildren_6F6C40(pScnObj, pSection2_31C->name_8);
      memcpy(&pSection2_31C->field_10, &lpData[*pnPos], sizeof(pSection2_31C->field_10));
      memcpy(&pSection2_31C->field_11, &lpData[++*pnPos], sizeof(pSection2_31C->field_11));
      memcpy(&pSection2_31C->field_14, &lpData[++*pnPos], sizeof(pSection2_31C->field_14));
      *pnPos += 4;
      memcpy(&pSection2_31C->field_18, &lpData[*pnPos], sizeof(pSection2_31C->field_18));
      memcpy(&pSection2_31C->field_19, &lpData[++*pnPos], sizeof(pSection2_31C->field_19));
      memcpy(&pSection2_31C->nSize_1C, &lpData[++*pnPos], sizeof(pSection2_31C->nSize_1C));
      *pnPos += 4;
      pSection2_31C->pBlocks_20 = (CScnXASection2Block_8*)MemAllocate_719FA0(8 * pSection2_31C->nSize_1C);
      pBlocks_20 = pSection2_31C->pBlocks_20;
      for ( j = 0; j < pSection2_31C->nSize_1C; ++j )
      {
        memcpy(pBlocks_20, &lpData[*pnPos], 4u);
        *pnPos += 4;
        memcpy(&pBlocks_20->byte_4, &lpData[*pnPos], sizeof(pBlocks_20->byte_4));
        ++*pnPos;
        ++pBlocks_20;
      }
      memcpy(&pSection2_31C->field_2D, &lpData[*pnPos], sizeof(pSection2_31C->field_2D));
      memcpy(&pSection2_31C->field_30, &lpData[++*pnPos], sizeof(pSection2_31C->field_30));
      *pnPos += 4;
      if ( (GetGpuCaps_6AC230(0) & 4) != 0 && pSection2_31C->pScnFrame_C->byFxIdx_1B0 == 3 )
        pSection2_31C->field_19 = 0;
      ++pSection2_31C;
    }
  }


  CScnFrame_21C *__cdecl hook_ScnGetFrameByNameAndChildren_6F6C40(CSceneObject *pScnObj, char *szName)
  {
    ONCELOG("[SBZ:HOOK] ScnGetFrameByNameAndChildren_6F6C40\n");
 
    CScnFrame_21C *pFrame; // [esp+0h] [ebp-10h]
    CScnFrame_21C *pScnFrame_218; // [esp+4h] [ebp-Ch]
    int i; // [esp+8h] [ebp-8h]
    CScnFrame_21C *pChild; // [esp+Ch] [ebp-4h]

    if ( !pScnObj )
      return 0;
    if ( !pScnObj->pScnFrame_218 )
      return 0;
    pScnFrame_218 = pScnObj->pScnFrame_218;
    pChild = pScnFrame_218->pFirstChild;
    for ( i = 0; i < pScnFrame_218->nChildCount; ++i )
    {
      pFrame = ScnGetSubFrameNameAndChildren_6F6CD0(pChild, szName);
      if ( pFrame )
        return pFrame;
      ++pChild;
    }
    return 0;
  }

  CScnFrame_21C *__cdecl hook_ScnGetSubFrameNameAndChildren_6F6CD0(CScnFrame_21C *pScnFrame, char *szName)
  {
    ONCELOG("[SBZ:HOOK] ScnGetSubFrameNameAndChildren_6F6CD0\n");

    CScnFrame_21C *pFrame; // [esp+0h] [ebp-Ch]
    CScnFrame_21C *pFirstChild; // [esp+4h] [ebp-8h]
    int i; // [esp+8h] [ebp-4h]

    if ( !strcmp(szName, pScnFrame->pName) )
      return pScnFrame;
    pFirstChild = pScnFrame->pFirstChild;
    for ( i = 0; i < pScnFrame->nChildCount; ++i )
    {
      pFrame = ScnGetSubFrameNameAndChildren_6F6CD0(pFirstChild, szName);
      if ( pFrame )
        return pFrame;
      ++pFirstChild;
    }
    return 0;
  }

  WORD &g_wGpuCaps_89DBB0 = *(WORD *)0x89DBB0; // WRITABLE
  WORD __cdecl hook_GetGpuCaps_6AC230(WORD *pwOutGpuCaps)
  {
    ONCELOG("[SBZ:HOOK] GetGpuCaps_6AC230\n");

    if ( pwOutGpuCaps )
      *pwOutGpuCaps = g_wGpuCaps_89DBB0;
    return g_wGpuCaps_89DBB0;
  }

  void __cdecl hook_XAParseMorphSection_6EEB70(CSceneObject *pScnObj, LPBYTE lpMem, DWORD *pnPos)
  {
    ONCELOG("[SBZ:HOOK] XAParseMorphSection_6EEB70\n");

    int m; // [esp+0h] [ebp-24h]
    int n; // [esp+0h] [ebp-24h]
    CScnAnimMorphIndexSet_18 *pMorphIndexSets; // [esp+4h] [ebp-20h]
    int ii; // [esp+8h] [ebp-1Ch]
    size_t Size; // [esp+Ch] [ebp-18h]
    int SizeA; // [esp+Ch] [ebp-18h]
    size_t SizeB; // [esp+Ch] [ebp-18h]
    size_t SizeC; // [esp+Ch] [ebp-18h]
    int SizeD; // [esp+Ch] [ebp-18h]
    size_t SizeE; // [esp+Ch] [ebp-18h]
    size_t SizeF; // [esp+Ch] [ebp-18h]
    size_t SizeG; // [esp+Ch] [ebp-18h]
    CScnAnimMorphKeyFrame_14 *pMorphKeyFrames; // [esp+14h] [ebp-10h]
    int i; // [esp+18h] [ebp-Ch]
    int j; // [esp+18h] [ebp-Ch]
    int k; // [esp+18h] [ebp-Ch]
    CScnAnimMorphClip_44 *pMorphClip_234; // [esp+1Ch] [ebp-8h]
    CScnAnimMorphKeyFrameRef_14 *pMorphKeyFrameRef_20; // [esp+20h] [ebp-4h]

    memcpy(&pScnObj->nCountMorphIndexSets, &lpMem[*pnPos], sizeof(pScnObj->nCountMorphIndexSets));
    *pnPos += 4;
    pScnObj->pMorphIndexSets = (CScnAnimMorphIndexSet_18*)MemAllocate_719FA0(0x18 * pScnObj->nCountMorphIndexSets);
    pMorphIndexSets = pScnObj->pMorphIndexSets;
    for ( i = 0; i < pScnObj->nCountMorphIndexSets; ++i )
    {
      memcpy(&pMorphIndexSets->field_8, &lpMem[*pnPos], 1u);
      memcpy(&pMorphIndexSets->nCountVertices, &lpMem[++*pnPos], sizeof(pMorphIndexSets->nCountVertices));
      *pnPos += 4;
      Size = 2 * pMorphIndexSets->nCountVertices;
      pMorphIndexSets->pMeshIndices = (WORD*)MemAllocate_719FA0(Size);
      memcpy(pMorphIndexSets->pMeshIndices, &lpMem[*pnPos], Size);
      *pnPos += Size;
      pMorphIndexSets->pMorphIndices = (WORD*)MemAllocate_719FA0(Size);
      memcpy(pMorphIndexSets->pMorphIndices, &lpMem[*pnPos], Size);
      *pnPos += Size;
      memcpy(pMorphIndexSets, &lpMem[*pnPos], 4u);
      *pnPos += 4;
      SizeA = pMorphIndexSets->nNameLen;
      pMorphIndexSets->pName = (char*)MemAllocate_719FA0(pMorphIndexSets->nNameLen);
      memcpy(pMorphIndexSets->pName, &lpMem[*pnPos], SizeA);
      MaskUnMaskData_6ED920((BYTE*)pMorphIndexSets->pName, SizeA);
      *pnPos += SizeA;
      ++pMorphIndexSets;
    }
    memcpy(&pScnObj->nCountMorphKeyframes, &lpMem[*pnPos], sizeof(pScnObj->nCountMorphKeyframes));
    *pnPos += 4;
    pScnObj->pMorphKeyFrames = (CScnAnimMorphKeyFrame_14*)MemAllocate_719FA0(0x14 * pScnObj->nCountMorphKeyframes);
    pMorphKeyFrames = pScnObj->pMorphKeyFrames;
    for ( j = 0; j < pScnObj->nCountMorphKeyframes; ++j )
    {
      memcpy(&pMorphKeyFrames->nCountVertices, &lpMem[*pnPos], sizeof(pMorphKeyFrames->nCountVertices));
      *pnPos += 4;
      SizeB = 0xC * pMorphKeyFrames->nCountVertices;
      pMorphKeyFrames->pPositionList = (D3DXVECTOR3*)MemAllocate_719FA0(SizeB);
      memcpy(pMorphKeyFrames->pPositionList, &lpMem[*pnPos], SizeB);
      *pnPos += SizeB;
      SizeC = 12 * pMorphKeyFrames->nCountVertices;
      pMorphKeyFrames->pNormalList = (D3DXVECTOR3*)MemAllocate_719FA0(SizeC);
      memcpy(pMorphKeyFrames->pNormalList, &lpMem[*pnPos], SizeC);
      *pnPos += SizeC;
      memcpy(pMorphKeyFrames, &lpMem[*pnPos], 4u);
      *pnPos += 4;
      SizeD = pMorphKeyFrames->nNameLen;
      pMorphKeyFrames->pName = (char*)MemAllocate_719FA0(pMorphKeyFrames->nNameLen);
      memcpy(pMorphKeyFrames->pName, &lpMem[*pnPos], SizeD);
      MaskUnMaskData_6ED920((BYTE*)pMorphKeyFrames->pName, SizeD);
      *pnPos += SizeD;
      ++pMorphKeyFrames;
    }
    memcpy(&pScnObj->nCountMorphClips, &lpMem[*pnPos], sizeof(pScnObj->nCountMorphClips));
    *pnPos += 4;
    pScnObj->pMorphClips = (CScnAnimMorphClip_44*)MemAllocate_719FA0(0x44 * pScnObj->nCountMorphClips);
    pMorphClip_234 = pScnObj->pMorphClips;
    for ( k = 0; k < pScnObj->nCountMorphClips; ++k )
    {
      memcpy(&pMorphClip_234->nMeshNameLen, &lpMem[*pnPos], sizeof(pMorphClip_234->nMeshNameLen));
      *pnPos += 4;
      SizeE = pMorphClip_234->nMeshNameLen;
      pMorphClip_234->pMeshName = (char*)MemAllocate_719FA0(SizeE);
      memcpy(pMorphClip_234->pMeshName, &lpMem[*pnPos], SizeE);
      MaskUnMaskData_6ED920((BYTE*)pMorphClip_234->pMeshName, SizeE);
      *pnPos += SizeE;
      pMorphClip_234->pFrame = ScnGetFrameByNameAndChildren_6F6C40(pScnObj, pMorphClip_234->pMeshName);
      memcpy(&pMorphClip_234->nNameLen, &lpMem[*pnPos], sizeof(pMorphClip_234->nNameLen));
      *pnPos += 4;
      SizeF = pMorphClip_234->nNameLen;
      pMorphClip_234->pName = (char*)MemAllocate_719FA0(SizeF);
      memcpy(pMorphClip_234->pName, &lpMem[*pnPos], SizeF);
      MaskUnMaskData_6ED920((BYTE*)pMorphClip_234->pName, SizeF);
      *pnPos += SizeF;
      for ( m = 0; m < pScnObj->nCountMorphIndexSets; ++m )
      {
        if ( !strcmp(pScnObj->pMorphIndexSets[m].pName, pMorphClip_234->pName) )
        {
          pMorphClip_234->pMorphIndexSet = &pScnObj->pMorphIndexSets[m];
          break;
        }
      }
      memcpy(&pMorphClip_234->nCountKeyFrameRefs, &lpMem[*pnPos], sizeof(pMorphClip_234->nCountKeyFrameRefs));
      *pnPos += 4;
      pMorphClip_234->pMorphKeyFrameRefs = (CScnAnimMorphKeyFrameRef_14*)MemAllocate_719FA0(0x14 * pMorphClip_234->nCountKeyFrameRefs);
      pMorphKeyFrameRef_20 = pMorphClip_234->pMorphKeyFrameRefs;
      for ( n = 0; n < pMorphClip_234->nCountKeyFrameRefs; ++n )
      {
        memcpy(&pMorphKeyFrameRef_20->byte_8, &lpMem[*pnPos], sizeof(pMorphKeyFrameRef_20->byte_8));
        memcpy(pMorphKeyFrameRef_20, &lpMem[++*pnPos], 4u);
        *pnPos += 4;
        memcpy(&pMorphKeyFrameRef_20->byte_9, &lpMem[*pnPos], sizeof(pMorphKeyFrameRef_20->byte_9));
        memcpy(&pMorphKeyFrameRef_20->nNameLen, &lpMem[++*pnPos], sizeof(pMorphKeyFrameRef_20->nNameLen));
        *pnPos += 4;
        SizeG = pMorphKeyFrameRef_20->nNameLen;
        pMorphKeyFrameRef_20->pName = (char*)MemAllocate_719FA0(SizeG);
        memcpy(pMorphKeyFrameRef_20->pName, &lpMem[*pnPos], SizeG);
        MaskUnMaskData_6ED920((BYTE*)pMorphKeyFrameRef_20->pName, SizeG);
        *pnPos += SizeG;
        for ( ii = 0; ii < pScnObj->nCountMorphKeyframes; ++ii )
        {
          if ( !strcmp(pScnObj->pMorphKeyFrames[ii].pName, pMorphKeyFrameRef_20->pName) )
          {
            pMorphKeyFrameRef_20->pMorphKeyFrame = &pScnObj->pMorphKeyFrames[ii];
            break;
          }
        }
        ++pMorphKeyFrameRef_20;
      }
      memcpy(pMorphClip_234, &lpMem[*pnPos], 4u);
      *pnPos += 4;
      ++pMorphClip_234;
    }
  }

  int __cdecl hook_XAParseSection4_6F0380(CSceneObject *scnObj, LPBYTE lpMem, DWORD *pnPos)
  {
    ONCELOG("[SBZ:HOOK] XAParseSection4_6F0380\n");

    int j; // [esp+0h] [ebp-14h]
    CScnXASection4_10 *pSection4_v5; // [esp+8h] [ebp-Ch]
    int i; // [esp+Ch] [ebp-8h]
    CScnXASection4Item_AC *pItem_4; // [esp+10h] [ebp-4h]

    memcpy(&scnObj->nCountSection4_320, &lpMem[*pnPos], sizeof(scnObj->nCountSection4_320));
    *pnPos += 4;
    scnObj->pSections4_324 = (CScnXASection4_10*)MemAllocate_719FA0(0x10 * scnObj->nCountSection4_320);
    pSection4_v5 = scnObj->pSections4_324;
    for ( i = 0; i < scnObj->nCountSection4_320; ++i )
    {
      memcpy(pSection4_v5, &lpMem[*pnPos], 4u);
      *pnPos += 4;
      pSection4_v5->pItems_4 = (CScnXASection4Item_AC*)MemAllocate_719FA0(0xAC * pSection4_v5->nCount_0);
      pItem_4 = pSection4_v5->pItems_4;
      for ( j = 0; j < pSection4_v5->nCount_0; ++j )
      {
        memcpy(pItem_4, &lpMem[*pnPos], 0x68u);
        *pnPos += 104;
        memcpy(&pItem_4->field_A8, &lpMem[*pnPos], sizeof(pItem_4->field_A8));
        *pnPos += 4;
        memcpy(pItem_4->field_68, &lpMem[*pnPos], sizeof(pItem_4->field_68));
        *pnPos += 64;
        ++pItem_4;
      }
      ++pSection4_v5;
    }
    return 1;
  }

  void __cdecl hook_XAParseAnimation_6EDEA0(CSceneObject *pScnObj, LPBYTE lpMem, DWORD *pnPos)
  {
    ONCELOG("[SBZ:HOOK] XAParseAnimation_6EDEA0\n");
   
    int j; // [esp+0h] [ebp-14h]
    int nNumClips_v5; // [esp+4h] [ebp-10h]
    CScnAnimAnimationClip_70 *pAnimClip_v6; // [esp+8h] [ebp-Ch]
    int i; // [esp+10h] [ebp-4h]

    pAnimClip_v6 = pScnObj->scnAnimClipz_39C.arrAnimClips_39C;
    if ( pScnObj->nXAFormat_1C99C > 2u )
      nNumClips_v5 = 1024;
    else
      nNumClips_v5 = 512;
    for ( i = 0; i < nNumClips_v5; ++i )
    {
      memcpy(pAnimClip_v6, &lpMem[*pnPos], 64u);
      MaskUnMaskData_6ED920((BYTE*)pAnimClip_v6, 0x40u);
      *pnPos += 64;
      memcpy(&pAnimClip_v6->speed_40, &lpMem[*pnPos], sizeof(pAnimClip_v6->speed_40));
      *pnPos += 4;
      memcpy(&pAnimClip_v6->field_44, &lpMem[*pnPos], sizeof(pAnimClip_v6->field_44));
      *pnPos += 4;
      memcpy(&pAnimClip_v6->start_48, &lpMem[*pnPos], sizeof(pAnimClip_v6->start_48));
      *pnPos += 4;
      memcpy(&pAnimClip_v6->end_4C, &lpMem[*pnPos], sizeof(pAnimClip_v6->end_4C));
      *pnPos += 4;
      memcpy(&pAnimClip_v6->field_50, &lpMem[*pnPos], sizeof(pAnimClip_v6->field_50));
      memcpy(&pAnimClip_v6->field_52, &lpMem[++*pnPos], sizeof(pAnimClip_v6->field_52));
      memcpy(&pAnimClip_v6->field_53, &lpMem[++*pnPos], sizeof(pAnimClip_v6->field_53));
      memcpy(&pAnimClip_v6->next_54, &lpMem[++*pnPos], sizeof(pAnimClip_v6->next_54));
      *pnPos += 4;
      memcpy(&pAnimClip_v6->field_58, &lpMem[*pnPos], sizeof(pAnimClip_v6->field_58));
      memcpy(&pAnimClip_v6->field_5C, &lpMem[++*pnPos], sizeof(pAnimClip_v6->field_5C));
      *pnPos += 4;
      for ( j = 0; j < 16; ++j )
      {
        memcpy(&pAnimClip_v6->char_60[j], &lpMem[*pnPos], sizeof(pAnimClip_v6->char_60[j]));
        ++*pnPos;
      }
      ++pAnimClip_v6;
    }
  }

  bool __cdecl hook_XAParseTrack_6EBD90(CSceneObject *pScnObj, LPBYTE lpMem, DWORD *pnPos)
  {
    ONCELOG("[SBZ:HOOK] XAParseTrack_6EBD90\n");
    
    CScnAnimKeyFrame_34 *pAnimKetframes_34; // eax
    CScnAnimTrack_18 *pAnimTrack_v18; // [esp+0h] [ebp-18h]
    size_t Size; // [esp+4h] [ebp-14h]
    int i; // [esp+14h] [ebp-4h]

    memcpy(&pScnObj->nCountTracks_32C, &lpMem[*pnPos], sizeof(pScnObj->nCountTracks_32C));
    *pnPos += 4;
    pAnimTrack_v18 = (CScnAnimTrack_18*)MemAllocate_719FA0(0x18 * pScnObj->nCountTracks_32C);
    pScnObj->pAnimationTracks_330 = pAnimTrack_v18;
    for ( i = 0; i < pScnObj->nCountTracks_32C; ++i )
    {
      memcpy(pAnimTrack_v18, &lpMem[*pnPos], 4u);
      *pnPos += 4;
      pAnimTrack_v18->pName = (char*)MemAllocate_719FA0(pAnimTrack_v18->nNameLen);
      Size = pAnimTrack_v18->nNameLen;
      memcpy(pAnimTrack_v18->pName, &lpMem[*pnPos], pAnimTrack_v18->nNameLen);
      MaskUnMaskData_6ED920((BYTE*)pAnimTrack_v18->pName, Size);
      *pnPos += Size;
      memcpy(&pAnimTrack_v18->nCountKeyframes, &lpMem[*pnPos], sizeof(pAnimTrack_v18->nCountKeyframes));
      *pnPos += 4;
      memcpy(&pAnimTrack_v18->bMatrixKeys_C, &lpMem[*pnPos], sizeof(pAnimTrack_v18->bMatrixKeys_C));
      *pnPos += 4;
      pAnimKetframes_34 = (CScnAnimKeyFrame_34*)MemAllocate_719FA0(0x34 * pAnimTrack_v18->nCountKeyframes);
      pAnimTrack_v18->pAnimKeyframes = pAnimKetframes_34;
      memcpy(pAnimKetframes_34, &lpMem[*pnPos], 0x34 * pAnimTrack_v18->nCountKeyframes);
      *pnPos += 0x34 * pAnimTrack_v18->nCountKeyframes;
      ++pAnimTrack_v18;
    }
    AssignAnimTrackFrame_6F6B50(pScnObj);
    return 1;
  }

  void __cdecl hook_AssignAnimTrackFrame_6F6B50(CSceneObject *pScnObj)
  {
    ONCELOG("[SBZ:HOOK] AssignAnimTrackFrame_6F6B50\n");
   

    CScnAnimTrack_18 *pTrack_330; // [esp+0h] [ebp-8h]
    int i; // [esp+4h] [ebp-4h]

    if ( pScnObj && pScnObj->nCountTracks_32C && pScnObj->pAnimationTracks_330 )
    {
      pTrack_330 = pScnObj->pAnimationTracks_330;
      for ( i = 0; i < pScnObj->nCountTracks_32C; ++i )
      {
        pTrack_330->pFrame = ScnGetFrameByNameAndChildren_6F6C40(pScnObj, pTrack_330->pName);
        ++pTrack_330;
      }
    }
  }

  void __cdecl hook_ListFrames_6B4270(CSceneObject *pScnObj)
  {
    ONCELOG("[SBZ:HOOK] ListFrames_6B4270\n");
   
    CScnFrameLister_2004 scnSubAnim; // [esp+0h] [ebp-2008h] BYREF

    memset(&scnSubAnim, 0, sizeof(scnSubAnim));
    ListActiveFrames_6AC250(&scnSubAnim, pScnObj, 0, 3);
    if ( scnSubAnim.nSize )
    {
      pScnObj->nCountArrFrames = 0;
      pScnObj->pArrFrames = (CScnFrame_21C*)MemAllocate_719FA0(4 * scnSubAnim.nSize);
      if ( pScnObj->pArrFrames )
      {
        pScnObj->nCountArrFrames = scnSubAnim.nSize;
        memset(pScnObj->pArrFrames, 0, 4 * scnSubAnim.nSize);
        memcpy(pScnObj->pArrFrames, scnSubAnim.arrPtrFrames, 4 * scnSubAnim.nSize);
      }
    }
  }
 
  bool __cdecl hook_ListActiveFrames_6AC250(
    CScnFrameLister_2004 *scnFrameLister_a1,
    CSceneObject *scnObj,
    bool bCheck,
    int nFxIdx)
  {
    ONCELOG("[SBZ:HOOK] ListActiveFrames_6AC250\n");
   
    if ( !scnObj->bRenderable_1C9A8 )
      return 1;
    if (bCheck) {
      if (0.0 == scnObj->fAlpha_1C420)
        return 1;
      if (scnObj->byte_214)
        return 1;
    }
    ListFilteredFrames_6AC0F0(scnFrameLister_a1, scnObj->pScnFrame_218, bCheck, nFxIdx, ScnObjCallback_6AC2D0);
    return 1;
  }

  bool __cdecl hook_ListFilteredFrames_6AC0F0(
    CScnFrameLister_2004 *subAnim2004,
    CScnFrame_21C *scnFrame,
    BOOL bCheck,
    int nFxIdx,
    bool (__cdecl *cb)(CScnFrameLister_2004 *, CScnFrame_21C *, BOOL, int))
  {
    ONCELOG("[SBZ:HOOK] ListFilteredFrames_6AC0F0\n");
   
    int i; // [esp+0h] [ebp-Ch]

    if ( !scnFrame )
      return 0;
    if ( cb(subAnim2004, scnFrame, bCheck, nFxIdx) && subAnim2004 )
      subAnim2004->arrPtrFrames[subAnim2004->nSize++] = scnFrame;
    for ( i = 0; i < scnFrame->nChildCount; ++i )
      ListFilteredFrames_6AC0F0(subAnim2004, &scnFrame->pFirstChild[i], bCheck, nFxIdx, cb);
    return 1;
  }

  bool __cdecl hook_ScnObjCallback_6AC2D0(CScnFrameLister_2004 *a1, CScnFrame_21C *scnFrame, BOOL bCheck, int nFxIdx)
  {
    ONCELOG("[SBZ:HOOK] ScnObjCallback_6AC2D0\n");
   

    int i; // [esp+0h] [ebp-24h]
    CScnSubMesh_11C *scnSubMesh; // [esp+10h] [ebp-14h]
    bool bHasSubMesh; // [esp+1Fh] [ebp-5h]

    if ( nFxIdx > -1 && scnFrame->byFxIdx_1B0 != nFxIdx )
      return 0;
    if ( !bCheck )
      return 1;
    if ( scnFrame->byte_1AC )
      return 0;
    if ( scnFrame->fAlpha_1A4 == 0.0 )
      return 0;
    bHasSubMesh = scnFrame->nSubMeshCount != 0;
    for ( i = 0; i < scnFrame->nSubMeshCount; ++i )
    {
      scnSubMesh = &scnFrame->pSubMeshes[i];
      if ( (scnSubMesh->bNonFill_0 & 1) != 0 )
        return 0;
      if ( scnSubMesh->pMaterial_20->attr1.diffuse.a == 0.0 )
        return 0;
    }
    return bHasSubMesh;
  }

  void register_Anim()
	{
		util::Hook(0x6EBAC0, hook_ScnObj_ParseXAFromMem_6EBAC0, "hook_ScnObj_ParseXAFromMem_6EBAC0", nullptr);
    util::Hook(0x6ac230, hook_GetGpuCaps_6AC230, "GetGpuCaps_6AC230", nullptr);
    util::Hook(0x6f6cd0, hook_ScnGetSubFrameNameAndChildren_6F6CD0, "ScnGetSubFrameNameAndChildren_6F6CD0", nullptr);
    util::Hook(0x6f6c40, hook_ScnGetFrameByNameAndChildren_6F6C40, "ScnGetFrameByNameAndChildren_6F6C40", nullptr);
    util::Hook(0x6ee580, hook_XAParseSection2_6EE580, "XAParseSection2_6EE580", nullptr);
    util::Hook(0x6ee190, hook_XAParseMaterialSection_6EE190, "XAParseMaterialSection_6EE190", nullptr);
    util::Hook(0x6ed920, hook_MaskUnMaskData_6ED920, "MaskUnMaskData_6ED920", nullptr);
    util::Hook(0x6eeb70, hook_XAParseMorphSection_6EEB70, "XAParseMorphSection_6EEB70", nullptr);
    util::Hook(0x6f0380, hook_XAParseSection4_6F0380, "XAParseSection4_6F0380", nullptr);
    util::Hook(0x6edea0, hook_XAParseAnimation_6EDEA0, "XAParseAnimation_6EDEA0", nullptr);
    util::Hook(0x6ebd90, hook_XAParseTrack_6EBD90, "XAParseTrack_6EBD90", nullptr);
    util::Hook(0x6f6b50, hook_AssignAnimTrackFrame_6F6B50, "AssignAnimTrackFrame_6F6B50", nullptr);
    util::Hook(0x6b4270, hook_ListFrames_6B4270, "ListFrames_6B4270", nullptr);
    util::Hook(0x6ac250, hook_ListActiveFrames_6AC250, "ListActiveFrames_6AC250", nullptr);
    util::Hook(0x6ac0f0, hook_ListFilteredFrames_6AC0F0, "ListFilteredFrames_6AC0F0", nullptr);
    util::Hook(0x6ac2d0, hook_ScnObjCallback_6AC2D0, "ScnObjCallback_6AC2D0", nullptr);

  }
}
