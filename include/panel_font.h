#pragma once
#include <stdint.h>

// Fuente de señalización 8x8. Cada byte es una fila; bit 7 = izquierda.
// Dibujada a tamaño nativo, sin escalado ni recorte. Orden: 0-9, A-Z.
constexpr uint8_t PANEL_FONT[36][8] = {
  {0x3C,0x66,0x6E,0x76,0x66,0x66,0x66,0x3C}, // 0
  {0x18,0x38,0x78,0x18,0x18,0x18,0x18,0x7E}, // 1
  {0x3C,0x66,0x06,0x0C,0x18,0x30,0x60,0x7E}, // 2
  {0x3C,0x66,0x06,0x1C,0x06,0x06,0x66,0x3C}, // 3
  {0x0C,0x1C,0x3C,0x6C,0x6C,0x7E,0x0C,0x0C}, // 4
  {0x7E,0x60,0x60,0x7C,0x06,0x06,0x66,0x3C}, // 5
  {0x1C,0x30,0x60,0x7C,0x66,0x66,0x66,0x3C}, // 6
  {0x7E,0x06,0x0C,0x18,0x30,0x30,0x30,0x30}, // 7
  {0x3C,0x66,0x66,0x3C,0x66,0x66,0x66,0x3C}, // 8
  {0x3C,0x66,0x66,0x66,0x3E,0x06,0x0C,0x38}, // 9
  {0x18,0x3C,0x66,0x66,0x7E,0x66,0x66,0x66}, // A
  {0x7C,0x66,0x66,0x7C,0x66,0x66,0x66,0x7C}, // B
  {0x3C,0x66,0x60,0x60,0x60,0x60,0x66,0x3C}, // C
  {0x78,0x6C,0x66,0x66,0x66,0x66,0x6C,0x78}, // D
  {0x7E,0x60,0x60,0x7C,0x60,0x60,0x60,0x7E}, // E
  {0x7E,0x60,0x60,0x7C,0x60,0x60,0x60,0x60}, // F
  {0x3C,0x66,0x60,0x60,0x6E,0x66,0x66,0x3E}, // G
  {0x66,0x66,0x66,0x7E,0x66,0x66,0x66,0x66}, // H
  {0x3C,0x18,0x18,0x18,0x18,0x18,0x18,0x3C}, // I
  {0x1E,0x0C,0x0C,0x0C,0x0C,0x6C,0x6C,0x38}, // J
  {0x66,0x6C,0x78,0x70,0x78,0x6C,0x66,0x66}, // K
  {0x60,0x60,0x60,0x60,0x60,0x60,0x60,0x7E}, // L
  {0xC3,0xE7,0xFF,0xDB,0xC3,0xC3,0xC3,0xC3}, // M
  {0x66,0x66,0x76,0x7E,0x7E,0x6E,0x66,0x66}, // N
  {0x3C,0x66,0x66,0x66,0x66,0x66,0x66,0x3C}, // O
  {0x7C,0x66,0x66,0x66,0x7C,0x60,0x60,0x60}, // P
  {0x3C,0x66,0x66,0x66,0x66,0x6A,0x3C,0x06}, // Q
  {0x7C,0x66,0x66,0x66,0x7C,0x6C,0x66,0x66}, // R
  {0x3C,0x66,0x60,0x3C,0x06,0x06,0x66,0x3C}, // S
  {0x7E,0x18,0x18,0x18,0x18,0x18,0x18,0x18}, // T
  {0x66,0x66,0x66,0x66,0x66,0x66,0x66,0x3C}, // U
  {0x66,0x66,0x66,0x66,0x66,0x66,0x3C,0x18}, // V
  {0xC3,0xC3,0xC3,0xC3,0xDB,0xFF,0xE7,0xC3}, // W
  {0x66,0x66,0x3C,0x18,0x18,0x3C,0x66,0x66}, // X
  {0x66,0x66,0x66,0x3C,0x18,0x18,0x18,0x18}, // Y
  {0x7E,0x06,0x0C,0x18,0x18,0x30,0x60,0x7E}  // Z
};

inline int panelGlyphIndex(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'Z') return c - 'A' + 10;
  return -1;
}

inline bool panelGlyphPixel(char c, uint8_t x, uint8_t y) {
  const int index = panelGlyphIndex(c);
  return index >= 0 && x < 8 && y < 8 && (PANEL_FONT[index][y] & (0x80 >> x));
}

