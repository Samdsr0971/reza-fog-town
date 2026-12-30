# Fog Town — شهر مه‌آلود

An original Unreal Engine 5 psychological-horror game by **Samdsr0971**.
A 30-hectare foggy abandoned city (~550m × 550m, 20×20 blocks), five
stages, in-engine cutscenes, a flashlight, a pistol with scarce ammo, a
radio that hisses near creatures, procedural sound, and three endings.
Inspired by the genre only — no assets, names or story from any other game.
The full story (Persian) is in [STORY_FA.md](STORY_FA.md).

## Story

Arash, a radio repairman, fled Fog Town ten years ago on the night the
secret cult **Keepers of the Fog** sacrificed the whole town — and left
his little sister Sara behind. An unsigned letter calls him back:
"Arash, the fog is ending. Come back. — Sara". The road behind him
vanishes. The creatures in the fog are the townspeople, neither alive
nor dead, waiting for someone to take their place. At Hotel Mira,
room 307, the **Mother of Fog** is waiting — and Sara is the gatekeeper
of the fog. Escape with her, take her place, or learn the Mother's true
name (collect all 16 notes) and break the ritual at the price of every
memory of Sara.

## The city

- ~550m × 550m (30.25 hectares), 20×20 blocks, hundreds of buildings,
  streetlights (about half dead), abandoned cars, dense volumetric fog.
- Five gated districts, each a stage with three parts:
  1. **Entrance** — bakery, the town arch ("POPULATION: 1"), flashlight.
  2. **Main Street** — Arash's radio shop (pistol + clinic key), train station.
  3. **Clinic** — patient files, the Chapel of the Fog, school key.
  4. **Mira Square** — dry fountain, school and swings (hotel key), cemetery.
  5. **Hotel Mira** — room 307, the cult shrine, lake pier and lighthouse.
- 20 creatures patrol the districts. The radio static (screen + sound)
  grows as they approach.
- Endings: hotel door = escape (or truth ending with all 16 notes);
  the shrine beside the hotel = replacement ending.

## Controls

| Key | Action |
|---|---|
| 1–9, 0, -, = | Choose language at start (12 languages) |
| L | Cycle language any time |
| W A S D + mouse | Move / look |
| Shift | Sprint (stamina) |
| Space | Jump |
| F | Flashlight on/off (after pickup) |
| E | Interact / pick up / open |
| Left mouse | Shoot (after pistol pickup) |
| R | Reload |
| Esc / Enter | Skip cutscene |

## Languages

Persian (default), English, Arabic, Turkish, Russian, Spanish, French,
German, Chinese (Simplified), Japanese, Korean, Portuguese. Every HUD
line, objective, note and cutscene line is translated in all 12
(`Source/FogTown/FogTownStrings.cpp`). Press **L** in game to switch.

Font note (honest): the open-license **Vazirmatn** font ships in
`Content/Fonts/` and the HUD tries to load it at runtime for
Persian/Arabic. This is best-effort and **untested in a real engine** —
Persian/Arabic letter joining and right-to-left order on the canvas may
be imperfect, and Chinese/Japanese/Korean/Russian glyphs depend on the
engine's built-in font. If text looks broken, that is the first thing
to fix after the first compile; importing Vazirmatn in the editor
(Content Browser → Import) is the fallback route.

## Sound

All sound is generated procedurally (no copyrighted audio) into
`Content/Audio/` by `Content/Python/generate_audio.py`: wind ambience,
radio static (louder near creatures), gunshot, dry fire, reload,
footsteps, creature groans, door creak, pickup, hurt, and a cutscene
drone pad. WAV files load at runtime — no editor import step needed.
**There is no recorded voice acting yet**: cutscene lines are text in
12 languages. Reza's own recorded voice, processed with game effects,
is planned for a later version.

## How to run

1. Install **Unreal Engine 5** (free) via the Epic Games Launcher
   (~30 GB; pick a drive with space). If asked, also install
   **Visual Studio 2022 Community** with "Game development with C++".
2. Download this repo as ZIP (green **Code → Download ZIP**), extract it.
3. Double-click `FogTown.uproject`. Click **Yes** to build the module;
   accept the project conversion if your engine is newer than 5.3.
4. Choose your language, watch the opening film, press **Play** flow —
   the city builds itself procedurally in C++ on an empty map.
5. If a compile error appears, screenshot it — the first build on a real
   PC is the real test.

## Honest limits

