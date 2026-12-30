#pragma once

#include "CoreMinimal.h"

// All player-facing text in 12 languages. Persian is the default.
// Order: 0 Persian, 1 English, 2 Arabic, 3 Turkish, 4 Russian,
// 5 Spanish, 6 French, 7 German, 8 Chinese (Simplified), 9 Japanese,
// 10 Korean, 11 Portuguese. Press L in game to cycle, or pick with
// number keys on the start menu.
enum class EFogLanguage : uint8
{
    Persian = 0, English, Arabic, Turkish, Russian, Spanish,
    French, German, Chinese, Japanese, Korean, Portuguese,
    Count
};

enum class EFogString : uint16
{
    Health, Stamina, Stage, Objective, Notes, Ammo, RadioStatic,
    Controls, Skip, ChooseLanguage, LanguageHint, DeadTitle, DeadHint,
    WinCredit, WinHint, EndingEscapeTitle, EndingReplaceTitle,
    EndingTruthTitle,
    ObjStart, ObjS1P2, ObjS2P1, ObjS2P3, ObjS3P1, ObjS3P3, ObjS4P1,
    ObjS4P3, ObjS5P1, ObjS5P3, ObjDone,
    MsgNoFlashlight, MsgTouched, MsgDead, MsgFlashlight, MsgClinicKey,
    MsgSchoolKey, MsgHotelKey, MsgPistol, MsgAmmo, MsgNoAmmo,
    MsgReloading, MsgEnemyDown, MsgTruth, MsgLanguage,
    Gate1Locked, Gate1Open, Gate2Locked, Gate2Open, Gate3Locked,
    Gate3Open, Gate4Locked, Gate4Open, HotelLocked, HotelOpen,
    ShrineLocked, ShrineOpen,
    Open1, Open2, Open3, Open4,
    Stage2Title, S2L1, S2L2, Stage3Title, S3L1, S3L2,
    Stage4Title, S4L1, S4L2, Stage5Title, S5L1, S5L2,
    EndEscape1, EndEscape2, EndEscape3,
    EndReplace1, EndReplace2, EndReplace3,
    EndTruth1, EndTruth2, EndTruth3, TheEnd,
    TruthTitle, TruthBody,
    Note1Title, Note1Body, Note2Title, Note2Body, Note3Title, Note3Body,
    Note4Title, Note4Body, Note5Title, Note5Body, Note6Title, Note6Body,
    Note7Title, Note7Body, Note8Title, Note8Body, Note9Title, Note9Body,
    Note10Title, Note10Body, Note11Title, Note11Body, Note12Title,
    Note12Body, Note13Title, Note13Body, Note14Title, Note14Body,
    Note15Title, Note15Body, Note16Title, Note16Body,
    Count
};

class FFogTownStrings
{
public:
    static EFogLanguage CurrentLanguage;
    static const TCHAR* Get(EFogString Key);
    static const TCHAR* LanguageNativeName(EFogLanguage Language);
    static bool IsRightToLeft(EFogLanguage Language);
};
