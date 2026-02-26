# QiyamWatch - ساعة القيام

جهاز قراءة القرآن للقيام الليلي بدون استخدام الهاتف.

## المميزات

- عرض صفحات القرآن من بطاقة SD
- تنقل بالسحب (Swipe) يمين/يسار
- تقليب تلقائي للصفحات (Auto-next)
- وضع ليلي بسطوع منخفض
- حفظ آخر صفحة مقروءة
- مؤشر البطارية

## المتطلبات

### الهاردوير
- Waveshare ESP32-S3-Touch-LCD-2.8
- بطاقة microSD (FAT32)

### السوفتوير
- Arduino IDE 2.x
- ESP32 Board Package (v3.0.0+)
- LVGL Library (v8.3.x)

## التثبيت

### 1. إعداد Arduino IDE

1. قم بتثبيت [Arduino IDE](https://www.arduino.cc/en/software)
2. أضف ESP32 boards من Board Manager:
   - File → Preferences → Additional Boards Manager URLs
   - أضف: `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
3. Tools → Board → Boards Manager → ابحث عن "esp32" وثبته

### 2. تثبيت مكتبة LVGL

1. انسخ مجلد `lvgl` من:
   `ESP32-S3-Touch-LCD-2.8-Demo/Arduino/libraries/lvgl`
2. ضعه في:
   `Documents/Arduino/libraries/lvgl`
3. انسخ ملف `lv_conf.h` من مجلد QiyamWatch إلى:
   `Documents/Arduino/libraries/lv_conf.h` (بجانب مجلد lvgl)

### 3. إعداد بطاقة SD

1. هيّئ البطاقة كـ FAT32
2. أنشئ مجلد باسم `quran` في الجذر
3. حمّل صور القرآن من:
   - https://github.com/GovarJabbar/Quran-PNG
4. ضع الصور في مجلد quran بالتسمية: `001.png`, `002.png`, ... `604.png`

### 4. رفع الكود

1. افتح `QiyamWatch.ino` في Arduino IDE
2. اختر Board: "ESP32S3 Dev Module"
3. اختر Port المناسب
4. اضغط Upload

## إعدادات Board في Arduino IDE

```
Board: ESP32S3 Dev Module
USB CDC On Boot: Enabled
CPU Frequency: 240MHz
Flash Mode: QIO
Flash Size: 16MB
Partition Scheme: Default 4MB with spiffs
PSRAM: OPI PSRAM
```

## هيكل المشروع

```
QiyamWatch/
├── QiyamWatch.ino          # الملف الرئيسي
├── Config.h                # الإعدادات والثوابت
├── StateManager.h/cpp      # حفظ واسترجاع الحالة
├── PageManager.h/cpp       # إدارة صفحات القرآن
├── PowerManager.h/cpp      # إدارة الطاقة والسطوع
├── UI_Screens.h/cpp        # واجهات المستخدم
├── LVGL_FS.h/cpp           # نظام ملفات LVGL
├── lv_conf.h               # إعدادات LVGL
├── Display_ST7789.h/cpp    # درايفر الشاشة
├── Touch_CST328.h/cpp      # درايفر اللمس
├── SD_Card.h/cpp           # درايفر بطاقة SD
├── BAT_Driver.h/cpp        # درايفر البطارية
├── PWR_Key.h/cpp           # درايفر زر الطاقة
├── I2C_Driver.h/cpp        # درايفر I2C
├── LVGL_Driver.h/cpp       # درايفر LVGL
└── SD_CARD_CONTENT/        # محتوى بطاقة SD
    └── quran/              # ضع صور القرآن هنا
```

## التحكم

### الشاشة الرئيسية
- **استمرار القراءة**: يفتح آخر صفحة مقروءة
- **الذهاب لصفحة**: اختيار صفحة معينة
- **الإعدادات**: تعديل السطوع والخيارات

### شاشة القراءة
- **سحب يسار**: الصفحة التالية
- **سحب يمين**: الصفحة السابقة
- **سحب لأعلى**: فتح الإعدادات
- **سحب لأسفل**: العودة للرئيسية
- **ضغط مطول**: فتح الإعدادات

### الإعدادات
- **السطوع**: 5% - 100%
- **التقليب التلقائي**: 0 (معطل) إلى 300 ثانية
- **الوضع الليلي**: تشغيل/إيقاف

## مصادر صور القرآن

| المصدر | الرابط |
|--------|--------|
| Quran-PNG (موصى به) | https://github.com/GovarJabbar/Quran-PNG |
| QuranHub | https://github.com/QuranHub/quran-pages-images |
| Internet Archive | https://archive.org/details/quran-mushaf-almadinah-hafs |

## استكشاف الأخطاء

### "SD card not found"
- تأكد من إدخال البطاقة بشكل صحيح
- تأكد من تهيئة البطاقة كـ FAT32

### "Quran folder not found"
- تأكد من وجود مجلد `quran` في جذر البطاقة

### الشاشة بيضاء
- تأكد من توصيل الشاشة بشكل صحيح
- جرب إعادة رفع الكود

### الصور لا تظهر
- تأكد من تسمية الملفات بشكل صحيح (001.png وليس 1.png)
- تأكد من أن الصور بصيغة PNG

## الترخيص

MIT License

## المساهمة

المساهمات مرحب بها! افتح Issue أو Pull Request.

---

بارك الله فيك وجعل هذا المشروع في ميزان حسناتك 🤲