- **Not compiled or run in Unreal Engine yet** (built on a machine
  without UE). Code is written carefully against the UE 5.3 API, but
  the first compile on Reza's PC may surface errors to fix.
- Placeholder box geometry and flat colors; characters/creatures are
  simple figures without body animation. Mood comes from fog and light,
  not AAA models.
- Runtime font loading and runtime WAV playback are best-effort and
  untested in-engine (see Font note above).
- No recorded voice acting yet (see Sound above).
- Performance is designed for the fog: capped real point lights, no
  cast shadows on city boxes, shared mesh/material cache, creatures
  tick at 10 Hz. Still unmeasured until it runs.

---

# Fog Town — شهر مه‌آلود (فارسی)

بازی ترسناک روان‌شناختی اوریجینال با Unreal Engine 5، ساخته **Samdsr0971**.
شهری مه‌آلود و متروکه با وسعت ۳۰ هکتار (حدود ۵۵۰×۵۵۰ متر، ۲۰×۲۰ بلوک)،
پنج مرحله، دموهای داخل موتور، چراغ‌قوه، اسلحه با مهمات کم، رادیویی که
نزدیک موجودات خش‌خش می‌کند، صدای ساخته‌شده با کد، و سه پایان مختلف.
فقط از سبک بازی‌های این ژانر الهام گرفته؛ هیچ فایل، اسم یا داستانی از
بازی دیگری ندارد. داستان کامل در [STORY_FA.md](STORY_FA.md) است.

## داستان

آرش، تعمیرکار رادیو، ده سال پیش در شبی که فرقهٔ مخفی **«نگهبانان مه»**
تمام شهر را قربانی کرد از Fog Town فرار کرد و خواهر کوچکش سارا را جا
گذاشت. نامه‌ای بی‌امضا او را برمی‌گرداند: «آرش، مه داره تموم می‌شه.
برگرد. — سارا». جادهٔ پشت سرش ناپدید می‌شود. موجودات میان مه، مردم
شهرند؛ نه زنده، نه مرده، و منتظرند کسی جایشان را بگیرد. در هتل میرا،
اتاق ۳۰۷، **مادر مه** منتظر است — و سارا نگهبان دروازهٔ مه است. با او
فرار کن، جایش را بگیر، یا اسم واقعی مادر مه را یاد بگیر (هر ۱۶ یادداشت
را جمع کن) و طلسم را بشکن، به بهای همهٔ خاطراتت از سارا.

## شهر

- حدود ۵۵۰×۵۵۰ متر (۳۰٫۲۵ هکتار)، ۲۰×۲۰ بلوک، صدها ساختمان، چراغ‌های
  خیابان (حدود نیمی خاموش)، ماشین‌های متروکه، مهٔ غلیظ حجمی.
- پنج محلهٔ دروازه‌دار، هر کدام یک مرحله با سه بخش:
  ۱. **ورودی** — نانوایی، طاق شهر («جمعیت: ۱»)، چراغ‌قوه.
  ۲. **خیابان اصلی** — مغازهٔ رادیوی آرش (اسلحه + کلید کلینیک)، ایستگاه قطار.
  ۳. **کلینیک** — پروندهٔ بیماران، کلیسای مه، کلید مدرسه.
  ۴. **میدان میرا** — فوارهٔ خشک، مدرسه و تاب‌ها (کلید هتل)، قبرستان.
  ۵. **هتل میرا** — اتاق ۳۰۷، زیارتگاه فرقه، اسکلهٔ دریاچه و فانوس دریایی.
- ۲۰ موجود در محله‌ها گشت می‌زنند. خش‌خش رادیو (تصویر + صدا) با
  نزدیک‌شدن آن‌ها بیشتر می‌شود.
- پایان‌ها: درِ هتل = فرار (یا پایان حقیقت با هر ۱۶ یادداشت)؛
  زیارتگاه کنار هتل = پایان جایگزینی.

## کنترل‌ها

| کلید | کار |
|---|---|
| ۱ تا ۹، ۰، -، = | انتخاب زبان در شروع (۱۲ زبان) |
| L | عوض‌کردن زبان در هر لحظه |
| W A S D + موس | حرکت / نگاه |
| Shift | دویدن (نفس) |
| Space | پرش |
| F | چراغ‌قوه روشن/خاموش (بعد از برداشتن) |
| E | تعامل / برداشتن / بازکردن |
| کلیک چپ موس | شلیک (بعد از برداشتن اسلحه) |
| R | خشاب عوض‌کردن |
| Esc / Enter | ردکردن دمو |

