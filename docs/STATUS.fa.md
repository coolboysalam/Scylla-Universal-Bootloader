# گزارش وضعیت توسعه — ۳۰ دسامبر ۲۰۲۶
**نسخه توسعه؛ هنوز قابل نصب به عنوان بوت‌لودر نهایی نیست.** نتایج کامپایل و تست نرم‌افزاری از آزمون واقعی برد جدا شده‌اند.

## نتایج تأییدشده
- [Build 146](https://github.com/coolboysalam/Scylla-Universal-Bootloader/actions/runs/52636424087): تولید BIN و HEX غیرفعال آزمایشی CI و بررسی ساختاری موفق.
- [Build 150](https://github.com/coolboysalam/Scylla-Universal-Bootloader/actions/runs/52636877349): تست ابزار بررسی پشتیبان حافظه موفق.
- [Build 152](https://github.com/coolboysalam/Scylla-Universal-Bootloader/actions/runs/52638052016): کامپایل و لینک اصلاحات تغذیه USB موفق.
- [Windows Build 8](https://github.com/coolboysalam/Scylla-Universal-Bootloader/actions/runs/52634537572): ساخت EXE قبلی و تست شبیه‌سازی Backup/Restore ماژول ESP32 موفق.
- ابزار INFO، تست‌های جدید و اتصال به رابط گرافیکی ویندوز ثبت شدند؛ نتیجه CI آخرین تغییرات هنوز تأیید نشده است.

## نقشه حافظه تأییدشده در سورس grblHAL
پروفایل btt_scylla_h723_tmc5160_bl128 از [Linker رسمی](https://github.com/dresco/STM32H7xx/blob/master/STM32H723VGTX_BL_FLASH.ld) استفاده می‌کند.
| بخش | آدرس | ظرفیت |
|---|---|---|
| بوت‌لودر | 0x08000000 | 128 KiB |
| فریمور | 0x08020000 | 768 KiB |
| NVS | 0x080E0000 | 128 KiB |
۳۲ بایت انتهای Application برای Manifest اختصاصی رزرو شده است؛ حداکثر حجم فریمور 786400 بایت است. فایل فریمور و تنظیمات واقعی Voron Cascade باید با همین پروفایل تطبیق داده شوند. باینری بدون بوت‌لودر قابل استفاده نیست.

## وضعیت قابلیت‌ها
| قابلیت | نتیجه |
|---|---|
| Boot Policy و Manifest و CRC | تست نرم‌افزاری موفق |
| Flash Update Manager | تست شبیه‌سازی موفق؛ اتصال عملی ناقص |
| SDMMC و FatFS و PLL2R | کامپایل و لینک موفق؛ بدون تست واقعی |
| آپدیت STM32 از USB | ناقص؛ staging و مسیر نوشتن نهایی باقی مانده |
| آپدیت STM32 از SD | منطق Streaming آماده؛ تست برد باقی مانده |
| USB CDC INFO | لینک موفق؛ ابزار کامپیوتر و GUI اضافه شد |
| ESP32 Bridge | لینک موفق؛ پیش‌فرض غیرفعال |
| Backup/Restore ESP32 | تست نرم‌افزاری موفق؛ CLI مستقیم UART، بدون تست برد |
| دریافت آپدیت GitHub | تست نرم‌افزاری موفق؛ Release سازگار واقعی منتشر نشده |
| Windows Updater | EXE قبلی ساخته شد؛ نسخه GUI جدید در انتظار تأیید |
| BIN و HEX عملیاتی Bench | اسکریپت آماده؛ خروجی قابل نصب تولید نشده |
| بوت‌لودر نهایی | منتشر نشده |

## مراحل ضروری روی سخت‌افزار
۱. قطع فیزیکی تغذیه موتور و VFD؛ بررسی مدار USB و JP3 و ولتاژ و جریان تغذیه.
۲. تهیه دو پشتیبان مستقل از STM32 با ROM DFU و مقایسه با inspect_backup.py؛ ثبت Option Bytes بدون تغییر.
۳. تعیین VID/PID مجاز و ساخت Bench فقط پس از تأیید شرایط واقعی. خروجی غیرفعال CI نباید فلش شود.
۴. تست USB Enumeration و INFO، خواندن SD و بازیابی Reset.
۵. تکمیل و تست مسیر نوشتن Flash، مدیریت ECC، حفظ NVS و انتقال کنترل به grblHAL.
۶. تأیید مسیر RT/EN و وضعیت GPIO2 ماژول ESP32 پیش از فعال‌سازی Auto Reset و Backup/Restore از طریق USB.

در این جلسه به سخت‌افزار دسترسی فیزیکی نداشتم و نصب، پشتیبان‌گیری واقعی، تست برد و انتشار نهایی انجام نشده است. هیچ Option Byte تغییر داده نشده است.

پروژه: Omid Taheri / Voron Cascade

## تکمیل دریافت آزمایشی USB
Buildهای 156 و 159 و نسخه [Windows Build 16](https://github.com/coolboysalam/Scylla-Universal-Bootloader/actions/runs/52638435157) موفق بودند. مسیر دریافت BEGIN/WRITE/STATUS/VERIFY/ABORT به USB CDC متصل شد. CRC به صورت تدریجی محاسبه و داده‌ها دور ریخته می‌شوند؛ این مسیر حافظه staging نیست. COMMIT همیشه رد می‌شود. تست فایل با حداکثر حجم، بسته تکراری و CRC نامعتبر اضافه شده است؛ نتیجه آخرین CI هنوز تأیید نشده. نوشتن Flash و تست واقعی انجام نشده است.
