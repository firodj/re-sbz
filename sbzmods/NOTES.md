# SBZ

## Game Flow

## Dialog Scene

1. Push the script into GameInfo.vecT24ScriptInfo_88D4
2. InitScene_4951A0 with DIALOG_SCENE.
3. create CIS_ScrPlayer at SBScriptScene::Init_54A740
4. All .txt replaced into .sdt
5. CIS_ScrPlayer::LoadAsSDT_4442C0

## Old way to Debug

```
$(SolutionDir)\SB3ImGuiHook\$(Configuration)\Injector2 $(Configuration) $(Platform).exe
-dll "$(TargetPath)" -exe "$(APPEXE)"
```