// Pictogramas preliminares para maqueta 8x8. No homologados para señalización real.
// Códigos internos: @ normal, # izquierda, $ derecha, % comprobación talonable.
constexpr uint8_t AGUJA_FONT[4][8] = {
  {0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x18},
  {0x18,0x18,0x30,0x60,0x60,0x60,0x60,0x60},
  {0x18,0x18,0x0C,0x06,0x06,0x06,0x06,0x06},
  {0x3C,0x42,0x81,0xE7,0xE7,0x81,0x42,0x3C}
};
// Flecha vertical ascendente, sin cifra de velocidad.
constexpr uint8_t ARROW_UP_FONT[8] = {0x18,0x3C,0x7E,0x5A,0x18,0x18,0x18,0x18};
constexpr char PN_PROTECTED = '&';
constexpr char PN_PROTECTED_FLASH = '*';
constexpr char PN_UNPROTECTED = '+';

inline bool isCrossingGlyph(uint16_t glyph) {
  return glyph == PN_PROTECTED || glyph == PN_PROTECTED_FLASH || glyph == PN_UNPROTECTED;
}

inline bool isFlashingCrossingGlyph(uint16_t glyph) {
  return glyph == PN_PROTECTED_FLASH || glyph == PN_UNPROTECTED;
}

inline uint32_t crossingColor(uint16_t glyph) {
  return glyph == PN_UNPROTECTED ? 0xFFD000 : 0xFFFFFF;
}

inline char crossingGlyph(const char *value, unsigned int length) {
  if (length != 5 || value[0] != 'F' || value[1] != 'F' || value[2] != '1') return ' ';
  if (value[3] == '0' && value[4] == 'A') return PN_PROTECTED;
  if (value[3] == '0' && value[4] == 'B') return PN_PROTECTED_FLASH;
  if (value[3] == '1' && value[4] == 'A') return PN_UNPROTECTED;
  return ' ';
}

inline bool speedArrowPixel(char c, uint8_t x, uint8_t y);
inline bool panelSymbolPixel(char c, uint8_t x, uint8_t y) {
  if (isCrossingGlyph(c)) {
    if (x >= 8 || y >= 8) return false;
    // FF10A/B: dos horquillas con tramo vertical central. FF11A: aspa.
    constexpr uint8_t protectedRows[] = {0xC3, 0x3C, 0x18, 0x18, 0x18, 0x18, 0x3C, 0xC3};
    constexpr uint8_t unprotectedRows[] = {0x81, 0x42, 0x24, 0x18, 0x18, 0x24, 0x42, 0x81};
    const auto *rows = c == PN_UNPROTECTED ? unprotectedRows : protectedRows;
    return rows[y] & (0x80 >> x);
  }
  if (c == '!') return x < 8 && y < 8 && (ARROW_UP_FONT[y] & (0x80 >> x));
  if (c >= 'a' && c <= '~') return speedArrowPixel(c, x, y);
  const char *codes = "@#$%";
  for (uint8_t i = 0; i < 4; ++i)
    if (c == codes[i]) return x < 8 && y < 8 && (AGUJA_FONT[i][y] & (0x80 >> x));
  return panelGlyphPixel(c, x, y);
}

// Indicadora de velocidad con flecha, representación reducida 8x8.
// a..j: izquierda; k..t: derecha; u..~: recto (0..90 km/h).
// El enclavamiento publica D/I con velocidad, un número para recta o R sin cifra.
constexpr uint16_t SINGLE_ARROW_BASE = 128;
inline uint16_t directionalSpeedGlyph(const char *value, unsigned int length) {
  if (!length) return ' ';
  char firstGlyph = 'u';

  switch (value[0]) {
    case 'I': firstGlyph = 'a'; break;
    case 'D': firstGlyph = 'k'; break;
    case 'R':
      if (length == 1) return '!';
      break;
    default:
      if (value[0] < '0' || value[0] > '9') return ' ';
      return (length == 2 && value[1] == '0') ? 'u' + (value[0] - '0') : ' ';
  }

  if (length != 2 && length != 3) return ' ';
  if (value[1] < '0' || value[1] > '9') return ' ';
  if (length == 3 && value[2] != '0') return ' ';
  if (length == 2 && value[1] != '0')
    return SINGLE_ARROW_BASE + (firstGlyph - 'a') + (value[1] - '0');

  return firstGlyph + (value[1] - '0');
}

inline bool isSpeedArrow(char c) { return (c >= 'a' && c <= '~'); }
inline bool isWhiteSymbol(char c) { return isSpeedArrow(c) || c == '@' || c == '#' || c == '$' || c == '%'; }
constexpr uint8_t PANEL_SMALL_DIGITS[10][5] = {
    {7,5,5,5,7},{2,6,2,2,7},{7,1,7,4,7},{7,1,7,1,7},{5,5,7,1,1},
    {7,4,7,1,7},{7,4,7,5,7},{7,1,1,1,1},{7,5,7,5,7},{7,5,7,1,7}
  };

