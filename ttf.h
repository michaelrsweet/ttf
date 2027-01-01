//
// Header file for TTF library
//
// https://www.msweet.org/ttf
//
// Copyright © 2018-2027 by Michael R Sweet.
//
// Licensed under Apache License v2.0.  See the file "LICENSE" for more
// information.
//

#ifndef TTF_H
#  define TTF_H
#  include <stddef.h>
#  include <stdbool.h>
#  include <sys/types.h>
#  ifdef __cplusplus
extern "C" {
#  endif // __cplusplus


//
// Constants...
//

#  define TTF_FONT_MAX_CHAR	0x110000// Maximum number of character values
#  define TTF_FONT_MAX_GLYPHS	65536	// Maximum number of glyphs in a font
#  define TTF_FONT_MAX_GROUPS	65536	// Maximum number of sub-groups
#  define TTF_FONT_MAX_KERNING	262144	// Maximum number of kerning pairs
#  define TTF_FONT_MAX_NAMES	16777216// Maximum size of names table we support


//
// Types...
//

typedef struct _ttf_s ttf_t;	// Font object

typedef struct _ttf_cache_s ttf_cache_t;
				// Font cache

typedef void (*ttf_err_cb_t)(void *data, const char *message);
				// Font error callback

typedef struct _ttf_glyphset_s ttf_glyphset_t;
				// Glyph set

typedef enum ttf_stretch_e	// Font stretch
{
  TTF_STRETCH_UNSPEC = -1,	// Unspecified
  TTF_STRETCH_NORMAL,		// normal
  TTF_STRETCH_ULTRA_CONDENSED,	// ultra-condensed
  TTF_STRETCH_EXTRA_CONDENSED,	// extra-condensed
  TTF_STRETCH_CONDENSED,	// condensed
  TTF_STRETCH_SEMI_CONDENSED,	// semi-condensed
  TTF_STRETCH_SEMI_EXPANDED,	// semi-expanded
  TTF_STRETCH_EXPANDED,		// expanded
  TTF_STRETCH_EXTRA_EXPANDED,	// extra-expanded
  TTF_STRETCH_ULTRA_EXPANDED	// ultra-expanded
} ttf_stretch_t;

typedef enum ttf_style_e	// Font style
{
  TTF_STYLE_UNSPEC = -1,	// Unspecified
  TTF_STYLE_NORMAL,		// Normal font
  TTF_STYLE_ITALIC,		// Italic font
  TTF_STYLE_OBLIQUE		// Oblique (angled) font
} ttf_style_t;

typedef enum ttf_weight_e	// Font weight
{
  TTF_WEIGHT_UNSPEC = -1,	// Unspecified
  TTF_WEIGHT_100 = 100,		// Weight 100 (Thin)
  TTF_WEIGHT_200 = 200,		// Weight 200 (Extra/Ultra-Light)
  TTF_WEIGHT_300 = 300,		// Weight 300 (Light)
  TTF_WEIGHT_400 = 400,		// Weight 400 (Normal/Regular)
  TTF_WEIGHT_500 = 500,		// Weight 500 (Medium)
  TTF_WEIGHT_600 = 600,		// Weight 600 (Semi/Demi-Bold)
  TTF_WEIGHT_700 = 700,		// Weight 700 (Bold)
  TTF_WEIGHT_800 = 800,		// Weight 800 (Extra/Ultra-Bold)
  TTF_WEIGHT_900 = 900		// Weight 900 (Black/Heavy)
} ttf_weight_t;

typedef enum ttf_class_e	// Family class bit values
{
  TTF_CLASS_UNSPEC = 0,		// Unspecified
  TTF_CLASS_NONE = 0x0001,	// No classification
  TTF_CLASS_OLDSTYLE_SERIFS = 0x0002,
				// Old style serifs
  TTF_CLASS_TRANSITIONAL_SERIFS = 0x0004,
				// Transitional serifs
  TTF_CLASS_MODERN_SERIFS = 0x0008,
				// Modern serifs
  TTF_CLASS_CLARENDON_SERIFS = 0x0010,
				// Clarendon serifs
  TTF_CLASS_SLAB_SERIFS = 0x0020,
				// Slab serifs
  TTF_CLASS_FREEFORM_SERIFS = 0x0040,
				// Freeform serifs
  TTF_CLASS_SANS_SERIF = 0x0080,// Sans-serif
  TTF_CLASS_ORNAMENTALS = 0x0100,
				// Ornamentals
  TTF_CLASS_SCRIPTS = 0x0200,	// Scripts
  TTF_CLASS_SYMBOLIC = 0x0400	// Symbolic
} ttf_class_t;

typedef struct ttf_rect_s	// Bounding rectangle
{
  float	left;			// Left offset
  float	top;			// Top offset
  float	right;			// Right offset
  float	bottom;			// Bottom offset
} ttf_rect_t;


//
// Functions...
//

extern void		ttfCacheAdd(ttf_cache_t *cache, ttf_t *font, const char *filename);
extern ttf_cache_t      *ttfCacheCreate(const char *appname, ttf_err_cb_t err_cb, void *err_data);
extern void             ttfCacheDelete(ttf_cache_t *cache);
extern ttf_t            *ttfCacheFind(ttf_cache_t *cache, const char *family, ttf_style_t style, ttf_weight_t weight, ttf_stretch_t stretch);
extern const char       *ttfCacheGetFamily(ttf_cache_t *cache, size_t n);
extern ttf_class_t      ttfCacheGetFamilyClass(ttf_cache_t *cache, size_t n);
extern const char       *ttfCacheGetFilename(ttf_cache_t *cache, size_t n);
extern ttf_t            *ttfCacheGetFont(ttf_cache_t *cache, size_t n);
extern size_t		ttfCacheGetIndex(ttf_cache_t *cache, size_t n);
extern size_t           ttfCacheGetNumFonts(ttf_cache_t *cache);
extern ttf_stretch_t    ttfCacheGetStretch(ttf_cache_t *cache, size_t n);
extern ttf_style_t      ttfCacheGetStyle(ttf_cache_t *cache, size_t n);
extern ttf_weight_t     ttfCacheGetWeight(ttf_cache_t *cache, size_t n);
extern bool             ttfCacheIsFixedPitch(ttf_cache_t *cache, size_t n);
extern ttf_cache_t      *ttfCacheSearch(ttf_cache_t *cache, ttf_class_t family_class, ttf_style_t style, ttf_weight_t weight, ttf_stretch_t stretch, bool fixed_pitch);
extern bool		ttfContainsChar(ttf_t *font, int ch);
extern bool		ttfContainsChars(ttf_t *font, const char *s);
extern ttf_t		*ttfCreate(const char *filename, size_t idx, ttf_err_cb_t err_cb, void *err_data);
extern ttf_t		*ttfCreateData(const void *data, size_t data_size, size_t idx, ttf_err_cb_t err_cb, void *err_data);
extern ttf_t		*ttfCreateSubset(ttf_t *ttf, ttf_glyphset_t *g);

extern void		ttfDelete(ttf_t *font);

extern int		ttfGetAscent(ttf_t *font);
extern ttf_rect_t	*ttfGetBounds(ttf_t *font, ttf_rect_t *bounds);
extern const int	*ttfGetCIDs(ttf_t *font, size_t *num_cids);
extern const int	*ttfGetCMap(ttf_t *font, size_t *num_cmap);
extern int		ttfGetCapHeight(ttf_t *font);
extern const char	*ttfGetCopyright(ttf_t *font);
extern const void	*ttfGetData(ttf_t *font, size_t *data_size);
extern int		ttfGetDescent(ttf_t *font);
extern ttf_rect_t	*ttfGetExtents(ttf_t *font, float size, const char *s, ttf_rect_t *extents);
extern const char	*ttfGetFamily(ttf_t *font);
extern ttf_class_t	ttfGetFamilyClass(ttf_t *font);
extern const char       *ttfGetFilename(ttf_t *ttf);
extern float		ttfGetItalicAngle(ttf_t *font);
extern size_t		ttfGetKernedExtents(ttf_t *font, float size, const char *s, ttf_rect_t *extents, size_t max_adjs, double *adjs);
extern int		ttfGetMaxChar(ttf_t *font);
extern int		ttfGetMinChar(ttf_t *font);
extern size_t		ttfGetNumFonts(ttf_t *font);
extern const char	*ttfGetPostScriptName(ttf_t *font);
extern ttf_stretch_t	ttfGetStretch(ttf_t *font);
extern ttf_style_t	ttfGetStyle(ttf_t *font);
extern const char	*ttfGetVersion(ttf_t *font);
extern int		ttfGetWidth(ttf_t *font, int ch);
extern ttf_weight_t	ttfGetWeight(ttf_t *font);
extern int		ttfGetXHeight(ttf_t *font);

extern bool		ttfGlyphsetAdd(ttf_glyphset_t *res, ttf_glyphset_t *a, ttf_glyphset_t *b);
extern void		ttfGlyphsetAddChar(ttf_glyphset_t *g, int ch);
extern void		ttfGlyphsetAddChars(ttf_glyphset_t *g, const char *s);
extern void		ttfGlyphsetAddGlyph(ttf_glyphset_t *g, int gid);
extern void		ttfGlyphsetClear(ttf_glyphset_t *g);
extern ttf_glyphset_t	*ttfGlyphsetCopy(ttf_glyphset_t *g);
extern ttf_glyphset_t	*ttfGlyphsetCreate(ttf_t *font);
extern void		ttfGlyphsetDelete(ttf_glyphset_t *g);
extern bool		ttfGlyphsetIntersect(ttf_glyphset_t *res, ttf_glyphset_t *a, ttf_glyphset_t *b);
extern bool		ttfGlyphsetIsEmpty(ttf_glyphset_t *g);
extern bool		ttfGlyphsetIsEqual(ttf_glyphset_t *a, ttf_glyphset_t *b);
extern bool		ttfGlyphsetIsPresent(ttf_glyphset_t *g, int gid);
extern bool		ttfGlyphsetRemove(ttf_glyphset_t *res, ttf_glyphset_t *a, ttf_glyphset_t *b);

extern bool		ttfIsFixedPitch(ttf_t *font);


#  ifdef __cplusplus
}
#  endif // __cplusplus
#endif // !TTF_H
