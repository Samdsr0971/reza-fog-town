# Fog Town v0.2.0 — شهر بزرگ، پنج مرحله، دمو

نسخه بزرگ **Fog Town** با Unreal Engine 5، ساخته Samdsr0971.
بازی اوریجیناله؛ از سبک بازی‌های ترسناک روان‌شناختی الهام گرفته، ولی هیچ
فایل، اسم یا داستانی از بازی دیگه‌ای نداره.

## چی جدید شده

- **شهر بزرگ:** از یه خیابون شد یه شهر کامل ۶×۶ بلوک (حدود ۱۴۴×۱۴۴ متر)
  با خیابون‌های شبکه‌ای، ساختمون‌های زیاد با پنجره‌های روشن و خاموش،
  چراغ خیابون، ماشین‌های متروکه و میدان مرکزی.
- **پنج مرحله، هر کدوم سه بخش:**
  ۱) ورودی شهر و چراغ‌قوه ۲) خیابون اصلی و کلید درمانگاه
  ۳) درمانگاه و کلید مدرسه ۴) مدرسه و کلید هتل
  ۵) هتل میرا، حقیقت و فرار از مه.
  بین محله‌ها دروازه‌های قفل‌شده‌ست که با آیتم هر مرحله باز می‌شن.
- **دمو/فیلم داخل بازی:** فیلم شروع با حرکت دوربین توی مه و عنوان
  FOG TOWN، دمو کوتاه اول هر مرحله، و فیلم پایان با تیتراژ.
  با Esc یا Enter رد می‌شن.
- **داستان کامل:** برگشتی به شهرت، رادیو نزدیک خاطره‌های تاریک و موجودات
  خش‌خش می‌کنه، تکه‌های گذشته رو جمع می‌کنی تا بفهمی چرا موندی.
- موجودات بیشتر توی محله‌ها، یادداشت‌های داستانی هر مرحله، هدف مرحله
  روی صفحه، صفحه برد و باخت.

## اجرا

Unreal Engine 5 رایگان از Epic Games Launcher + Visual Studio 2022
Community با Game development with C++. روی `FogTown.uproject` دوبار
کلیک کن، Yes بزن تا ماژول ساخته بشه، Play رو بزن. کل شهر خودش ساخته
می‌شه.

کنترل: WASD حرکت، موس نگاه، Shift دویدن، Space پرش، F چراغ‌قوه،
E تعامل، Esc رد کردن دمو.

## راستش رو بگم

پروژه بدون دسترسی به خود Unreal نوشته شده و هنوز کامپایل/اجرا نشده؛
اولین اجرا روی کامپیوتر تو تست واقعیشه و اگه خطای کامپایل دیدی عکسش رو
بفرست تا اصلاح بشه. مدل‌ها ساده‌ان (جعبه و رنگ تخت) و حس ترس از مه غلیظ
و نورپردازیه، نه مدل AAA. صدا فعلاً نداره؛ خش‌خش رادیو تصویریه.

---

# Fog Town v0.2.0 — Big City, Five Stages, Cutscenes

- **Big city:** 6×6 blocks (~144m × 144m), road grid, many buildings with
  lit/dark windows, streetlights, abandoned cars, central square.
- **Five stages, three parts each:** entrance/flashlight, main
  street/clinic key, clinic/school key, school/hotel key, Hotel
  Mira/truth/escape. Locked district gates between stages.
- **In-engine cutscenes:** opening title cinematic, stage-intro films,
  ending film with credits. Esc/Enter skips.
- More creatures, story notes per stage, HUD stage/objective, win/lose
  screens.
- Honest limits: not compiled/run in UE yet (first build on your PC is
  the test), placeholder geometry, no audio yet.
