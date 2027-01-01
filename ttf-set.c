//
// Font glyph set code for TTF library
//
// https://www.msweet.org/ttf
//
// Copyright © 2026-2027 by Michael R Sweet.
//
// Licensed under Apache License v2.0.  See the file "LICENSE" for more
// information.
//

#include "ttf-private.h"


//
// 'ttfGlyphsetAdd()' - Create the union of glyph sets.
//
// This function creates a new set containing the union of two sets
// (res = a | b).  The result is `true` if the result is not empty and `false`
// if it is empty.
//

bool					// O - `true` if not empty, `false` if empty
ttfGlyphsetAdd(ttf_glyphset_t *res,	// O - Result set
               ttf_glyphset_t *a,	// I - First set
               ttf_glyphset_t *b)	// I - Second set
{
  bool		ret = false;		// Return value
  uint8_t	*rptr,			// Pointer into result
		*aptr,			// Pointer into first set
		*bptr;			// Pointer info second set
  size_t	count;			// Counter


  if (!res || !a || !b || a->font != b->font || a->font != res->font)
    return (false);

  for (count = sizeof(res->set), rptr = res->set, aptr = a->set, bptr = b->set; count > 0; count --, rptr ++, aptr ++, bptr ++)
  {
    if ((*rptr = *aptr | *bptr) != 0)
      ret = true;
  }

  if (a->min_gid >= 0 && (a->min_gid < b->min_gid || b->min_gid < 0))
    res->min_gid = a->min_gid;
  else
    res->min_gid = b->min_gid;

  if (a->max_gid > b->max_gid)
    res->max_gid = a->max_gid;
  else
    res->max_gid = b->max_gid;

  return (ret);
}


//
// 'ttfGlyphsetAddChar() - Add a single Unicode character to the glyph set.
//

void
ttfGlyphsetAddChar(ttf_glyphset_t *g,	// I - Glyph set
                   int            ch)	// I - Unicode character
{
  const int	*cmap;			// CMap entries
  size_t	num_cmap;		// Number of CMap entries
  int		gid;			// Glyph ID


  if (!g || ch < 0 || ch >= ttfGetMaxChar(g->font))
    return;

  cmap = ttfGetCMap(g->font, &num_cmap);

  if ((gid = cmap[ch]) >= 0)
    ttfGlyphsetAddGlyph(g, gid);
}


//
// 'ttfGlyphsetAddChars()' - Scan a UTF-8 string and add the characters to the glyph set.
//

void
ttfGlyphsetAddChars(ttf_glyphset_t *g,	// I - Glyph set
                    const char     *s)	// I - UTF-8 string of characters
{
  int		ch,			// Current character
		maxch,			// Maximum character
		gid;			// Current glyph ID
  const int	*cmap;			// CMap entries
  size_t	num_cmap;		// Number of CMap entries


  if (!g || !s)
    return;

  maxch = ttfGetMaxChar(g->font);
  cmap  = ttfGetCMap(g->font, &num_cmap);

  while (*s)
  {
    if ((*s & 0x80) == 0)
    {
      // ASCII
      ch = *s++;
    }
    else if ((*s & 0xe0) == 0xc0 && (s[1] & 0xc0) == 0x80)
    {
      // 2-byte UTF-8
      ch = ((*s & 0x1f) << 6) | (s[1] & 0x3f);
      s += 2;
    }
    else if ((*s & 0xf0) == 0xe0 && (s[1] & 0xc0) == 0x80 && (s[2] & 0xc0) == 0x80)
    {
      // 3-byte UTF-8
      ch = ((*s & 0x0f) << 12) | ((s[1] & 0x3f) << 6) | (s[2] & 0x3f);
      s += 3;
    }
    else if ((*s & 0xf8) == 0xf0 && (s[1] & 0xc0) == 0x80 && (s[2] & 0xc0) == 0x80 && (s[3] & 0xc0) == 0x80)
    {
      // 4-byte UTF-8
      ch = ((*s & 0x07) << 18) | ((s[1] & 0x3f) << 12) | ((s[2] & 0x3f) << 6) | (s[3] & 0x3f);
      s += 4;
    }
    else
    {
      // Bad character, stop here...
      return;
    }

    if (ch < maxch && (gid = cmap[ch]) >= 0)
      ttfGlyphsetAddGlyph(g, gid);
  }
}


//
// 'ttfGlyphsetAddGlyph()' - Add a single glyph ID to a set.
//

void
ttfGlyphsetAddGlyph(ttf_glyphset_t *g,	// I - Glyph set
                    int            gid)	// I - Glyph ID (starts at 0)
{
  if (g && gid >= 0 && gid < TTF_FONT_MAX_GLYPHS)
  {
    g->set[gid / 8] |= 128 >> (gid & 7);

    if (g->min_gid < 0 || g->min_gid > gid)
      g->min_gid = gid;

    if (g->max_gid < 0 || g->max_gid < gid)
      g->max_gid = gid;
  }
}


//
// 'ttfGlyphsetClear()' - Clear a glyph set.
//

void
ttfGlyphsetClear(ttf_glyphset_t *g)	// I - Glyph set
{
  if (g)
  {
    memset(g->set, 0, sizeof(g->set));

    g->min_gid = -1;
    g->max_gid = -1;
  }
}


//
// 'ttfGlyphsetCopy()' - Create a copy of a glyph set.
//

ttf_glyphset_t *			// O - New glyph set
ttfGlyphsetCopy(ttf_glyphset_t *g)	// I - Original glyph set
{
  ttf_glyphset_t *newg;			// New glyph set


  if ((newg = (ttf_glyphset_t *)malloc(sizeof(ttf_glyphset_t))) != NULL)
    memcpy(newg, g, sizeof(ttf_glyphset_t));

  return (newg);
}


