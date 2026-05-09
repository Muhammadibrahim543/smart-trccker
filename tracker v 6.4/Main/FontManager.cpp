// ════════════════════════════════════════════════════════════════
//  FONTMANAGER.CPP — Clean & Stable Font Management (TFT_eSPI)
//  ✔ Supports both GFX (setFreeFont) and built-in fonts (setTextSize)
//  ✔ No designated initializers (Arduino-safe)
//  ✔ No duplicate assignments
// ════════════════════════════════════════════════════════════════

#include "FontManager.h"

// ────────────────────────────────────────────────────────────────
//  Constructor
// ────────────────────────────────────────────────────────────────
FontManager::FontManager() {}

// ────────────────────────────────────────────────────────────────
//  INIT - setup all profiles
// ────────────────────────────────────────────────────────────────
void FontManager::init() {

  // HEADER
  profiles[CTX_HEADER].gfxFont = nullptr;
  profiles[CTX_HEADER].size = FONT_SMALL;
  profiles[CTX_HEADER].style = STYLE_NORMAL;
  profiles[CTX_HEADER].textSize = 1;
  profiles[CTX_HEADER].fgColor = C_WHITE;
  profiles[CTX_HEADER].bgColor = C_BMP_HDR;
  profiles[CTX_HEADER].usesFont = false;
  profiles[CTX_HEADER].name = "Header";

  // TITLE
  profiles[CTX_TITLE].gfxFont = nullptr;
  profiles[CTX_TITLE].size = FONT_LARGE;
  profiles[CTX_TITLE].style = STYLE_BOLD;
  profiles[CTX_TITLE].textSize = 2;
  profiles[CTX_TITLE].fgColor = C_WHITE;
  profiles[CTX_TITLE].bgColor = C_BG;
  profiles[CTX_TITLE].usesFont = false;
  profiles[CTX_TITLE].name = "Title";

  // BODY
  profiles[CTX_BODY].gfxFont = nullptr;
  profiles[CTX_BODY].size = FONT_MEDIUM;
  profiles[CTX_BODY].style = STYLE_NORMAL;
  profiles[CTX_BODY].textSize = 1;
  profiles[CTX_BODY].fgColor = C_WHITE;
  profiles[CTX_BODY].bgColor = C_CARD;
  profiles[CTX_BODY].usesFont = false;
  profiles[CTX_BODY].name = "Body";

  // VALUE (uses GFX font)
  profiles[CTX_VALUE].gfxFont = &digital_750pt7b;
  profiles[CTX_VALUE].size = FONT_LARGE;
  profiles[CTX_VALUE].style = STYLE_MONO;
  profiles[CTX_VALUE].textSize = 2; // ignored when using GFX font
  profiles[CTX_VALUE].fgColor = C_GREEN;
  profiles[CTX_VALUE].bgColor = C_CARD;
  profiles[CTX_VALUE].usesFont = true;
  profiles[CTX_VALUE].name = "Value";

  // LABEL
  profiles[CTX_LABEL].gfxFont = nullptr;
  profiles[CTX_LABEL].size = FONT_TINY;
  profiles[CTX_LABEL].style = STYLE_NORMAL;
  profiles[CTX_LABEL].textSize = 1;
  profiles[CTX_LABEL].fgColor = C_DIM;
  profiles[CTX_LABEL].bgColor = C_CARD;
  profiles[CTX_LABEL].usesFont = false;
  profiles[CTX_LABEL].name = "Label";

  // FOOTER
  profiles[CTX_FOOTER].gfxFont = nullptr;
  profiles[CTX_FOOTER].size = FONT_TINY;
  profiles[CTX_FOOTER].style = STYLE_NORMAL;
  profiles[CTX_FOOTER].textSize = 1;
  profiles[CTX_FOOTER].fgColor = C_DIM;
  profiles[CTX_FOOTER].bgColor = C_BG;
  profiles[CTX_FOOTER].usesFont = false;
  profiles[CTX_FOOTER].name = "Footer";

  // ALERT
  profiles[CTX_ALERT].gfxFont = nullptr;
  profiles[CTX_ALERT].size = FONT_LARGE;
  profiles[CTX_ALERT].style = STYLE_BOLD;
  profiles[CTX_ALERT].textSize = 2;
  profiles[CTX_ALERT].fgColor = C_RED;
  profiles[CTX_ALERT].bgColor = C_CARD;
  profiles[CTX_ALERT].usesFont = false;
  profiles[CTX_ALERT].name = "Alert";

  // STATUS
  profiles[CTX_STATUS].gfxFont = nullptr;
  profiles[CTX_STATUS].size = FONT_SMALL;
  profiles[CTX_STATUS].style = STYLE_NORMAL;
  profiles[CTX_STATUS].textSize = 1;
  profiles[CTX_STATUS].fgColor = C_ORANGE;
  profiles[CTX_STATUS].bgColor = C_CARD;
  profiles[CTX_STATUS].usesFont = false;
  profiles[CTX_STATUS].name = "Status";

  current = profiles[CTX_BODY];
}

// ────────────────────────────────────────────────────────────────
//  Apply context (core logic)
// ────────────────────────────────────────────────────────────────
void FontManager::applyContext(FontContext ctx) {
  if (ctx >= CTX_MAX) return;

  current = profiles[ctx];

  if (current.usesFont && current.gfxFont != nullptr) {
    GFX->setFreeFont(current.gfxFont);
  } else {
    GFX->setFreeFont(NULL);
    GFX->setTextSize(current.textSize);
  }

  GFX->setTextColor(current.fgColor, current.bgColor);
  GFX->setTextDatum(MC_DATUM);
}

// ────────────────────────────────────────────────────────────────
//  Set profile dynamically
// ────────────────────────────────────────────────────────────────
void FontManager::setProfile(FontContext ctx, FontSize sz, FontStyle st,
                             uint16_t fg, uint16_t bg) {
  if (ctx >= CTX_MAX) return;

  FontProfile &p = profiles[ctx];

  p.size = sz;
  p.style = st;
  p.fgColor = fg;
  p.bgColor = bg;

  switch (sz) {
    case FONT_TINY:
    case FONT_SMALL:
    case FONT_MEDIUM: p.textSize = 1; break;
    case FONT_LARGE:  p.textSize = 2; break;
    case FONT_XL:     p.textSize = 3; break;
    case FONT_HUGE:   p.textSize = 4; break;
  }
}

// ────────────────────────────────────────────────────────────────
//  Draw helpers
// ────────────────────────────────────────────────────────────────
void FontManager::drawText(const char* text, int x, int y, uint8_t align) {
  GFX->setTextDatum(align);
  GFX->drawString(text, x, y);
}

void FontManager::drawTextInCard(const char* label, const char* value,
                                 int x, int y, int w, int h) {
  GFX->fillRoundRect(x, y, w, h, 5, current.bgColor);
  GFX->drawRoundRect(x, y, w, h, 5, C_BORDER);

  applyContext(CTX_LABEL);
  GFX->setTextDatum(ML_DATUM);
  GFX->drawString(label, x + 6, y + h / 2);

  applyContext(CTX_VALUE);
  GFX->setTextDatum(MR_DATUM);
  GFX->drawString(value, x + w - 6, y + h / 2);
}

// ────────────────────────────────────────────────────────────────
//  Global instance
// ────────────────────────────────────────────────────────────────
FontManager fmgr;
