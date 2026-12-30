# Fog Town — شهر مه‌آلود

An original Unreal Engine 5 psychological-horror game by **Samdsr0971**.
A big foggy abandoned city (6×6 blocks, ~144m × 144m), five stages, in-engine
cutscenes, a flashlight, a radio that hisses near creatures, and a truth to
read before you can leave. Genre-inspired only — every name, note and model
here is original; no assets or story from any other game.

## Story

You return to the hometown that raised you. Nobody answered your letters;
the fog answered instead. Cross five districts — entrance, main street,
clinic, school, Hotel Mira — collect the pieces of the past, learn why you
stayed, and walk out of the fog.

## The 5 stages (3 parts each)

1. **The Entrance** — find the flashlight, reach the east gate, open it.
2. **Main Street** — search the shops for the clinic key, survive the first
   creature, open the clinic gate.
3. **The Clinic** — reach the clinic, take the school key from mother's
   locker, open the school gate.
4. **The School** — cross Mira Square, find the hotel key under the swings,
   open the hotel gate.
5. **Hotel Mira** — reach the hotel, read the truth in the register, open
   the hotel door and leave the fog.

Each stage opens with a short in-engine cutscene (camera glide + story text,
letterbox bars). The game opens with a title cinematic and ends with an
ending cutscene + credits. Press **Esc** or **Enter** to skip any film.

## How to play

1. Install **Unreal Engine 5** free from the Epic Games Launcher
   (~30 GB+, pick a drive with space; an RTX 5070 runs it easily).
   You also need **Visual Studio 2022 Community** with the
   "Game development with C++" workload (free) to build the C++ module.
2. Double-click `FogTown.uproject`. If asked to build the missing module,
   click **Yes**. If your engine is newer than 5.3, accept the project
   conversion.
3. Press **Play**. The whole city builds itself in code — no editor steps.

Controls: **WASD** move, **Mouse** look, **Shift** run, **Space** jump,
**F** flashlight (after you find it), **E** interact / pick up / open,
**Esc/Enter** skip cutscene.

## Honest limits

- This project was written without Unreal Engine available to compile or
  run it. The first build on your PC is the real test — if you get a
  compile error, screenshot it and it will be fixed.
- Buildings/cars/creatures are placeholder box geometry with flat colors.
  The mood comes from dense volumetric fog, Lumen lighting and the
  flashlight, not AAA models. Free Fab/Quixel assets can replace the
  placeholders later without changing the gameplay code.
- No audio files yet: radio static is visual (screen interference +
  percentage). One city, one story path, ~15–30 minutes.

---

# Fog Town — شهر مه‌آلود (فارسی)

بازی ترسناک روان‌شناختی اوریجینال با Unreal Engine 5، ساخته **Samdsr0971**.
یه شهر بزرگ مه‌آلود (۶×۶ بلوک)، پنج مرحله، دمو/فیلم داخل خود بازی،
چراغ‌قوه و رادیویی که نزدیک موجودات خش‌خش می‌کنه. فقط از سبک این ژانر
الهام گرفته؛ هیچ فایل یا داستانی از بازی دیگه‌ای نداره.

**داستان:** برمی‌گردی به شهری که بزرگت کرده. هیچ‌کس جواب نامه‌هات رو
نداده؛ مه جواب داده. از پنج محله رد شو — ورودی شهر، خیابون اصلی،
درمانگاه، مدرسه و هتل میرا — تکه‌های گذشته رو جمع کن، بفهم چرا موندی،
و از مه بیرون بیا.

**پنج مرحله، هر کدوم سه بخش:** ۱) ورودی و چراغ‌قوه ۲) خیابون اصلی و
کلید درمانگاه ۳) درمانگاه و کلید مدرسه ۴) مدرسه و کلید هتل ۵) هتل میرا،
حقیقت و فرار. اول هر مرحله یه دمو کوتاه پخش می‌شه؛ اول بازی فیلم عنوان
و آخرش فیلم پایان و تیتراژ داره. با **Esc** یا **Enter** ردشون کن.

**اجرا:** Unreal Engine 5 رو رایگان از Epic Games Launcher نصب کن
(حدود ۳۰ گیگ به بالا) و Visual Studio 2022 Community با گزینه
Game development with C++ رو هم نصب کن. بعد روی `FogTown.uproject`
دوبار کلیک کن، اگه گفت ماژول رو بسازم Yes بزن، و Play رو بزن؛ کل شهر
خودش با کد ساخته می‌شه.

**کنترل:** WASD حرکت، موس نگاه، Shift دویدن، Space پرش، F چراغ‌قوه،
E برداشتن/باز کردن، Esc رد کردن دمو.

**راستش رو بگم:** این پروژه بدون دسترسی به خود Unreal نوشته شده و
کامپایل/اجرا نشده؛ اولین اجرا روی کامپیوتر تو تست واقعیشه. مدل‌ها ساده‌ان
و حس ترس از مه و نورپردازیه، نه مدل‌های AAA. صدا هم فعلاً نداره و
خش‌خش رادیو تصویریه.
