#ifndef FONTMANAGER_H
#define FONTMANAGER_H

// ════════════════════════════════════════════════════════════════
//  FONT MANAGER — Font Size & Style Management System
//  এখানে সব ধরনের ফন্ট সাইজ এবং ডিজাইন সংরক্ষণ করুন
//  এবং প্রয়োজনীয় জায়গায় সহজেই ব্যবহার করুন
// ════════════════════════════════════════════════════════════════

#include "GlobalDefs.h"
#include "digital_725pt7b.h"
#include "digital_735pt7b.h"
#include "digital_750pt7b.h"
// ════════════════════════════════════════════════════════════════
//  FONT SIZE ENUMS - ফন্ট সাইজ পরিচয়পত্র
// ════════════════════════════════════════════════════════════════
enum FontSize {
  FONT_TINY     = 0,   // খুবই ছোট (4-5px)
  FONT_SMALL    = 1,   // ছোট (6-7px)
  FONT_MEDIUM   = 2,   // মাঝারি (8-9px)
  FONT_LARGE    = 3,   // বড় (10-12px)
  FONT_XL       = 4,   // অনেক বড় (14-16px)
  FONT_HUGE     = 5    // বিশাল (18-24px)
};



// ════════════════════════════════════════════════════════════════
//  FONT STYLE ENUMS - ফন্ট শৈলী পরিচয়পত্র
// ════════════════════════════════════════════════════════════════
enum FontStyle {
  STYLE_NORMAL   = 0,  // সাধারণ
  STYLE_BOLD     = 1,  // সাহসী/মোটা
  STYLE_ITALIC   = 2,  // ঢালু
  STYLE_MONO     = 3   // সমান প্রস্থ (সংখ্যার জন্য ভাল)
};

// ════════════════════════════════════════════════════════════════
//  FONT CONTEXT ENUM - কোথায় কোন ফন্ট ব্যবহার করবেন
// ════════════════════════════════════════════════════════════════
enum FontContext {
  CTX_HEADER    = 0,   // হেডার অংশে (মোড, সময় ইত্যাদি)
  CTX_TITLE     = 1,   // শিরোনাম (বড়, স্পষ্ট)
  CTX_BODY      = 2,   // মেইন কন্টেন্ট (পড়া যায়)
  CTX_VALUE     = 3,   // সংখ্যা ও ডেটা মান
  CTX_LABEL     = 4,   // ছোট লেবেল
  CTX_FOOTER    = 5,   // নিচের অংশে তথ্য
  CTX_ALERT     = 6,   // সতর্কতা বার্তা (উজ্জ্বল)
  CTX_STATUS    = 7,   // স্ট্যাটাস তথ্য
  CTX_MAX    
};

// ════════════════════════════════════════════════════════════════
//  FONT PROFILE STRUCT - প্রতিটি ফন্ট সেটআপ
// ════════════════════════════════════════════════════════════════
struct FontProfile {
  FontSize      size;           // কত বড় হবে
  FontStyle     style;          // কী ধরনের ডিজাইন
  uint8_t       textSize;       // TFT_eSPI এর জন্য ফন্ট সাইজ (1-8)
  uint16_t      fgColor;        // সামনের রঙ
  uint16_t      bgColor;        // পেছনের রঙ
  bool          usesFont;       // বিশেষ ফন্ট ফাইল ব্যবহার করে?
  const GFXfont* gfxFont;       // যদি বিশেষ ফন্ট থাকে
  const char*   name;           // পরিচয়পত্র নাম (ডিবাগিংয়ের জন্য)
};

// ════════════════════════════════════════════════════════════════
//  FONT MANAGER CLASS - সমস্ত ফন্ট পরিচালনা
// ════════════════════════════════════════════════════════════════
class FontManager {
private:
  // প্রতিটি প্রেক্ষাপটের জন্য ডিফল্ট প্রোফাইল
  FontProfile profiles[8];
  
  // বর্তমান সক্রিয় প্রোফাইল
  FontProfile current;
  
public:
  // কনস্ট্রাক্টর এবং ইনিশিয়ালাইজেশন
  FontManager();
  void init();
  
  // প্রোফাইল পরিচালনা
  void setProfile(FontContext ctx, FontSize sz, FontStyle st, 
                  uint16_t fg, uint16_t bg);
  void applyContext(FontContext ctx);
  
  // দ্রুত পরিবর্তন
  void setForeColor(uint16_t fg);
  void setBackColor(uint16_t bg);
  void setSize(FontSize sz);
  void setStyle(FontStyle st);
  
  // গেটার ফাংশন
  FontProfile getProfile(FontContext ctx);
  FontProfile getCurrent();
  uint8_t getTextSize();
  uint16_t getFgColor();
  uint16_t getBgColor();
  
  // নির্দিষ্ট স্থানে পাঠ্য আঁকা
  void drawText(const char* text, int x, int y, uint8_t align = MC_DATUM);
  void drawTextInCard(const char* label, const char* value, 
                      int x, int y, int w, int h);
  
  // ডিবাগিং তথ্য
  void printProfile(FontContext ctx);
};

// ════════════════════════════════════════════════════════════════
//  GLOBAL FONT MANAGER INSTANCE
// ════════════════════════════════════════════════════════════════
extern FontManager fmgr;

// ════════════════════════════════════════════════════════════════
//  সুবিধাজনক ম্যাক্রো ফাংশন (দ্রুত ব্যবহারের জন্য)
// ════════════════════════════════════════════════════════════════

// একটি নির্দিষ্ট প্রেক্ষাপটে পাঠ্য আঁকুন
#define FONT_DRAW(ctx, text, x, y) \
  do { \
    fmgr.applyContext(ctx); \
    GFX->drawString((text), (x), (y)); \
  } while(0)

// কাস্টম রঙ সহ আঁকুন
#define FONT_DRAW_COLORED(ctx, text, x, y, fg, bg) \
  do { \
    fmgr.applyContext(ctx); \
    fmgr.setForeColor(fg); \
    fmgr.setBackColor(bg); \
    GFX->drawString((text), (x), (y)); \
  } while(0)

// একটি কার্ডে লেবেল এবং মান আঁকুন
#define FONT_CARD(label, value, x, y, w, h) \
  fmgr.drawTextInCard((label), (value), (x), (y), (w), (h))

#endif // FONTMANAGER_H
