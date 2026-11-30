# Game 2.50 API verification

The vanilla and modded REDS v14 bundles supplied by the tester were inspected locally via their definition and CName tables, using the redscript bundle format. No game cache, address map or SDK binary is committed here.

| Script class / method | Return | Kind |
| --- | --- | --- |
| PlayerSystem.GetLocalPlayerMainGameObject() | ref<GameObject> | native |
| PlayerPuppet.IsInCombat() | Bool | scripted |
| PlayerPuppet.GetMountedVehicle() | ref<VehicleObject> | scripted |
| VehicleObject.IsPlayerDriver() | Bool | native |
| VehicleObject.GetRecord() | wref<Vehicle_Record> | native |
| Vehicle_Record.DisplayName() | CName | native |
| GetLocalizedTextByKey(CName) | String | native global |
| ScriptableSystemsContainer.Get(CName) | ref<ScriptableSystem> | native |
| PreventionSystem.GetHeatStageAsInt() | Uint32 | scripted |
| PreventionSystem.GetCurrentDistrict() | wref<District> | scripted |
| District.GetDistrictRecord() | ref<District_Record> | scripted |
| District_Record.LocalizedName() | String | native |
| District_Record.ParentDistrict() | wref<District_Record> | native |
| PlayerDevelopmentSystem.GetDevelopmentData(ref<GameObject>) | ref<PlayerDevelopmentData> | scripted |
| PlayerDevelopmentData.GetProficiencyLevel(gamedataProficiencyType) | Int32 | scripted |
| PlayerDevelopmentData.GetLifePath() | gamedataLifePath | scripted |

Names in this table are script aliases. Native RTTI names are mapped via the pinned RED4ext SDK. Live signature checks are still required and missing values are omitted. Progression enum values Level=14 and StreetCred=17; heat stages 0..5. The 0.2.2 log confirmed player/mounted/driver sampling and four successful Discord requests (22–151ms). 0.3.0 adds the above probes; Windows native compilation and in-game verification are pending.

The address JSON is not used for hardcoded offsets. The 16-byte .ts cache is not a script source. Quest, radio, photo mode and detailed menus remain unimplemented; their APIs need further verification.

## 0.5.0 signatures verified in vanilla and modded REDS v14

- VehicleObject.IsRadioReceiverActive(): Bool; GetRadioReceiverStationName(), GetRadioReceiverTrackName(): CName (native).
- PlayerPuppet.GetPocketRadio(): ref<PocketRadio>; PocketRadio.IsActive(): Bool, GetStationName(), GetTrackName(): CName (scripted).
- JournalManager.GetTrackedEntry(): wref<JournalEntry>; GetParentEntry(wref<JournalEntry>): wref<JournalEntry>; JournalQuest.GetTitle(ref<IJournalManager>): String (native).
- PreventionSystem.m_districtManager: ref<DistrictManager>; DistrictManager.GetCurrentDistrict(): wref<District>; District.m_districtRecord: ref<District_Record>. Read only with RTTI checks. District localization remains a runtime test.

### 0.5.2 quest title localization

Vanilla REDS v14 declares global native `GetLocalizedText(textKey: script_ref<String>) -> String`, separate from `GetLocalizedTextByKey(hashKey: CName) -> String`. Use the SDK ScriptRef layout with inner RTTI, local value pointer and reference type name; the layout is also demonstrated by CyberEngineTweaks src/scripting/Scripting.cpp (reference implementation only). No new runtime library is linked. The 0.5.1 log confirms that journal traversal reaches JournalQuest and only localization fails.