## زبان‌ها

فارسی (پیش‌فرض)، انگلیسی، عربی، ترکی، روسی، اسپانیایی، فرانسوی، آلمانی،
چینی ساده، ژاپنی، کره‌ای، پرتغالی. همهٔ متن‌های HUD، هدف‌ها، یادداشت‌ها
و دیالوگ‌های دمو در هر ۱۲ زبان ترجمه شده‌اند
(`Source/FogTown/FogTownStrings.cpp`). در بازی با **L** زبان عوض می‌شود.

نکتهٔ فونت (صادقانه): فونت آزاد **وزیرمتن** در `Content/Fonts/` هست و HUD
سعی می‌کند برای فارسی/عربی آن را هنگام اجرا بارگذاری کند. این بهترین
تلاش است و **در موتور واقعی تست نشده** — چسبیدن حروف فارسی/عربی و ترتیب
راست‌به‌چپ روی کانوس ممکن است ناقص باشد و حروف چینی/ژاپنی/کره‌ای/روسی
به فونت داخلی موتور بستگی دارد. اگر متن خراب دیده شد، اولین چیزی است که
بعد از اولین کامپایل باید اصلاح شود؛ ایمپورت وزیرمتن در ادیتور
(Content Browser → Import) راه جایگزین است.

## صدا

همهٔ صداها با کد ساخته شده‌اند (بدون صدای کپی‌رایتی) و در `Content/Audio/`
هستند؛ اسکریپتشان `Content/Python/generate_audio.py` است: باد، خش‌خش
رادیو (نزدیک موجودات بلندتر)، شلیک، شلیک خشک، خشاب، قدم‌ها، نالهٔ
موجودات، جیرجیر در، برداشتن وسیله، آسیب، و موسیقی پس‌زمینهٔ دمو. فایل‌های
WAV هنگام اجرا بارگذاری می‌شوند و نیازی به ایمپورت در ادیتور نیست.
**هنوز صدای ضبط‌شدهٔ شخصیت‌ها وجود ندارد**: دیالوگ‌های دمو متن‌اند، در
۱۲ زبان. صدای خود رضا با افکت‌های بازی برای نسخهٔ بعدی برنامه‌ریزی شده.

## چطور اجرا شود

۱. **Unreal Engine 5** را رایگان از Epic Games Launcher نصب کن
   (حدود ۳۰ گیگ؛ درایوی با فضای کافی انتخاب کن). اگر خواست،
   **Visual Studio 2022 Community** با گزینهٔ "Game development with C++"
   را هم نصب کن.
۲. این ریپو را به‌صورت ZIP دانلود کن (دکمهٔ سبز **Code → Download ZIP**)
   و از حالت فشرده دربیاور.
۳. روی `FogTown.uproject` دابل‌کلیک کن. برای ساخت ماژول **Yes** بزن؛
   اگر موتورت از ۵٫۳ جدیدتر است، تبدیل پروژه را قبول کن.
۴. زبانت را انتخاب کن، دمو را ببین — شهر خودش با کد C++ روی نقشهٔ خالی
   ساخته می‌شود.
۵. اگر خطای کامپایل آمد، از آن عکس بگیر — اولین اجرا روی کامپیوتر واقعی
   تست اصلی است.

## محدودیت‌های صادقانه

- **هنوز در Unreal Engine کامپایل یا اجرا نشده** (روی ماشینی بدون UE
  ساخته شده). کد با دقت بر اساس API نسخهٔ ۵٫۳ نوشته شده، ولی اولین
  کامپایل روی کامپیوتر رضا ممکن است خطاهایی نشان دهد که باید اصلاح شوند.
- هندسهٔ سادهٔ جعبه‌ای و رنگ‌های تخت؛ شخصیت‌ها و موجودات شکل‌های ساده
  بدون انیمیشن بدن‌اند. فضا از مه و نور می‌آید، نه مدل‌های AAA.
- بارگذاری فونت و پخش WAV هنگام اجرا بهترین تلاش است و در موتور تست
  نشده (نکتهٔ فونت بالا را ببین).
- هنوز صدای ضبط‌شدهٔ شخصیت‌ها وجود ندارد (بخش صدا را ببین).
- کارایی برای مه طراحی شده: تعداد نورهای واقعی محدود، بدون سایه روی
  جعبه‌های شهر، کش مشترک مش/متریال، تیک موجودات ۱۰ هرتز. با این حال تا
  اجرا نشود اندازه‌گیری نشده است.
