//
// Font glyph set code for TTF library
//
// https://www.msweet.org/ttf
//
// Copyright © 2026 by Michael R Sweet.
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


  if (!res || !a || !b)
    return (false);

  for (count = sizeof(res->set), rptr = res->set, aptr = a->set, bptr = b->set; count > 0; count --, rptr ++, aptr ++, bptr ++)
  {
    if ((*rptr = *aptr | *bptr) != 0)
      ret = true;
  }

  return (ret);
}


//
// 'ttfGlyphsetAddChars()' - Scan a UTF-8 string and add the characters to the glyph set.
//

void
ttfGlyphsetAddChars(ttf_glyphset_t *g,	// I - Glyph set
                    const char     *s)	// I - UTF-8 string of characters
{
  int	ch;				// Current character


  if (!g || !s)
    return;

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

    if (ch < TTF_FONT_MAX_CHAR)
      g->set[ch / 8] |= 128 >> (ch & 7);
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
// 'ttfGlyphsetCreate()' - Create a new (possibly empty) glyph set.
//
// This function creates a new glyph set.  If "font" is not `NULL`, the new set
// is initialized to the set of characters provided by the font.  Otherwise the
// set will be empty.
//

ttf_glyphset_t *			// O - New glyph set
ttfGlyphsetCreate(ttf_t *font)		// I - Font or `NULL` for empty set
{
  size_t		i,		// Looping var
			num_cmap;	// Number of CMap entries
  const int		*cmap;		// CMap entries
  ttf_glyphset_t	*g;		// New glyph set


  // Allocate a new (zeroed) set...
  if ((g = calloc(1, sizeof(ttf_glyphset_t))) != NULL)
  {
    if ((cmap = ttfGetCMap(font, &num_cmap)) != NULL)
    {
      // Set each of the CIDs that are present in the font...
      for (i = 0; i < num_cmap; i ++)
      {
        if (cmap[i] >= 0)
          g->set[i / 8] |= 128 >> (i & 7);
      }
    }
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


  if (!res || !a || !b)
    return (false);

  for (count = sizeof(res->set), rptr = res->set, aptr = a->set, bptr = b->set; count > 0; count --, rptr ++, aptr ++, bptr ++)
  {
    if ((*rptr = *aptr & *bptr) != 0)
      ret = true;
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
  if (a && b)
    return (!memcmp(a, b, sizeof(ttf_glyphset_t)));
  else
    return (false);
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
		*bptr;			// Pointer info second set
  size_t	count;			// Counter


  if (!res || !a || !b)
    return (false);

  for (count = sizeof(res->set), rptr = res->set, aptr = a->set, bptr = b->set; count > 0; count --, rptr ++, aptr ++, bptr ++)
  {
    if ((*rptr = *aptr | ~*bptr) != 0)
      ret = true;
  }

  return (ret);
}