inline bool speedArrowPixel(char c, uint8_t x, uint8_t y) {
  if (!isSpeedArrow(c) || x >= 8 || y >= 8) return false;
  const bool straight = c >= 'u';
  const bool right = !straight && c >= 'k';
  const uint8_t digit = straight ? c - 'u' : (right ? c - 'k' : c - 'a');
  // La flecha ocupa las tres primeras filas, encima de la velocidad.
  if (y < 3) {
    if (straight) {
      constexpr uint8_t arrow[] = {0x18, 0x3C, 0x18};
      return arrow[y] & (0x80 >> x);
    }
    constexpr uint8_t leftArrow[] = {0xE0, 0xC0, 0xA0};
    return leftArrow[y] & (right ? (1 << x) : (0x80 >> x));
  }

  // Dos cifras 3×5 separadas por una columna. La velocidad cero usa una cifra.
  if (digit == 0) return x >= 2 && x < 5 && (PANEL_SMALL_DIGITS[0][y - 3] & (4 >> (x - 2)));
  if (x < 3) return PANEL_SMALL_DIGITS[digit][y - 3] & (4 >> x);
  return x >= 4 && x < 7 && (PANEL_SMALL_DIGITS[0][y - 3] & (4 >> (x - 4)));
}

// Los códigos ASCII conservan sus símbolos; los códigos a partir de 256 son cifras sin flecha.
constexpr uint16_t PANEL_NUMBER_BASE = 256;

inline uint16_t preannouncementGlyph(const char *value, unsigned int length) {
  constexpr char aspect[] = "PreanuncioParada";
  constexpr unsigned int aspectLength = sizeof(aspect) - 1;
  if (length < aspectLength) return ' ';
  for (unsigned int i = 0; i < aspectLength; ++i) {
    if (value[i] != aspect[i]) return ' ';
  }
  if (length == aspectLength) return PANEL_NUMBER_BASE + 60;
  if (value[aspectLength] != '+') return ' ';

  unsigned int start = aspectLength + 1;
  if (start < length && (value[start] == 'I' || value[start] == 'D' || value[start] == 'R')) ++start;
  if (start == length || length - start > 3) return ' ';

  uint16_t speed = 0;
  for (; start < length; ++start) {
    if (value[start] < '0' || value[start] > '9') return ' ';
    speed = speed * 10 + value[start] - '0';
  }
  return speed > 0 && speed < 200 ? PANEL_NUMBER_BASE + speed : ' ';
}

// Cifras altas para la pantalla de preanuncio, sin compartir espacio con flechas.
constexpr uint8_t PANEL_TALL_DIGITS[10][8] = {
    {7,5,5,5,5,5,5,7}, {2,6,2,2,2,2,2,7}, {7,1,1,7,4,4,4,7},
    {7,1,1,7,1,1,1,7}, {5,5,5,7,1,1,1,1}, {7,4,4,7,1,1,1,7},
    {7,4,4,7,5,5,5,7}, {7,1,1,2,2,2,2,2}, {7,5,5,7,5,5,5,7},
    {7,5,5,7,1,1,1,7}
};

inline bool panelDisplayPixel(uint16_t glyph, uint8_t x, uint8_t y) {
  if (glyph >= SINGLE_ARROW_BASE && glyph < SINGLE_ARROW_BASE + 30) {
    const unsigned index = glyph - SINGLE_ARROW_BASE;
    if (y < 3) return speedArrowPixel('a' + index, x, y);
    return y < 8 && x >= 2 && x < 5 && (PANEL_SMALL_DIGITS[index % 10][y - 3] & (4 >> (x - 2)));
  }
  if (glyph < PANEL_NUMBER_BASE) return panelSymbolPixel(glyph, x, y);
  if (x >= 8 || y >= 8) return false;

  const uint16_t speed = glyph - PANEL_NUMBER_BASE;
  if (speed >= 100) {
    // Tres cifras compactas: el 1 inicial usa una sola columna.
    if (x == 0) return true;
    if (x < 4) return PANEL_TALL_DIGITS[(speed / 10) % 10][y] & (4 >> (x - 1));
    return x >= 5 && (PANEL_TALL_DIGITS[speed % 10][y] & (4 >> (x - 5)));
  }
  // Ensancha la cifra de unidades duplicando su columna central.
  constexpr uint8_t wideColumns[] = {4, 2, 2, 1};
  if (speed < 10) return x >= 2 && x < 6 && (PANEL_TALL_DIGITS[speed][y] & wideColumns[x - 2]);
  if (x < 3) return PANEL_TALL_DIGITS[speed / 10][y] & (4 >> x);
  return x >= 4 && (PANEL_TALL_DIGITS[speed % 10][y] & wideColumns[x - 4]);
}