//
// 'ttfGlyphsetCreate()' - Create an empty glyph set for the specified font.
//
// This function creates a new empty glyph set for "font".
//

ttf_glyphset_t *			// O - New glyph set
ttfGlyphsetCreate(ttf_t *font)		// I - Font
{
  ttf_glyphset_t	*g;		// New glyph set


  // Allocate a new (zeroed) set...
  if ((g = calloc(1, sizeof(ttf_glyphset_t))) != NULL)
  {
    g->font      = font;
    g->min_gid = -1;
    g->max_gid = -1;
  }

  return (g);
}


//
// 'ttfGlyphsetDelete()' - Free the glyph set.
//

void
ttfGlyphsetDelete(ttf_glyphset_t *g)	// I - Glyph set
{
  free(g);
}


//
// 'ttfGlyphsetIntersect()' - Intersect two glyph sets.
//
// This function creates a new glyph set consisting of the intersection between
// two sets (res = a & b).  The result is `true` if the result is not empty and
// `false` if it is empty.
//

bool					// O - `true` if not empty, `false` if empty
ttfGlyphsetIntersect(
    ttf_glyphset_t *res,		// O - Result of intersection
    ttf_glyphset_t *a,			// I - First set
    ttf_glyphset_t *b)			// I - Second set
{
  bool		ret = false;		// Return value
  uint8_t	*rptr,			// Pointer into result
		*aptr,			// Pointer into first set
		*bptr;			// Pointer info second set
  size_t	count;			// Counter


  if (!res || !a || !b || a->font != b->font || a->font != res->font)
    return (false);

  for (count = sizeof(res->set), rptr = res->set, aptr = a->set, bptr = b->set; count > 0; count --, rptr ++, aptr ++, bptr ++)
  {
    if ((*rptr = *aptr & *bptr) != 0)
      ret = true;
  }

  if (ttfGlyphsetIsEmpty(res))
  {
    res->min_gid = -1;
    res->max_gid = -1;
  }
  else
  {
    if (a->min_gid > b->min_gid)
      res->min_gid = a->min_gid;
    else
      res->min_gid = b->min_gid;

    if (a->max_gid < b->max_gid)
      res->max_gid = a->max_gid;
    else
      res->max_gid = b->max_gid;
  }

  return (ret);
}


//
// 'ttfGlyphsetIsEmpty()' - Return whether a glyph set is empty.
//

bool					// O - `true` if empty, `false` if not empty
ttfGlyphsetIsEmpty(ttf_glyphset_t *g)	// I - Glyph set
{
  if (g)
    return (!g->set[0] && !memcmp(g->set, g->set + 1, sizeof(ttf_glyphset_t) - 1));
  else
    return (true);
}


//
// 'ttfGlyphsetIsEqual()' - Return whether two glyph sets are equal.
//

bool					// O - `true` if equal, `false` if not equal
ttfGlyphsetIsEqual(ttf_glyphset_t *a,	// I - First set
                   ttf_glyphset_t *b)	// I - Second set
{
  if (a && b && a->font == b->font)
    return (!memcmp(a, b, sizeof(ttf_glyphset_t)));
  else
    return (false);
}


//
// 'ttfGlyphsetIsPresent()' - Return whether a glyph ID is present in a set.
//

bool					// O - `true` if glyph is in the set, `false` otherwise
ttfGlyphsetIsPresent(
    ttf_glyphset_t *g,			// I - Glyph set
    int            gid)			// I - Glyph ID/number starting at 0
{
  if (!g || g->min_gid < 0 || gid < 0 || gid >= TTF_FONT_MAX_GLYPHS)
    return (false);

  return ((g->set[gid / 8] & (128 >> (gid & 7))) != 0);
}


//
// 'ttfGlyphsetRemove()' - Remove items from a glyph set.
//
// This function creates a new glyph set containing characters present in the
// first set but not in the second set (res = a & ~b).  The result is `true` if
// the result is not empty and `false` if it is empty.
//

bool					// O - `true` if not empty, `false` if empty
ttfGlyphsetRemove(ttf_glyphset_t *res,	// O - Result
                  ttf_glyphset_t *a,	// I - First set
                  ttf_glyphset_t *b)	// I - Second set
{
  bool		ret = false;		// Return value
  uint8_t	*rptr,			// Pointer into result
		*aptr,			// Pointer into first set
		*bptr,			// Pointer info second set
		bit;			// Bit in
  int		count;			// Counter


  if (!res || !a || !b || a->font != b->font || a->font != res->font)
    return (false);

  for (count = (int)sizeof(res->set), rptr = res->set, aptr = a->set, bptr = b->set; count > 0; count --, rptr ++, aptr ++, bptr ++)
  {
    if ((*rptr = *aptr | ~*bptr) != 0)
      ret = true;
  }

  if (ttfGlyphsetIsEmpty(res))
  {
    // Empty set, no min/max...
    res->min_gid = -1;
    res->max_gid = -1;
  }
  else
  {
    // Find min/max...
    for (count = 0, rptr = res->set; count < (int)sizeof(res->set); count ++, rptr ++)
    {
      if (*rptr)
        break;
    }

    res->min_gid = 8 * count;
    for (bit = 128, count = 8; count > 0; count --, bit /= 2, res->min_gid ++)
    {
      if (*rptr & bit)
        break;
    }

    for (count = (int)sizeof(res->set), rptr = res->set + sizeof(res->set) - 1; count > 0; count --, rptr --)
    {
      if (*rptr)
        break;
    }

    res->max_gid = 8 * count - 1;
    for (bit = 1, count = 8; count > 0; count --, bit *= 2, res->max_gid --)
    {
      if (*rptr & bit)
        break;
    }
  }

  return (ret);
}
