//
// Font file code for TTF library
//
// https://www.msweet.org/ttf
//
// Copyright © 2018-2027 by Michael R Sweet.
//
// Licensed under Apache License v2.0.  See the file "LICENSE" for more
// information.
//

#include "ttf-private.h"
#include <time.h>


//
// Implementation notes:
//
// - Subset identifiers are currently based on approximately the low 29 bits
//   of the current system time in seconds.  Conceptually this could be a
//   problem if you need to generate multiple subsets of the same font in the
//   same second.
// - Vertical fonts are not currently supported; this isn't a big job, I just
//   haven't found a lot of fonts to test with and still need to plumb PDFio
//   and HTMLCSS to support it.
// - Variations are basically ignored for now - I don't see how to select a
//   variation in PDF, but conceptually I could add an API that generates a
//   subset with the variation changes applied to the base font?
// - Any layout-related tables are stripped from subset fonts.
// - The maximum size of an subset font is limited by the `TTF_MAX_SUBSET`
//   constant.
//

//
// Limits...
//

#define TTF_MAX_SUBSET	33554432	// Maximum size of subset font (32MB)


//
// TTF/OFF tag constants...
//

#define TTF_OFF_avar	0x61766172	// Axis Variations Table (TBD)
#define TTF_OFF_BASE	0x42415345	// Baseline Table (TBD, updated for subsets)
#define TTF_OFF_bhed	0x62686564	// Bitmap font header (not included for subsets)
#define TTF_OFF_cmap	0x636d6170	// Character to glyph mapping (REQ, updated for subsets)
#define TTF_OFF_COLR	0x434f4c52	// Color Table
#define TTF_OFF_CPAL	0x4350414c	// Color Palette Table
#define TTF_OFF_cvar	0x63766172	// CVT Variations Table
#define TTF_OFF_cvt	0x63767420	// Control Value Table (REQ)
#define TTF_OFF_fpgm	0x6670676d	// Font Program (REQ)
#define TTF_OFF_fvar	0x66766172	// Font Variations Table (TBD)
#define TTF_OFF_gasp	0x67617370	// Grid-fitting and Scan-conversion Procedure Table
#define TTF_OFF_GDEF	0x47444546	// Glyph Definition Table (TBD, updated for subsets)
#define TTF_OFF_glyf	0x676c7966	// Glyph Table (REQ, updated for subsets)
#define TTF_OFF_GPOS	0x47504f53	// Glyph Positioning Table (TBD, updated for subsets)
#define TTF_OFF_GSUB	0x47535542	// Glyph Substitution Table (TBD, updated for subsets)
#define TTF_OFF_gvar	0x67776172	// Glyph Variations Table (TBD, updated for subsets)
#define TTF_OFF_hdmx	0x68646d78	// Horizontal Device Metrics (TBD, updated for subsets)
#define TTF_OFF_head	0x68656164	// Font Header Table (REQ, updated "indexToLocFormat" for subsets)
#define TTF_OFF_hhea	0x68686561	// Horizontal Header Table (REQ)
#define TTF_OFF_hmtx	0x686d7478	// Horizontal Metrics Table (REQ, updated for subsets)
#define TTF_OFF_HVAR	0x48564152	// Horizontal Metrics Variations Table (TBD, updated for subsets)
#define TTF_OFF_kern	0x6b65726e	// Kerning (not included for subsets)
#define TTF_OFF_loca	0x6c6f6361	// Index to Location (REQ, updated for subsets)
#define TTF_OFF_maxp	0x6d617870	// Maximum Profile (REQ)
#define TTF_OFF_meta	0x6d657461	// Metadata Table (TBD)
#define TTF_OFF_MVAR	0x4d564152	// Metrics Variations Table (TBD)
#define TTF_OFF_name	0x6e616d65	// Naming Table (REQ)
#define TTF_OFF_OS_2	0x4f532f32	// OS/2 and Windows Metrics Table
#define TTF_OFF_post	0x706f7374	// PostScript Table (REQ, informational)
#define TTF_OFF_prep	0x70726570	// Control Value Program (REQ)
#define TTF_OFF_STAT	0x53544154	// Style Attributes Table (TBD)
#define TTF_OFF_VDMX	0x56444d58	// Vertical Device Metrics (FUTURE, updated for subsets)
#define TTF_OFF_vhea	0x76686561	// Vertical Header Table (FUTURE)
#define TTF_OFF_vmtx	0x766d7478	// Vertical Metrics Table (FUTURE, updated for subsets)
#define TTF_OFF_VVAR	0x56564152	// Vertical Metrics Variations Table (FUTURE)

#define TTF_OFF_Unicode		0	// Unicode platform ID
#define TTF_OFF_Unicode_BMP	3	// Unicode 2.0 BMP only encoding ID
#define TTF_OFF_Unicode_Full_20	4	// Unicode 2.0 full repertoire encoding ID
#define TTF_OFF_Unicode_Variants 5	// Unicode with variation sequences encoding ID
#define TTF_OFF_Unicode_Full	6	// Unicode (any version) full repertoire encoding ID

#define TTF_OFF_Mac		1	// Macintosh platform ID
#define TTF_OFF_Mac_Roman	0	// Macintosh Roman encoding ID
#define TTF_OFF_Mac_USEnglish	0	// Macintosh US English language ID

#define TTF_OFF_Windows		3	// Windows platform ID
#define TTF_OFF_Windows_Symbol	0	// Windows symbol encoding ID
#define TTF_OFF_Windows_BMP	1	// Windows UCS-2/BMP only encoding ID
#define TTF_OFF_Windows_Full	10	// Windows UCS-4/full repertoire encoding ID
#define TTF_OFF_Windows_English 9	// Windows English language ID base

// Name IDs
#define TTF_OFF_Copyright	0	// Copyright naming string
#define TTF_OFF_FontFamily	1	// Font family naming string ("Arial")
#define TTF_OFF_FontSubfamily	2	// Font sub-family naming string ("Bold")
#define TTF_OFF_UniqueID	3	// Unique font identifier
#define TTF_OFF_FontFullName	4	// Font full name ("Arial Bold")
#define TTF_OFF_FontVersion	5	// Font version number
#define TTF_OFF_PostScriptName	6	// Font PostScript name


//
// Local types...
//

typedef struct _ttf_kerning_s		// Font kerning data
{
  unsigned short left,			// Left glyph
		right;			// Right glyph
  short		adj;			// Horizontal adjustment
} _ttf_kerning_t;

typedef struct _ttf_metric_s		// Font metric information
{
  short		width,			// Advance width
		left_bearing;		// Left side bearing
} _ttf_metric_t;

typedef struct _ttf_off_dir_s		// OFF/TTF directory entry
{
  unsigned	tag;			// Table identifier
  unsigned	checksum;		// Checksum of table
  unsigned	offset;			// Offset from the beginning of the file
  unsigned	length;			// Length
} _ttf_off_dir_t;

typedef struct _ttf_off_table_s		// OFF/TTF offset table
{
  size_t	alloc_entries,		// Allocated table entries
		num_entries;		// Number of table entries
  _ttf_off_dir_t *entries;		// Table entries
} _ttf_off_table_t;

typedef struct _ttf_off_name_s		// OFF/TTF name string
{
  unsigned short platform_id,		// Platform identifier
		encoding_id,		// Encoding identifier
		language_id,		// Language identifier
		name_id,		// Name identifier
		length,			// Length of string
		offset;			// Offset from start of storage area
} _ttf_off_name_t;

typedef struct _ttf_off_names_s		// OFF/TTF naming table
{
  int		num_names;		// Number of names
  _ttf_off_name_t *names;		// Names
  unsigned char	*storage;		// Storage area
  unsigned	storage_size;		// Size of storage area
} _ttf_off_names_t;

typedef size_t (*_ttf_read_cb_t)(ttf_t *font, void *buffer, size_t bytes);
				// Font read callback, returns number of bytes read
typedef bool (*_ttf_seek_cb_t)(ttf_t *font, size_t offset);
				// Font seek callback, returns `true` on success

struct _ttf_s
{
  _ttf_read_cb_t read_cb;		// Read callback
  _ttf_seek_cb_t seek_cb;		// Seek callback
  bool		free_data;		// Do we need to free the data?
  char		*filename;		// Filename (if available)
  int		file_fd;		// File descriptor for ttfCreate
  const char	*data;			// Font data for ttfCreateData
  size_t	data_size;		// Size of font data for ttfCreateData
  size_t	data_offset;		// Offset within input
  size_t	idx;			// Font number in file
  ttf_err_cb_t	err_cb;			// Error callback, if any
  void		*err_cbdata;		// Error callback data
  unsigned	fversion;		// File version (sfntVersion) value
  _ttf_off_table_t table;		// Offset table
  _ttf_off_names_t names;		// Names
  size_t	num_fonts;		// Number of fonts in this file
  char		*copyright,		// Copyright string
		*family,		// Font family string
		*sub_family,		// Font sub-family
		*unique_id,		// Font unique ID
		*full_name,		// Font full name
		*version,		// Font version string
		*postscript_name;	// PostScript name string
  bool		is_fixed;		// Is this a fixed-width font?
  int		max_char,		// Last character in font
		min_char;		// First character in font
  size_t	num_cmap;		// Number of entries in CID to glyph map
  int		*cmap;			// Unicode character to CID to glyph map
  uint16_t	loca_format;		// 0 for 16-bit and 1 for 32-bit glyph locations
  size_t	num_glyphs;		// Number of glyphs
  unsigned	*glyph_loca;		// Glyph locations
  int		*glyph_to_cid;		// Glyph to CID map
  _ttf_metric_t	*widths[TTF_FONT_MAX_CHAR / 256];
					// Character metrics (sparse array)
  size_t	num_kerning;		// Number of kerning pairs
  _ttf_kerning_t *kerning;		// Kerning pairs
  unsigned short head_flags;		// flags from 'head' table
  unsigned short head_ppem;		// lowestRecPPEM from 'head' table
  unsigned	head_rev;		// fontRevision from 'head' table
  unsigned short head_style;		// macStyle from 'head' table
  float		units;			// Width units
  short		ascent,			// Maximum ascent above baseline
		descent,		// Maximum descent below baseline
		cap_height,		// "A" height
		x_height,		// "x" height
		x_max,			// Bounding box
		x_min,
		y_max,
		y_min,
		weight;			// Font weight
  float		italic_angle;		// Angle of italic text
  ttf_stretch_t	stretch;		// Font stretch value
  ttf_style_t	style;			// Font style
  ttf_class_t	family_class;		// Family class
};

typedef struct _ttf_off_cmap4_s		// Format 4 cmap table
{
  unsigned short startCode,		// First character
		endCode,		// Last character
		idRangeOffset;		// Offset for range (modulo 65536)
  short		idDelta;		// Delta for range (modulo 65536)
} _ttf_off_cmap4_t;

typedef struct _ttf_off_cmap12_s	// Format 12 cmap table
{
  unsigned	startCharCode,		// First character
		endCharCode,		// Last character
		startGlyphID;		// Glyph index for the first character
} _ttf_off_cmap12_t;

typedef struct _ttf_off_cmap13_s	// Format 13 cmap table
{
  unsigned	startCharCode,		// First character
		endCharCode,		// Last character
		glyphID;		// Glyph index for all characters
} _ttf_off_cmap13_t;

// Compound glyp table flags
#define TTF_OFF_compFlags_ARG_1_AND_2_ARE_WORDS		0x0001
#define TTF_OFF_compFlags_ARGS_ARE_XY_VALUES		0x0002
#define TTF_OFF_compFlags_ROUND_XY_TO_GRID		0x0004
#define TTF_OFF_compFlags_WE_HAVE_A_SCALE		0x0008
#define TTF_OFF_compFlags_MORE_COMPONENTS		0x0020
#define TTF_OFF_compFlags_WE_HAVE_AN_X_AND_Y_SCALE	0x0040
#define TTF_OFF_compFlags_WE_HAVE_A_TWO_BY_TWO		0x0080

typedef struct _ttf_off_head_s		// Font header
{
  unsigned	fontRevision;		// Font revision number
  unsigned short flags;			// Font rendering flags
  unsigned short unitsPerEm;		// Units for widths/coordinates
  short		xMin,			// Bounding box of all glyphs
		yMin,
		xMax,
		yMax;
  unsigned short macStyle;		// Mac style bits
  unsigned short lowestRecPPEM;		// Lowest recommended pixel resolution
} _ttf_off_head_t;

#define TTF_OFF_macStyle_Bold		0x01
#define TTF_OFF_macStyle_Italic		0x02
#define TTF_OFF_macStyle_Underline	0x04
#define TTF_OFF_macStyle_Outline	0x08
#define TTF_OFF_macStyle_Shadow		0x10
#define TTF_OFF_macStyle_Condensed	0x20
#define TTF_OFF_macStyle_Extended	0x40

typedef struct _ttf_off_hhea_s		// Horizontal header
{
  short		ascender,		// Ascender
		descender;		// Descender
  unsigned short numberOfHMetrics;	// Number of horizontal metrics
} _ttf_off_hhea_t;

typedef struct _ttf_off_os_2_s		// OS/2 information
{
  unsigned short usWeightClass,		// Font weight
		usWidthClass,		// Font weight
		fsType;			// Type bits
  short		sTypoAscender,		// Ascender
		sTypoDescender,		// Descender
		sxHeight,		// xHeight
		sCapHeight,		// CapHeight
		sFamilyClass;		// Family class
} _ttf_off_os_2_t;

typedef struct _ttf_off_post_s		// PostScript information
{
  float		italicAngle;		// Italic angle
  unsigned	isFixedPitch;		// Fixed-width font?
} _ttf_off_post_t;

typedef struct _ttf_subset_s		// Subset output buffer
{
  char		postscript_name[1024];	// Subset PostScript name
  _ttf_off_table_t table;		// Tag table
  size_t	num_subset;		// Number of subset glyphs
  int		*base_to_subset;	// Base to subset glyph ID lookup table
  uint16_t	*subset_to_base;	// Subset to base glyph ID lookup table
  int		loca_format;		// Format for loca table (0 = 16-bit, 1 = 32-bit)
  size_t	*loca_subset;		// Subset glyph locations
  size_t	header_size,		// Size of file header and tag table
		data_size,		// Current size of subset data
		data_alloc;		// Allocated size of subset data
  uint8_t	*data;			// Subset data
} _ttf_subset_t;


//
// Local functions...
//

static bool	add_tag(_ttf_off_table_t *t, unsigned tag, unsigned checksum, unsigned offset, unsigned length);
static int	compare_kerning(_ttf_kerning_t *a, _ttf_kerning_t *b);
static char	*copy_name(ttf_t *font, unsigned name_id);
static bool	copy_subset(ttf_t *font, _ttf_subset_t *sub, size_t length);
static bool	copy_tag(ttf_t *font, _ttf_subset_t *sub, unsigned tag);
static ttf_t	*create_font(const char *filename, const void *data, size_t datasize, size_t idx, ttf_err_cb_t err_cb, void *err_cbdata);
static void	errorf(ttf_t *font, const char *message, ...) TTF_FORMAT_ARGS(2,3);
static size_t	fd_read_cb(ttf_t *font, void *buffer, size_t bytes);
static bool	fd_seek_cb(ttf_t *font, size_t offset);
static size_t	mem_read_cb(ttf_t *font, void *buffer, size_t bytes);
static bool	mem_seek_cb(ttf_t *font, size_t offset);
static int	next_unicode(ttf_t *font, const char **s);
static bool	read_cmap(ttf_t *font);
static bool	read_head(ttf_t *font, _ttf_off_head_t *head);
static bool	read_hhea(ttf_t *font, _ttf_off_hhea_t *hhea);
static _ttf_metric_t *read_hmtx(ttf_t *font, _ttf_off_hhea_t *hhea);
static bool	read_kern(ttf_t *font);
static bool	read_loca(ttf_t *font);
static int	read_maxp(ttf_t *font);
static bool	read_names(ttf_t *font);
static bool	read_os_2(ttf_t *font, _ttf_off_os_2_t *os_2);
static bool	read_post(ttf_t *font, _ttf_off_post_t *post);
static int	read_short(ttf_t *font);
static bool	read_table(ttf_t *font);
static unsigned	read_ulong(ttf_t *font);
static int	read_ushort(ttf_t *font);
static unsigned	seek_table(ttf_t *font, unsigned tag, unsigned offset, bool required);
static bool	update_glyphset(_ttf_subset_t *sub, ttf_glyphset_t *g);
static bool	write_cmap(ttf_t *font, _ttf_subset_t *sub);
static bool	write_file_header(ttf_t *font, _ttf_subset_t *sub);
static bool	write_glyf(ttf_t *font, _ttf_subset_t *sub);
static bool	write_head(ttf_t *font, _ttf_subset_t *sub);
static bool	write_hhea(ttf_t *font, _ttf_subset_t *sub);
static bool	write_hmtx(ttf_t *font, _ttf_subset_t *sub);
static bool	write_loca(ttf_t *font, _ttf_subset_t *sub);
static bool	write_maxp(ttf_t *font, _ttf_subset_t *sub);
static bool	write_name(ttf_t *font, _ttf_subset_t *sub);
static bool	write_short(_ttf_subset_t *sub, int value);
static bool	write_subset(_ttf_subset_t *sub, const uint8_t *buffer, size_t bytes);
static bool	write_ulong(_ttf_subset_t *sub, unsigned value);
static bool	write_ushort(_ttf_subset_t *sub, unsigned value);


//
// 'ttfContainsChar()' - Test for the presence of a Unicode character in a font.
//

bool					// O - `true` if font contains the character, `false` otherwise
ttfContainsChar(ttf_t *font,		// I - Font
                int   ch)		// I - Unicode character
{
  return (font && ch >= 0 && ch < (int)font->num_cmap && font->cmap[ch] > 0);
}


//
// 'ttfContainsChars()' - Test for the presence of all characters in a UTF-8 (Unicode) string in a font.
//

bool					// O - `true` if font contains the characters in the string, `false` otherwise
ttfContainsChars(ttf_t      *font,	// I - Font
                 const char *s)		// I - UTF-8 string
{
  int	ch;				// Current unicode character


  // Range check input...
  if (!font || !s)
    return (false);

  while ((ch = next_unicode(font, &s)) != 0)
  {
    if (!ttfContainsChar(font, ch))
      return (false);
  }

  return (true);
}


//
// 'ttfCreate()' - Create a new font object for the named font file.
//
// This function creates a new font object for the named TrueType or OpenType
// font file or collection.  The "filename" argument specifies the name of the
// file to read.
//
// The "idx" argument specifies the font to load from a collection - the first
// font is number `0`.  Once created, you can call the @link ttfGetNumFonts@
// function to determine whether the loaded font file is a collection with more
// than one font.
//
// The "err_cb" and "err_cbdata" arguments specify a callback function and data
// pointer for receiving error messages.  If `NULL`, errors are sent to the
// `stderr` file.  The callback function receives the data pointer and a text
// message string, for example:
//
// ```
// void my_err_cb(void *err_cbdata, const char *message)
// {
//   fprintf(stderr, "ERROR: %s\\n", message);
// }
// ```
//

ttf_t *					// O - New font object
ttfCreate(const char   *filename,	// I - Filename
          size_t       idx,		// I - Font number to create in collection (0-based)
          ttf_err_cb_t err_cb,		// I - Error callback or `NULL` to log to stderr
          void         *err_cbdata)	// I - Error callback data
{
  TTF_DEBUG("ttfCreate(filename=\"%s\", idx=%u, err_cb=%p, err_cbdata=%p)\n", filename, (unsigned)idx, (void *)err_cb, err_cbdata);

  // Range check input..
  if (!filename)
  {
    errno = EINVAL;
    return (NULL);
  }

  // Open and return the font...
  return (create_font(filename, /*data*/NULL, /*datasize*/0, idx, err_cb, err_cbdata));
}


//
// 'ttfCreateData()' - Create a new font object from a memory buffer.
//
// This function creates a new font object from a memory buffer.  The "data"
// argument specifies a pointer to the first byte of data and the "datasize"
// argument specifies the length of the memory buffer in bytes.
//
// > **Note:** The caller is responsible for ensuring that the memory buffer is
// > available until the font object is deleted with @link ttfDelete@.
//
// The "idx" argument specifies the font to load from a collection - the first
// font is number `0`.  Once created, you can call the @link ttfGetNumFonts@
// function to determine whether the loaded font file is a collection with more
// than one font.
//
// The "err_cb" and "err_cbdata" arguments specify a callback function and data
// pointer for receiving error messages.  If `NULL`, errors are sent to the
// `stderr` file.  The callback function receives the data pointer and a text
// message string, for example:
//
// ```
// void my_err_cb(void *err_cbdata, const char *message)
// {
//   fprintf(stderr, "ERROR: %s\\n", message);
// }
// ```
//

ttf_t *					// O - New font object
ttfCreateData(const void   *data,	// I - Buffer
              size_t       datasize,	// I - Size of buffer in bytes
	      size_t       idx,		// I - Font number to create in collection (0-based)
	      ttf_err_cb_t err_cb,	// I - Error callback or `NULL` to log to stderr
	      void         *err_cbdata)	// I - Error callback data
{
  TTF_DEBUG("ttfCreateData(data=%p, datasize=%lu, idx=%u, err_cb=%p, err_cbdata=%p)\n", data, (unsigned long)datasize, (unsigned)idx, (void *)err_cb, err_cbdata);

  // Range check input..
  if (!data || datasize == 0)
  {
    errno = EINVAL;
    return (NULL);
  }

  // Open and return the font...
  return (create_font(/*filename*/NULL, data, datasize, idx, err_cb, err_cbdata));
}


//
// 'ttfCreateSubset()' - Create a subset of a font containing the glyph set.
//

ttf_t *					// O - Subset font or `NULL` on error
ttfCreateSubset(ttf_t          *font,	// I - Base font
                ttf_glyphset_t *g)	// I - Characters we need
{
  _ttf_subset_t	sub;			// Subset buffer
  ttf_t		*subfont = NULL;	// Subset font
  size_t	i;			// Looping var
  _ttf_off_dir_t *current;		// Current table entry
  size_t	num_tags;		// Number of tagged entries that we'll be copying
  unsigned	tags[100];		// Tags to keep
  bool		status = true;		// Copy status
  unsigned	subid;			// Subset ID
  char		subid_str[7];		// Subset ID string


  // Range check input...
  if (!font || !g || g->font != font)
    return (NULL);

  // Copy what we need from the base font...
  memset(&sub, 0, sizeof(sub));

  // TODO: Come up with a cleverer way of assigning a subset ID
  subid = (unsigned)time(NULL);

  subid_str[0] = 'A' + ((subid / 26 / 26 / 26 / 26 / 26) % 26);
  subid_str[1] = 'A' + ((subid / 26 / 26 / 26 / 26) % 26);
  subid_str[2] = 'A' + ((subid / 26 / 26 / 26) % 26);
  subid_str[3] = 'A' + ((subid / 26 / 26) % 26);
  subid_str[4] = 'A' + ((subid / 26) % 26);
  subid_str[5] = 'A' + (subid % 26);
  subid_str[6] = '\0';

  snprintf(sub.postscript_name, sizeof(sub.postscript_name), "%s+%s", subid_str, font->postscript_name);

  // Scan the base font and flag tags that indicate we can't subset...
  for (i = font->table.num_entries, current = font->table.entries, num_tags = 0; i > 0; i --, current ++)
  {
    if (current->tag == TTF_OFF_bhed)
    {
      errorf(font, "Unable to create a subset of a bitmap font.");
      return (NULL);
    }
    else if (current->tag == TTF_OFF_kern)
    {
      // Don't need kerning for subsets...
      continue;
    }
    else if (current->tag != TTF_OFF_cmap && current->tag != TTF_OFF_COLR && current->tag != TTF_OFF_CPAL && current->tag != TTF_OFF_cvt && current->tag != TTF_OFF_fpgm && current->tag != TTF_OFF_gasp && current->tag != TTF_OFF_glyf && current->tag != TTF_OFF_head && current->tag != TTF_OFF_hhea && current->tag != TTF_OFF_hmtx && current->tag != TTF_OFF_loca && current->tag != TTF_OFF_maxp && current->tag != TTF_OFF_name && current->tag != TTF_OFF_OS_2 && current->tag != TTF_OFF_post && current->tag != TTF_OFF_prep)
    {
//      errorf(font, "WARNING: Ignoring '%c%c%c%c' table from base font.", current->tag >> 24, (current->tag >> 16) & 255, (current->tag >> 8) & 255, current->tag & 255);
      continue;
    }
    else if (num_tags > (sizeof(tags) / sizeof(tags[0])))
    {
      errorf(font, "Too many tagged entries in the base font.");
      return (NULL);
    }

    tags[num_tags] = current->tag;
    num_tags ++;
  }

  // Compute the header size and initialize data_size to the same value...
  sub.header_size = sub.data_size = 12 + 16 * num_tags;

  // Update glyph set based on dependencies...
  if (!update_glyphset(&sub, g))
    goto done;

  // Copy/write tags...
  for (i = 0; i < num_tags; i ++)
  {
    if (tags[i] == TTF_OFF_cmap)
      status = write_cmap(font, &sub);
    else if (tags[i] == TTF_OFF_glyf)
      status = write_glyf(font, &sub);
    else if (tags[i] == TTF_OFF_head)
      status = write_head(font, &sub);
    else if (tags[i] == TTF_OFF_hhea)
      status = write_hhea(font, &sub);
    else if (tags[i] == TTF_OFF_hmtx)
      status = write_hmtx(font, &sub);
    else if (tags[i] == TTF_OFF_loca)
      status = write_loca(font, &sub);
    else if (tags[i] == TTF_OFF_maxp)
      status = write_maxp(font, &sub);
    else if (tags[i] == TTF_OFF_name)
      status = write_name(font, &sub);
    else
      status = copy_tag(font, &sub, tags[i]);

    if (!status)
      goto done;
  }

  TTF_DEBUG("ttfCreateSubset: data_size=%u\n", (unsigned)sub.data_size);

  if (!write_file_header(font, &sub))
  {
    free(sub.data);
    goto done;
  }

  // Create a font from the data...
  if ((subfont = create_font(/*filename*/NULL, sub.data, sub.data_size, /*idx*/0, font->err_cb, font->err_cbdata)) != NULL)
  {
    // Let the subset font manage the data pointer...
    subfont->free_data = true;
    sub.data           = NULL;
  }
  else
  {
    // Subset is bad, report it and free the data...
    errorf(font, "Unable to create a subset font.");
  }

  // Cleanup
  done:

  free(sub.data);
  free(sub.loca_subset);
  free(sub.base_to_subset);
  free(sub.subset_to_base);

  // Return whatever we made...
  return (subfont);
}


//
// 'ttfDelete()' - Free all memory used for a font family object.
//

void
ttfDelete(ttf_t *font)			// I - Font
{
  int	i;				// Looping var


  // Range check input...
  if (!font)
    return;

  // Close the font file...
  if (font->file_fd >= 0)
    close(font->file_fd);

  free(font->filename);

  // Free all memory used...
  free(font->copyright);
  free(font->family);
  free(font->sub_family);
  free(font->unique_id);
  free(font->full_name);
  free(font->version);
  free(font->postscript_name);

  free(font->table.entries);
  free(font->names.names);
  free(font->names.storage);

  free(font->cmap);
  free(font->glyph_loca);
  free(font->glyph_to_cid);

  for (i = 0; i < 256; i ++)
    free(font->widths[i]);

  free(font);
}


//
// 'ttfGetAscent()' - Get the maximum height of non-accented characters.
//

int					// O - Ascent in 1000ths
ttfGetAscent(ttf_t *font)		// I - Font
{
  return (font ? (int)(1000 * font->ascent / font->units) : 0);
}


//
// 'ttfGetBounds()' - Get the bounds of all characters in a font.
//
// This function gets the bounds of all characters in a font.  The "bounds"
// argument is a pointer to a `ttf_rect_t` structure that will be filled with
// the limits for characters in the font scaled to a 1000x1000 unit square.
//

ttf_rect_t *				// O - Bounds or `NULL` on error
ttfGetBounds(ttf_t      *font,		// I - Font
             ttf_rect_t *bounds)	// I - Bounds buffer
{
  // Range check input...
  if (!font || !bounds)
  {
    if (bounds)
      memset(bounds, 0, sizeof(ttf_rect_t));

    return (NULL);
  }

  bounds->left   = 1000.0f * font->x_min / font->units;
  bounds->right  = 1000.0f * font->x_max / font->units;
  bounds->bottom = 1000.0f * font->y_min / font->units;
  bounds->top    = 1000.0f * font->y_max / font->units;

  return (bounds);
}


//
// 'ttfGetCapHeight()' - Get the height of capital letters.
//

int					// O - Capital letter height in 1000ths
ttfGetCapHeight(ttf_t *font)		// I - Font
{
  return (font ? (int)(1000 * font->cap_height / font->units) : 0);
}


//
// 'ttfGetCIDs()' - Get the glyph to Unicode mapping table.
//

const int *				// O - CID table
ttfGetCIDs(ttf_t  *font,		// I - Font
           size_t *num_cids)		// O - Number of entries in table
{
  // Range check input...
  if (!font || !num_cids)
  {
    if (num_cids)
      *num_cids = 0;

    return (NULL);
  }

  if (!font->glyph_to_cid)
  {
    size_t	i;			// Looping var
    int		gid;			// Current glyph ID

    if ((font->glyph_to_cid = (int *)calloc(font->num_glyphs, sizeof(int))) == NULL)
    {
      *num_cids = 0;
      return (NULL);
    }

    for (i = 0; i < font->num_cmap; i ++)
    {
      if ((gid = font->cmap[i]) >= 0 && gid < font->num_glyphs)
        font->glyph_to_cid[gid] = (int)i;
    }
  }

  *num_cids = font->num_glyphs;

  return (font->glyph_to_cid);
}


//
// 'ttfGetCMap()' - Get the Unicode to glyph mapping table.
//

const int *				// O - CMap table
ttfGetCMap(ttf_t  *font,		// I - Font
           size_t *num_cmap)		// O - Number of entries in table
{
  // Range check input...
  if (!font || !num_cmap)
  {
    if (num_cmap)
      *num_cmap = 0;

    return (NULL);
  }

  *num_cmap = font->num_cmap;
  return (font->cmap);
}


//
// 'ttfGetCopyright()' - Get the copyright text for a font.
//

const char *				// O - Copyright text
ttfGetCopyright(ttf_t *font)		// I - Font
{
  return (font ? font->copyright : NULL);
}


//
// 'ttfGetData()' - Get the in-memory data for a font, if any.
//

const void *				// O - Data buffer or `NULL` if none
ttfGetData(ttf_t  *font,		// I - Font
           size_t *data_size)		// O - Size of data
{
  if (font && font->data)
  {
    if (data_size)
      *data_size = font->data_size;

    return (font->data);
  }

  if (data_size)
    *data_size = 0;

  return (NULL);
}


//
// 'ttfGetDescent()' - Get the maximum depth of non-accented characters.
//

int					// O - Descent in 1000ths
ttfGetDescent(ttf_t *font)		// I - Font
{
  return (font ? (int)(1000 * font->descent / font->units) : 0);
}


//
// 'ttfGetExtents()' - Get the extents of a UTF-8 string.
//
// This function computes the extents of the UTF-8 string "s" when rendered
// using the specified font "font" and size "size".  The "extents" argument is
// a pointer to a `ttf_rect_t` structure that is filled with the extents of a
// simple rendering of the string with no kerning or rewriting applied.  The
// values are scaled using the specified font size.
//

ttf_rect_t *				// O - Pointer to extents or `NULL` on error
ttfGetExtents(
    ttf_t      *font,			// I - Font
    float      size,			// I - Font size
    const char *s,			// I - String
    ttf_rect_t *extents)		// O - Extents of the string
{
  bool		first = true;		// First character?
  int		ch,			// Current character
		width = 0;		// Width
  _ttf_metric_t	*widths;		// Widths


  TTF_DEBUG("ttfGetExtents(font=%p, size=%.2f, s=\"%s\", extents=%p)\n", (void *)font, size, s, (void *)extents);

  // Make sure extents is zeroed out...
  if (extents)
    memset(extents, 0, sizeof(ttf_rect_t));

  // Range check input...
  if (!font || size <= 0.0f || !s || !extents)
    return (NULL);

  // Loop through the string...
  while ((ch = next_unicode(font, &s)) != 0)
  {
    // Find its width...
    if (ch < TTF_FONT_MAX_CHAR && (widths = font->widths[ch / 256]) != NULL)
    {
      if (first)
      {
        extents->left = -widths[ch & 255].left_bearing / font->units;
        first         = false;
      }

      width += widths[ch & 255].width;
    }
    else if ((widths = font->widths[0]) != NULL)
    {
      // Use the ".notdef" (0) glyph width...
      if (first)
      {
        extents->left = -widths[0].left_bearing / font->units;
        first         = false;
      }

      width += widths[0].width;
    }
  }

  // Calculate the bounding box for the text and return...
  TTF_DEBUG("ttfGetExtents: width=%d\n", width);

  extents->bottom = size * font->y_min / font->units;
  extents->right  = size * (float)width / font->units + extents->left;
  extents->top    = size * font->y_max / font->units;

  return (extents);
}


//
// 'ttfGetFamily()' - Get the family name of a font.
//

const char *				// O - Family name
ttfGetFamily(ttf_t *font)		// I - Font
{
  return (font ? font->family : NULL);
}


//
// 'ttfGetFamilyClass()' - Get the family class of a font.
//

ttf_class_t				// O - Family class or `TTF_CLASS_UNSPEC`
ttfGetFamilyClass(ttf_t *font)		// I - Font
{
  return (font ? font->family_class : TTF_CLASS_UNSPEC);
}


//
// 'ttfGetFilename()' - Get the filename of the font, if available.
//

const char *				// O - Filename or `NULL` if it was loaded from memory
ttfGetFilename(ttf_t *font)		// I - Font
{
  return (font ? font->filename : NULL);
}


//
// 'ttfGetItalicAngle()' - Get the italic angle.
//

float					// O - Angle in degrees
ttfGetItalicAngle(ttf_t *font)		// I - Font
{
  return (font ? font->italic_angle : 0.0f);
}


//
// 'ttfGetKernedExtents()' - Get the kerned extents of a string.
//
// This function computes the kerned extents of the UTF-8 string "s" when
// rendered using the specified font "font" and size "size".  The "extents"
// argument is a pointer to a `ttf_rect_t` structure that is filled with the
// extents of a kerned rendering of the string with no rewriting applied.  The
// "adjs" argument specifies and array of `double` values up to "max_adjs" long
// containing the kerning adjustments between each pair of characters.  The
// extent and adjustment values are scaled using the specified font size.
//

size_t					// O - Number of kerned pairs
ttfGetKernedExtents(ttf_t      *font,	// I - Font
                    float      size,	// I - Font size
                    const char *s,	// I - String
                    ttf_rect_t *extents,// O - Kerned extents of string
                    size_t     max_adjs,// I - Maximum number of kerning adjustments
                    double     *adjs)	// I - Array of kerning adjustments
{
  bool		first = true;		// First character?
  int		ch,			// Current character
		width = 0;		// Width
  _ttf_metric_t	*widths;		// Widths
  size_t	num_adjs = 0;		// Number of adjustments
  _ttf_kerning_t key,			// Kerning pair search key
		*kp;			// Kerning pair, if any


  TTF_DEBUG("ttfGetKernedExtents(font=%p, size=%.2f, s=\"%s\", extents=%p, max_adjs=%u, adjs=%p)\n", (void *)font, size, s, (void *)extents, (unsigned)max_adjs, (void *)adjs);

  // Make sure extents and kerning adjustments are zeroed out...
  if (extents)
    memset(extents, 0, sizeof(ttf_rect_t));

  if (adjs && max_adjs > 0)
    memset(adjs, 0, max_adjs * sizeof(double));

  // Range check input...
  if (!font || size <= 0.0f || !s || !extents || !adjs || max_adjs == 0)
  {
    TTF_DEBUG("ttfGetKernedExtents: Bad input, returning 0.\n");
    return (0);
  }

  // Loop through the string...
  while ((ch = next_unicode(font, &s)) != 0)
  {
    // Find its width...
    if (ch < TTF_FONT_MAX_CHAR && (widths = font->widths[ch / 256]) != NULL)
    {
      if (first)
        extents->left = -widths[ch & 255].left_bearing / font->units;

      width += widths[ch & 255].width;
    }
    else if ((widths = font->widths[0]) != NULL)
    {
      // Use the ".notdef" (0) glyph width...
      if (first)
        extents->left = -widths[0].left_bearing / font->units;

      width += widths[0].width;
    }

    // Then any kerning...
    if (first)
    {
      // This is the first character in the string so save that as the left
      // glyph...
      if (ch < (int)font->num_cmap)
        key.left = (unsigned short)font->cmap[ch];
      else
        key.left = 0;

      first = false;
    }
    else if (num_adjs >= max_adjs)
    {
      // Too many pairs...
      break;
    }
    else if (font->num_kerning)
    {
      // Lookup kerning information for the current pair of characters...
      if (ch < (int)font->num_cmap)
        key.right = (unsigned short)font->cmap[ch];
      else
        key.right = 0;

      if ((kp = (_ttf_kerning_t *)bsearch(&key, font->kerning, font->num_kerning, sizeof(_ttf_kerning_t), (int (*)(const void *, const void *))compare_kerning)) != NULL)
      {
        // Found a pair, add it...
        width          += kp->adj;
        adjs[num_adjs] = size * kp->adj / font->units;
      }
      else
      {
        // No pair, so save as 0...
        adjs[num_adjs] = 0.0;
      }

      num_adjs ++;

      // The right glyph is the left glyph for the next pair...
      key.left = key.right;
    }
    else
    {
      // No kerning information, so just store 0...
      adjs[num_adjs] = 0.0;
      num_adjs ++;
    }
  }

  // Calculate the bounding box for the text and return...
  TTF_DEBUG("ttfGetKernedExtents: width=%d, returning %u.\n", width, (unsigned)num_adjs);

  extents->bottom = size * font->y_min / font->units;
  extents->right  = size * (float)width / font->units + extents->left;
  extents->top    = size * font->y_max / font->units;

  return (num_adjs);
}


//
// 'ttfGetMaxChar()' - Get the last character in the font.
//

int					// O - Last character in font
ttfGetMaxChar(ttf_t *font)		// I - Font
{
  return (font ? font->max_char : 0);
}


//
// 'ttfGetMinChar()' - Get the first character in the font.
//

int					// O - First character in font
ttfGetMinChar(ttf_t *font)		// I - Font
{
  return (font ? font->min_char : 0);
}


//
// 'ttfGetNumFonts()' - Get the number of fonts in this collection.
//

size_t					// O - Number of fonts
ttfGetNumFonts(ttf_t *font)		// I - Font
{
  return (font ? font->num_fonts : 0);
}


//
// 'ttfGetPostScriptName()' - Get the PostScript name of a font.
//

const char *				// O - PostScript name
ttfGetPostScriptName(
    ttf_t *font)			// I - Font
{
  return (font ? font->postscript_name : NULL);
}


//
// 'ttfGetStretch()' - Get the font "stretch" value...
//

ttf_stretch_t				// O - Stretch value
ttfGetStretch(ttf_t *font)		// I - Font
{
  return (font ? font->stretch : TTF_STRETCH_NORMAL);
}


//
// 'ttfGetStyle()' - Get the font style.
//

ttf_style_t				// O - Style
ttfGetStyle(ttf_t *font)		// I - Font
{
  return (font ? font->style : TTF_STYLE_NORMAL);
}


//
// 'ttfGetVersion()' - Get the version number of a font.
//

const char *				// O - Version number
ttfGetVersion(ttf_t *font)		// I - Font
{
  return (font ? font->version : NULL);
}


//
// 'ttfGetWeight()' - Get the weight of a font.
//

ttf_weight_t				// O - Weight
ttfGetWeight(ttf_t *font)		// I - Font
{
  return (font ? (ttf_weight_t)font->weight : TTF_WEIGHT_400);
}


//
// 'ttfGetWidth()' - Get the width of a single character.
//

int					// O - Width in 1000ths
ttfGetWidth(ttf_t *font,		// I - Font
            int   ch)			// I - Unicode character
{
  int	bin =  ch >> 8;			// Bin in widths array


  // Range check input...
  if (!font || ch < ' ' || ch == 0x7f || ch >= TTF_FONT_MAX_CHAR)
    return (0);

  if (font->widths[bin])
    return ((int)(1000.0f * font->widths[bin][ch & 255].width / font->units));
  else if (font->widths[0])		// .notdef
    return ((int)(1000.0f * font->widths[0][0].width / font->units));
  else
    return (0);
}


//
// 'ttfGetXHeight()' - Get the height of lowercase letters.
//

int					// O - Lowercase letter height in 1000ths
ttfGetXHeight(ttf_t *font)		// I - Font
{
  return (font ? (int)(1000 * font->x_height / font->units) : 0);
}


//
// 'ttfIsFixedPitch()' - Determine whether a font is fixedpitch.
//

bool					// O - `true` if fixed pitch, `false` otherwise
ttfIsFixedPitch(ttf_t *font)		// I - Font
{
  return (font ? font->is_fixed : false);
}


//
// 'add_tag()' - Add a table entry.
//

static bool				// O - `true` on success, `false` on error
add_tag(_ttf_off_table_t *t,		// I - Table
        unsigned         tag,		// I - Tag
        unsigned         checksum,	// I - Checksum
        unsigned         offset,	// I - Offset in file
        unsigned         length)	// I - Length in bytes
{
  _ttf_off_dir_t *current;		// Current table entry


  if (t->num_entries >= t->alloc_entries)
  {
    if ((current = (_ttf_off_dir_t *)realloc(t->entries, (t->alloc_entries + 16) * sizeof(_ttf_off_dir_t))) == NULL)
      return (false);

    t->entries       = current;
    t->alloc_entries += 16;
  }

  current           = t->entries + t->num_entries;
  current->tag      = tag;
  current->checksum = checksum;
  current->offset   = offset;
  current->length   = length;

  t->num_entries ++;

  return (true);
}


//
// 'compare_kerning()' - Compare two kerning pairs.
//

static int				// O - Result of comparison
compare_kerning(_ttf_kerning_t *a,	// I - First pair
                _ttf_kerning_t *b)	// I - Second pair
{
  if (a->left < b->left)
    return (-1);
  else if (a->left > b->left)
    return (1);
  else if (a->right < b->right)
    return (-1);
  else if (a->right > b->right)
    return (1);
  else
    return (0);
}


//
// 'copy_name()' - Copy a name string from a font.
//

static char *				// O - Name string or `NULL`
copy_name(ttf_t    *font,		// I - Font
          unsigned name_id)		// I - Name identifier
{
  int			i;		// Looping var
  _ttf_off_name_t	*name;		// Current name


  for (i = font->names.num_names, name = font->names.names; i > 0; i --, name ++)
  {
    if (name->name_id == name_id &&
        ((name->platform_id == TTF_OFF_Mac && name->language_id == TTF_OFF_Mac_USEnglish) ||
         (name->platform_id == TTF_OFF_Windows && (name->language_id & 0xff) == TTF_OFF_Windows_English)))
    {
      char	temp[1024],	// Temporary string buffer
		*tempptr,	// Pointer into temporary string
		*storptr;	// Pointer into storage
      int	chars,		// Length of string to copy in characters
		bpc;		// Bytes per character

      if ((unsigned)(name->offset + name->length) > font->names.storage_size)
      {
        TTF_DEBUG("copy_name: offset(%d)+length(%d) > storage_size(%d)\n", name->offset, name->length, font->names.storage_size);
        continue;
      }

      if (name->platform_id == TTF_OFF_Windows && name->encoding_id == TTF_OFF_Windows_BMP)
      {
        storptr = (char *)font->names.storage + name->offset;
        chars   = name->length / 2;
        bpc     = 2;
      }
      else if (name->platform_id == TTF_OFF_Windows && name->encoding_id == TTF_OFF_Windows_Full)
      {
        storptr = (char *)font->names.storage + name->offset;
        chars   = name->length / 4;
        bpc     = 4;
      }
      else
      {
        storptr = (char *)font->names.storage + name->offset;
        chars   = name->length;
        bpc     = 1;
      }

      for (tempptr = temp; chars > 0; storptr += bpc, chars --)
      {
        int ch;				// Current character

        // Convert to Unicode...
        if (bpc == 1)
          ch = *storptr;
	else if (bpc == 2)
	  ch = ((storptr[0] & 255) << 8) | (storptr[1] & 255);
	else
	  ch = (int)(((unsigned)(storptr[0] & 255) << 24) | ((unsigned)(storptr[1] & 255) << 16) | ((unsigned)(storptr[2] & 255) << 8) | (unsigned)(storptr[3] & 255));

        // Convert to UTF-8...
        if (ch < 0x80)
        {
          // ASCII...
	  if (tempptr < (temp + sizeof(temp) - 1))
	    *tempptr++ = (char)ch;
	  else
	    break;
	}
	else if (ch < 0x800)
	{
	  // Two byte UTF-8
	  if (tempptr < (temp + sizeof(temp) - 2))
	  {
	    *tempptr++ = (char)(0xc0 | (ch >> 6));
	    *tempptr++ = (char)(0x80 | (ch & 0x3f));
	  }
	  else
	    break;
	}
	else if (ch < 0x10000)
	{
	  // Three byte UTF-8
	  if (tempptr < (temp + sizeof(temp) - 3))
	  {
	    *tempptr++ = (char)(0xe0 | (ch >> 12));
	    *tempptr++ = (char)(0x80 | ((ch >> 6) & 0x3f));
	    *tempptr++ = (char)(0x80 | (ch & 0x3f));
	  }
	  else
	    break;
	}
	else
	{
	  // Four byte UTF-8
	  if (tempptr < (temp + sizeof(temp) - 4))
	  {
	    *tempptr++ = (char)(0xf0 | (ch >> 18));
	    *tempptr++ = (char)(0x80 | ((ch >> 12) & 0x3f));
	    *tempptr++ = (char)(0x80 | ((ch >> 6) & 0x3f));
	    *tempptr++ = (char)(0x80 | (ch & 0x3f));
	  }
	  else
	    break;
	}
      }

      *tempptr = '\0';

      TTF_DEBUG("copy_name: name_id(%d) = \"%s\"\n", name_id, temp);

      return (strdup(temp));
    }
  }

  TTF_DEBUG("copy_name: No English name string for %d.\n", name_id);
#ifdef DEBUG
  for (i = font->names.num_names, name = font->names.names; i > 0; i --, name ++)
  {
    if (name->name_id == name_id)
      TTF_DEBUG("copy_name: Found name_id=%d, platform_id=%d, language_id=%d(0x%04x)\n", name_id, name->platform_id, name->language_id, name->language_id);
  }
#endif // DEBUG

  return (NULL);
}


//
// 'copy_subset()' - Copy bytes from the base font to a subset.
//

static bool				// O - `true` on success, `false` on error
copy_subset(ttf_t         *font,	// I - Base font
            _ttf_subset_t *sub,		// I - Subset buffer
            size_t        length)	// I - Number of bytes to copy
{
  uint8_t	buffer[2048];		// Copy buffer
  size_t	bytes;			// Bytes read


  // Copy bytes from the base font to the subset...
  while (length > 0)
  {
    if (length > sizeof(buffer))
      bytes = sizeof(buffer);
    else
      bytes = length;

    if ((bytes = (font->read_cb)(font, buffer, bytes)) > 0)
    {
      if (!write_subset(sub, buffer, bytes))
        return (false);
    }

    length -= bytes;
  }

  return (true);
}


//
// 'copy_tag()' - Copy a tag from the base font to a subset.
//

static bool				// O - `true` on success, `false` on error
copy_tag(ttf_t         *font,		// I - Base font
         _ttf_subset_t *sub,		// I - Subset buffer
         unsigned      tag)		// I - Tag to copy
{
  size_t	length;			// Size of table


  // Find the original entry...
  if ((length = seek_table(font, tag, /*offset*/0, /*required*/true)) == 0)
    return (false);

  // Add the tag to the subset's table...
  if (!add_tag(&sub->table, tag, /* checksum */0, sub->data_size, length))
    return (false);

  // Copy bytes from the base font to the subset...
  return (copy_subset(font, sub, length));
}


//
// 'create_font()' - Create a font object from the file or data.
//

static ttf_t *
create_font(const char   *filename,	// I - Filename or `NULL`
            const void   *data,		// I - Data pointer or `NULL`
            size_t       datasize,	// I - Size of data or 0
            size_t       idx,		// I - Font index
            ttf_err_cb_t err_cb,	// I - Error callback function
            void         *err_cbdata)	// I - Error callback data
{
  ttf_t			*font = NULL;	// New font object
  size_t		i;		// Looping var
  _ttf_metric_t		*widths = NULL;	// Glyph metrics
  _ttf_off_head_t	head;		// head table
  _ttf_off_hhea_t	hhea;		// hhea table
  _ttf_off_os_2_t	os_2;		// OS/2 table
  _ttf_off_post_t	post;		// PostScript table
  _ttf_metric_t		defWidth;	// Default glyph width
  unsigned		fcUpper;	// Class portion of sFamilyClass


  TTF_DEBUG("create_font(filename=\"%s\", data=%p, datasize=%lu, idx=%u, err_cb=%p, err_cbdata=%p)\n", filename ? filename : "(null)", data, (unsigned long)datasize, (unsigned)idx, (void *)err_cb, err_cbdata);

  // Allocate memory...
  if ((font = (ttf_t *)calloc(1, sizeof(ttf_t))) == NULL)
    return (NULL);

  font->idx      = idx;
  font->err_cb   = err_cb;
  font->err_cbdata = err_cbdata;

  if (filename)
  {
    // Open the font file...
    if ((font->file_fd = open(filename, O_RDONLY | O_BINARY)) < 0)
    {
      errorf(font, "Unable to open '%s': %s", filename, strerror(errno));
      goto error;
    }

    TTF_DEBUG("create_font: file_fd=%d\n", font->file_fd);

    font->read_cb  = fd_read_cb;
    font->seek_cb  = fd_seek_cb;
    font->filename = strdup(filename);
  }
  else
  {
    // Read from memory...
    font->file_fd   = -1;
    font->data      = (const char *)data;
    font->data_size = datasize;
    font->read_cb   = mem_read_cb;
    font->seek_cb   = mem_seek_cb;
  }

  // Read the table of contents and the identifying names...
  if (!read_table(font))
    goto error;

  TTF_DEBUG("create_font: num_entries=%u\n", (unsigned)font->table.num_entries);

  if (!read_names(font))
    goto error;

  TTF_DEBUG("create_font: num_names=%d\n", font->names.num_names);

  // Copy key font meta data strings...
  font->copyright       = copy_name(font, TTF_OFF_Copyright);
  font->family          = copy_name(font, TTF_OFF_FontFamily);
  font->sub_family      = copy_name(font, TTF_OFF_FontSubfamily);
  font->unique_id       = copy_name(font, TTF_OFF_UniqueID);
  font->full_name       = copy_name(font, TTF_OFF_FontFullName);
  font->version         = copy_name(font, TTF_OFF_FontVersion);
  font->postscript_name = copy_name(font, TTF_OFF_PostScriptName);

  if (read_post(font, &post))
  {
    font->italic_angle = post.italicAngle;
    font->is_fixed     = post.isFixedPitch != 0;
  }

  TTF_DEBUG("create_font: copyright=\"%s\"\n", font->copyright);
  TTF_DEBUG("create_font: family=\"%s\"\n", font->family);
  TTF_DEBUG("create_font: postscript_name=\"%s\"\n", font->postscript_name);
  TTF_DEBUG("create_font: version=\"%s\"\n", font->version);
  TTF_DEBUG("create_font: italic_angle=%g\n", font->italic_angle);
  TTF_DEBUG("create_font: is_fixed=%s\n", font->is_fixed ? "true" : "false");

  if (!read_cmap(font))
    goto error;

  if (!read_head(font, &head))
    goto error;

  if (head.unitsPerEm == 0)
    goto error;

  font->head_flags = head.flags;
  font->head_ppem  = head.lowestRecPPEM;
  font->head_rev   = head.fontRevision;
  font->head_style = head.macStyle;
  font->units      = (float)head.unitsPerEm;
  font->x_max      = head.xMax;
  font->x_min      = head.xMin;
  font->y_max      = head.yMax;
  font->y_min      = head.yMin;

  if (head.macStyle & TTF_OFF_macStyle_Italic)
  {
    if (font->postscript_name && strstr(font->postscript_name, "Oblique"))
      font->style = TTF_STYLE_OBLIQUE;
    else
      font->style = TTF_STYLE_ITALIC;
  }
  else
    font->style = TTF_STYLE_NORMAL;

  if (!read_hhea(font, &hhea))
    goto error;

  font->ascent  = hhea.ascender;
  font->descent = hhea.descender;

  if ((font->num_glyphs = read_maxp(font)) <= 0)
    goto error;

  if (hhea.numberOfHMetrics > 0)
  {
    if ((widths = read_hmtx(font, &hhea)) == NULL)
      goto error;
  }

  if (read_os_2(font, &os_2))
  {
    // Copy key values from OS/2 table...
    static const ttf_stretch_t stretches[] =
    {
      TTF_STRETCH_ULTRA_CONDENSED,	// ultra-condensed
      TTF_STRETCH_EXTRA_CONDENSED,	// extra-condensed
      TTF_STRETCH_CONDENSED,		// condensed
      TTF_STRETCH_SEMI_CONDENSED,	// semi-condensed
      TTF_STRETCH_NORMAL,		// normal
      TTF_STRETCH_SEMI_EXPANDED,	// semi-expanded
      TTF_STRETCH_EXPANDED,		// expanded
      TTF_STRETCH_EXTRA_EXPANDED,	// extra-expanded
      TTF_STRETCH_ULTRA_EXPANDED	// ultra-expanded
    };

    if (os_2.usWidthClass >= 1 && os_2.usWidthClass <= (int)(sizeof(stretches) / sizeof(stretches[0])))
      font->stretch = stretches[os_2.usWidthClass - 1];

    if (os_2.usWeightClass < 100 || os_2.usWeightClass > 900)
      font->weight = 400;
    else
      font->weight = (short)os_2.usWeightClass;

    font->cap_height = os_2.sCapHeight;
    font->x_height   = os_2.sxHeight;

    static const ttf_class_t family_classes[] =
    {
      TTF_CLASS_NONE,			// 0 - No classification
      TTF_CLASS_OLDSTYLE_SERIFS,	// 1 - Oldstyle serifs
      TTF_CLASS_TRANSITIONAL_SERIFS,	// 2 - Transitional serifs
      TTF_CLASS_MODERN_SERIFS,		// 3 - Modern serifs
      TTF_CLASS_CLARENDON_SERIFS,	// 4 - Clarendon serifs
      TTF_CLASS_SLAB_SERIFS,		// 5 - Slab serifs
      TTF_CLASS_NONE,			// 6 - Reserved
      TTF_CLASS_FREEFORM_SERIFS,		// 7 - Freeform serifs
      TTF_CLASS_SANS_SERIF,		// 8 - Sans serif
      TTF_CLASS_ORNAMENTALS,		// 9 - Ornamentals
      TTF_CLASS_SCRIPTS,			// 10 - Scripts
      TTF_CLASS_NONE,			// 11 - Reserved
      TTF_CLASS_SYMBOLIC,		// 12 - Symbolic
      TTF_CLASS_NONE,			// 13 - Reserved
      TTF_CLASS_NONE,			// 14 - Reserved
      TTF_CLASS_NONE			// 15 - Miscellaneous
    };

    if ((fcUpper = (os_2.sFamilyClass >> 8) & 0xff) >= (sizeof(family_classes) / sizeof(family_classes[0])))
      font->family_class = TTF_CLASS_NONE;
    else
      font->family_class = family_classes[fcUpper];
  }
  else
  {
    // Default key values since there isn't an OS/2 table...
    TTF_DEBUG("create_font: Unable to read OS/2 table.\n");

    font->weight = 400;
  }

  if (font->cap_height == 0)
    font->cap_height = font->ascent;

  if (font->x_height == 0)
    font->x_height = 3 * font->ascent / 5;

  // Build a sparse glyph widths table...
  font->min_char = -1;

  if (hhea.numberOfHMetrics == 0)
  {
    // Default width is computed from the head/bhed information...
    defWidth.width        = head.xMax - head.xMin;
    defWidth.left_bearing = head.xMin;
  }
  else
  {
    // Default width is the last one...
    defWidth = widths[hhea.numberOfHMetrics - 1];
  }

  for (i = 0; i < font->num_cmap; i ++)
  {
    if (font->cmap[i] >= 0)
    {
      int	bin = (int)i / 256,	// Sub-array bin
		glyph = font->cmap[i];	// Glyph index

      // Update min/max...
      if (font->min_char < 0)
        font->min_char = (int)i;

      font->max_char = (int)i;

      // Allocate a sub-array as needed...
      if (!font->widths[bin])
        font->widths[bin] = (_ttf_metric_t *)calloc(256, sizeof(_ttf_metric_t));

      // Copy the width of the specified glyph or the default one if we are past
      // the end of the table...
      if (glyph >= hhea.numberOfHMetrics)
	font->widths[bin][i & 255] = defWidth;
      else
	font->widths[bin][i & 255] = widths[glyph];
    }

#if DEBUG > 1
    if (i >= ' ' && i < 127 && font->widths[0])
      TTF_DEBUG("create_font: width['%c']=%d(%d)\n", (char)i, font->widths[0][i].width, font->widths[0][i].left_bearing);
#endif // DEBUG > 1
  }

  // Read any kerning tables...
  if (!read_kern(font))
    goto error;

  // Cleanup and return the font...
  free(widths);

  return (font);

  // If we get here something bad happened...
  error:

  free(widths);
  ttfDelete(font);

  return (NULL);
}


//
// 'errorf()' - Show an error message.
//

static void
errorf(ttf_t      *font,		// I - Font
       const char *message,		// I - `printf`-style message string
       ...)				// I - Addition arguments as needed
{
  va_list	ap;			// Argument pointer
  char		buffer[2048];		// Message buffer


  // Format the message...
  va_start(ap, message);
  vsnprintf(buffer, sizeof(buffer), message, ap);
  va_end(ap);

  // If an error callback is set, sent the message there.  Otherwise write it
  // to stderr...
  if (font && font->err_cb)
    (font->err_cb)(font->err_cbdata, buffer);
  else
    fprintf(stderr, "%s\n", buffer);
}


//
// 'fd_read_cb()' - Read from a file.
//

static size_t				// O - Number of bytes read
fd_read_cb(ttf_t  *font,		// I - Font
           void   *buffer,		// I - Read buffer
	   size_t bytes)		// I - Number of bytes to read
{
  ssize_t	rbytes;			// Bytes read


  if ((rbytes = read(font->file_fd, buffer, bytes)) < 0)
    return (0);

  return ((size_t)rbytes);
}


//
// 'fd_seek_cb()' - Seek in a file.
//

static bool				// O - `true` on success, `false` on failure
fd_seek_cb(ttf_t  *font,		// I - Font
           size_t offset)		// I - Offset in data
{
  return (lseek(font->file_fd, (off_t)offset, SEEK_SET) == (off_t)offset);
}


//
// 'mem_read_cb()' - Read from a memory buffer.
//

static size_t				// O - Number of bytes read
mem_read_cb(ttf_t  *font,		// I - Font
            void   *buffer,		// I - Read buffer
	    size_t bytes)		// I - Number of bytes to read
{
  size_t	rbytes;			// Bytes to copy


  if (font->data_offset >= font->data_size)
    return (0);

  if ((rbytes = font->data_size - font->data_offset) > bytes)
    rbytes = bytes;

  memcpy(buffer, font->data + font->data_offset, rbytes);
  font->data_offset += rbytes;

  return (rbytes);
}


//
// 'mem_seek_cb()' - Seek in a memory buffer.
//

static bool				// O - `true` on success, `false` on error
mem_seek_cb(ttf_t  *font,		// I - Font
            size_t offset)		// I - Offset in data
{
  if (offset >= font->data_size)
  {
    errno = ENXIO;
    return (false);
  }

  font->data_offset = offset;

  return (true);
}


//
// 'next_unicode()' - Get the next Unicode character.
//

static int				// O  - Unicode character or `0` on end of string
next_unicode(ttf_t      *font,		// I  - Font
             const char **s)		// IO - Character pointer
{
  int		ch;			// Unicode character
  const char	*temp = *s;		// Pointer


  if ((temp[0] & 0xe0) == 0xc0 && (temp[1] & 0xc0) == 0x80)
  {
    // Two byte UTF-8
    ch = ((temp[0] & 0x1f) << 6) | (temp[1] & 0x3f);
    temp += 2;
  }
  else if ((temp[0] & 0xf0) == 0xe0 && (temp[1] & 0xc0) == 0x80 && (temp[2] & 0xc0) == 0x80)
  {
    // Three byte UTF-8
    ch = ((temp[0] & 0x0f) << 12) | ((temp[1] & 0x3f) << 6) | (temp[2] & 0x3f);
    temp += 3;
  }
  else if ((temp[0] & 0xf8) == 0xf0 && (temp[1] & 0xc0) == 0x80 && (temp[2] & 0xc0) == 0x80 && (temp[3] & 0xc0) == 0x80)
  {
    // Four byte UTF-8
    ch = ((temp[0] & 0x07) << 18) | ((temp[1] & 0x3f) << 12) | ((temp[2] & 0x3f) << 6) | (temp[3] & 0x3f);
    temp += 4;
  }
  else if (temp[0] & 0x80)
  {
    // Invalid UTF-8
    errorf(font, "Invalid UTF-8 sequence starting with 0x%02X.", temp[0] & 255);

    ch = 0;
    temp ++;
  }
  else
  {
    // ASCII...
    if ((ch = temp[0]) != 0)
      temp ++;
  }

  *s = temp;

  return (ch);
}


//
// 'read_cmap()' - Read the cmap table, getting the Unicode mapping table.
//

static bool				// O - `true` on success, `false` on error
read_cmap(ttf_t *font)			// I - Font
{
  unsigned	length;			// Length of cmap table
  int		i,			// Looping var
		temp,			// Temporary value
		num_tables,		// Number of cmap tables
		platform_id,		// Platform identifier (Windows or Mac)
		encoding_id,		// Encoding identifier (varies)
		cformat;		// Formap of cmap data
  unsigned	clength,		// Length of cmap data
		coffset = 0,		// Offset to cmap data
		roman_offset = 0,	// MacRoman offset
		symbol_offset = 0,	// Symbol offset
		unicode_offset = 0,	// Unicode offset
		unicode_version = 0;	// Unicode version
  int		*cmapptr;		// Pointer into cmap
#if 0
  const int	*unimap = NULL;		// Unicode character map, if any
  static const int romanmap[256] =	// MacRoman to Unicode map
  {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
        0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
        0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27,
        0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F,
    0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37,
        0x38, 0x39, 0x3A, 0x3B, 0x3C, 0x3D, 0x3E, 0x3F,
    0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47,
        0x48, 0x49, 0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F,
    0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57,
        0x58, 0x59, 0x5A, 0x5B, 0x5C, 0x5D, 0x5E, 0x5F,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67,
        0x68, 0x69, 0x6A, 0x6B, 0x6C, 0x6D, 0x6E, 0x6F,
    0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77,
        0x78, 0x79, 0x7A, 0x7B, 0x7C, 0x7D, 0x7E, 0x7F,
    0xC4, 0xC5, 0xC7, 0xC9, 0xD1, 0xD6, 0xDC, 0xE1,
        0xE0, 0xE2, 0xE4, 0xE3, 0xE5, 0xE7, 0xE9, 0xE8,
    0xEA, 0xEB, 0xED, 0xEC, 0xEE, 0xEF, 0xF1, 0xF3,
        0xF2, 0xF4, 0xF6, 0xF5, 0xFA, 0xF9, 0xFB, 0xFC,
    0x2020, 0xB0, 0xA2, 0xA3, 0xA7, 0x2022, 0xB6, 0xDF,
        0xAE, 0xA9, 0x2122, 0xB4, 0xA8, 0x2260, 0xC6, 0xD8,
    0x221E, 0xB1, 0x2264, 0x2265, 0xA5, 0xB5, 0x2202, 0x2211,
        0x220F, 0x3C0, 0x222B, 0xAA, 0xBA, 0x3A9, 0xE6, 0xF8,
    0xBF, 0xA1, 0xAC, 0x221A, 0x192, 0x2248, 0x2206, 0xAB,
        0xBB, 0x2026, 0xA0, 0xC0, 0xC3, 0xD5, 0x152, 0x153,
    0x2013, 0x2014, 0x201C, 0x201D, 0x2018, 0x2019, 0xF7, 0x25CA,
        0xFF, 0x178, 0x2044, 0x20AC, 0x2039, 0x203A, 0xFB01, 0xFB02,
    0x2021, 0xB7, 0x201A, 0x201E, 0x2030, 0xC2, 0xCA, 0xC1,
        0xCB, 0xC8, 0xCD, 0xCE, 0xCF, 0xCC, 0xD3, 0xD4,
    0xF8FF, 0xD2, 0xDA, 0xDB, 0xD9, 0x131, 0x2C6, 0x2DC,
        0xAF, 0x2D8, 0x2D9, 0x2DA, 0xB8, 0x2DD, 0x2DB, 0x2C7
  };
#endif /* 0 */


  // Find the cmap table...
  if (seek_table(font, TTF_OFF_cmap, 0, true) == 0)
    return (false);

  if ((temp = read_ushort(font)) != 0)
  {
    errorf(font, "Unknown cmap version %d.", temp);
    return (false);
  }

  if ((num_tables = read_ushort(font)) < 1)
  {
    errorf(font, "No cmap tables to read.");
    return (false);
  }

  TTF_DEBUG("read_cmap: num_tables=%d\n", num_tables);

  // Find a Unicode table we can use...
  for (i = 0; i < num_tables; i ++)
  {
    platform_id = read_ushort(font);
    encoding_id = read_ushort(font);
    coffset     = read_ulong(font);

    TTF_DEBUG("read_cmap: table[%d].platform_id=%d, encoding_id=%d, coffset=%u\n", i, platform_id, encoding_id, coffset);

    if (platform_id == TTF_OFF_Unicode && (encoding_id == TTF_OFF_Unicode_BMP || encoding_id == TTF_OFF_Unicode_Full_20 || encoding_id == TTF_OFF_Unicode_Full))
    {
      if (unicode_offset == 0 || (unicode_version < 3 && encoding_id == TTF_OFF_Unicode_Full_20) || (unicode_version < 4 && encoding_id == TTF_OFF_Unicode_Full))
      {
        TTF_DEBUG("read_cmap: Possibly using table %d.\n", i);
        unicode_offset  = coffset;
        unicode_version = encoding_id == TTF_OFF_Unicode_BMP ? 2 : encoding_id == TTF_OFF_Unicode_Full_20 ? 3 : 4;
      }
    }
    else if (platform_id == TTF_OFF_Windows && (encoding_id == TTF_OFF_Windows_BMP || encoding_id == TTF_OFF_Windows_Full))
    {
      if (unicode_offset == 0 || (unicode_version < 4 && encoding_id == TTF_OFF_Windows_Full))
      {
        TTF_DEBUG("read_cmap: Possibly using table %d.\n", i);
        unicode_offset  = coffset;
        unicode_version = encoding_id == TTF_OFF_Windows_BMP ? 2 : 4;
      }
    }
    else if (platform_id == TTF_OFF_Mac && encoding_id == TTF_OFF_Mac_Roman)
    {
      roman_offset = coffset;
    }
    else if (platform_id == TTF_OFF_Windows && encoding_id == TTF_OFF_Windows_Symbol)
    {
      symbol_offset = coffset;
    }
  }

  if (unicode_offset)
  {
    TTF_DEBUG("read_cmap: Using Unicode/Windows BMP cmap table at offset %lu.\n", (unsigned long)unicode_offset);
    coffset = unicode_offset;
  }
  else if (symbol_offset)
  {
    TTF_DEBUG("read_cmap: Using Windows Symbol cmap table at offset %lu.\n", (unsigned long)symbol_offset);
    coffset = symbol_offset;
  }
  else if (roman_offset)
  {
    TTF_DEBUG("read_cmap: Using MacRoman cmap table at offset %lu.\n", (unsigned long)roman_offset);
    coffset = roman_offset;
  }
  else
  {
    errorf(font, "No usable cmap table.");
    return (false);
  }

  if ((length = seek_table(font, TTF_OFF_cmap, coffset, true)) == 0)
    return (false);

  if ((cformat = read_ushort(font)) < 0)
  {
    errorf(font, "Unable to read cmap table format at offset %u.", coffset);
    return (false);
  }

  TTF_DEBUG("read_cmap: cformat=%d\n", cformat);

  switch (cformat)
  {
    case 0 :
        {
          // Format 0: Byte encoding table.
          //
          // This is a simple 8-bit mapping.
          size_t	j;		// Looping var
          unsigned char bmap[256];	// Byte map buffer

	  if ((unsigned)read_ushort(font) == (unsigned)-1)
	  {
	    errorf(font, "Unable to read cmap format 0 table length at offset %u.", coffset);
	    return (false);
	  }

          /* language = */ read_ushort(font);

          if (length > (256 + 6) || length < 7)
          {
	    errorf(font, "Bad cmap format 0 table length %u at offset %u.", length, coffset);
	    return (false);
          }

	  font->num_cmap = length - 6;

	  if ((font->cmap = (int *)malloc(font->num_cmap * sizeof(int))) == NULL)
	  {
	    errorf(font, "Unable to allocate cmap table.");
	    return (false);
	  }

          if ((font->read_cb)(font, bmap, font->num_cmap) != font->num_cmap)
          {
	    errorf(font, "Unable to read cmap table length at offset %u.", coffset);
	    return (false);
          }

	  // Copy into the actual cmap table...
	  for (j = 0; j < font->num_cmap; j ++)
	    font->cmap[j] = bmap[j];
        }
        break;

    case 4 :
        {
          // Format 4: Segment mapping to delta values.
          //
          // This is an overly complicated linear way of encoding a sparse
          // mapping table.  And it uses 1-based indexing with modulo
          // arithmetic...
          int		ch,		// Current character
			seg,		// Current segment
			glyph,		// Current glyph
			segCount,	// Number of segments
			numGlyphIdArray,// Number of glyph IDs
			*glyphIdArray;	// Glyph IDs
          _ttf_off_cmap4_t *segments,	// Segment data
			*segment;	// This segment


          // Read the table...
	  if ((clength = (unsigned)read_ushort(font)) == (unsigned)-1)
	  {
	    errorf(font, "Unable to read cmap format 4 table length at offset %u.", coffset);
	    return (false);
	  }

	  TTF_DEBUG("read_cmap: clength=%u\n", clength);

          /* language = */       read_ushort(font);
          segCount             = read_ushort(font) / 2;
	  /* searchRange = */    read_ushort(font);
	  /* entrySelectoed = */ read_ushort(font);
	  /* rangeShift = */     read_ushort(font);

          TTF_DEBUG("read_cmap: segCount=%d\n", segCount);

          if (segCount < 2)
          {
	    errorf(font, "Bad cmap format 4 table - segment count is %d.", segCount);
	    return (false);
          }

          numGlyphIdArray = ((int)clength - 8 * segCount - 16) / 2;
          segments        = (_ttf_off_cmap4_t *)calloc((size_t)segCount, sizeof(_ttf_off_cmap4_t));
          glyphIdArray    = (int *)calloc((size_t)numGlyphIdArray, sizeof(int));

          if (!segments || !glyphIdArray)
          {
            errorf(font, "Unable to allocate memory for cmap.");
            free(segments);
            free(glyphIdArray);
            return (false);
	  }

          TTF_DEBUG("read_cmap: numGlyphIdArray=%d\n", numGlyphIdArray);

          for (i = 0; i < segCount; i ++)
            segments[i].endCode = (unsigned short)read_ushort(font);

	  /* reservedPad = */ read_ushort(font);

          for (i = 0; i < segCount; i ++)
            segments[i].startCode = (unsigned short)read_ushort(font);

          for (i = 0; i < segCount; i ++)
            segments[i].idDelta = (short)read_short(font);

          for (i = 0; i < segCount; i ++)
            segments[i].idRangeOffset = (unsigned short)read_ushort(font);

          for (i = 0; i < numGlyphIdArray; i ++)
            glyphIdArray[i] = read_ushort(font);

          for (i = 0, segment = segments; i < segCount; i ++, segment ++)
          {
            TTF_DEBUG("read_cmap: segment[%d].startCode=%d, endCode=%d, idDelta=%d, idRangeOffset=%d\n", i, segment->startCode, segment->endCode, segment->idDelta, segment->idRangeOffset);

            if (segment->startCode > segment->endCode)
            {
	      errorf(font, "Bad cmap format 4 table segment %u to %u.", segments->startCode, segment->endCode);
	      free(segments);
	      free(glyphIdArray);
	      return (false);
            }

            // Based on the end code of the segment table, allocate space for the
            // uncompressed cmap table...
            if (segment->endCode >= font->num_cmap)
	      font->num_cmap = segment->endCode + 1;
          }

#if DEBUG > 1
          for (i = 0; i < numGlyphIdArray; i ++)
            TTF_DEBUG("read_cmap: glyphIdArray[%d]=%d\n", i, glyphIdArray[i]);
#endif /* DEBUG > 1 */

	  if (font->num_cmap == 0 || font->num_cmap > TTF_FONT_MAX_CHAR)
	  {
	    errorf(font, "Invalid cmap format 4 table with %u characters.", (unsigned)font->num_cmap);
	    free(segments);
	    free(glyphIdArray);
	    return (false);
	  }

	  font->cmap = cmapptr = (int *)malloc(font->num_cmap * sizeof(int));

	  if (!font->cmap)
          {
            errorf(font, "Unable to allocate memory for cmap.");
            free(segments);
            free(glyphIdArray);
            return (false);
	  }

          memset(cmapptr, -1, font->num_cmap * sizeof(int));

          // Now loop through the segments and assign glyph indices from the
          // array...
          for (seg = segCount, segment = segments; seg > 0; seg --, segment ++)
          {
            for (ch = segment->startCode; ch <= segment->endCode; ch ++)
            {
              if (segment->idRangeOffset)
              {
                // Use an "obscure indexing trick" (words from the spec, not
                // mine) to look up the glyph index...
                temp = (int)(segment->idRangeOffset / 2 - segCount + (ch - segment->startCode) + (segment - segments));

#if DEBUG > 1
                TTF_DEBUG("read_cmap: ch=%d, temp=%d\n", ch, temp);
#endif // DEBUG > 1

                if (temp < 0 || temp >= numGlyphIdArray)
                  glyph = -1;
		else
		  glyph = (glyphIdArray[temp] + segment->idDelta) & 65535;
              }
              else
              {
                // Just use idDelta to compute a glyph index...
                glyph = (ch + segment->idDelta) & 65535;
	      }

	      cmapptr[ch] = glyph;
            }
	  }

          // Free the segment data...
	  free(segments);
	  free(glyphIdArray);
        }
        break;

    case 6 :
        {
          // Format 6: Trimmed table mapping
          //
          // A simple linear map: start character, number of characters, and
          // glyph indices.
          unsigned	firstCode,	// First character code
			entryCount;	// Number of glyphs

	  if (read_ushort(font) == 0)
	  {
	    errorf(font, "Unable to read cmap format 6 table length at offset %u.", coffset);
	    return (false);
	  }

          /*languageCode*/ read_ushort(font);
	  firstCode      = read_ushort(font);
	  entryCount     = read_ushort(font);

	  // Allocate space for the uncompressed cmap table...
	  font->num_cmap = firstCode + entryCount;
          TTF_DEBUG("read_cmap: num_cmap=%u\n", (unsigned)font->num_cmap);
          if (font->num_cmap == 0)
          {
	    errorf(font, "Invalid cmap format 6 table with %u characters.", (unsigned)font->num_cmap);
	    return (false);
          }

	  font->cmap = cmapptr = (int *)malloc(font->num_cmap * sizeof(int));

	  if (!font->cmap)
          {
            errorf(font, "Unable to allocate memory for cmap.");
            return (false);
	  }

	  memset(cmapptr, -1, font->num_cmap * sizeof(int));

	  // Now loop through the groups and assign glyph indices from the
	  // array...
	  for (cmapptr += firstCode; entryCount > 0; cmapptr ++, entryCount --)
	    *cmapptr = read_ushort(font);
        }
        break;

    case 12 :
	{
	  // Format 12: Segmented coverage
	  //
	  // A simple sparse linear segment mapping format.
	  unsigned	ch,		// Current character
			gidx,		// Current group
			nGroups;	// Number of groups
	  _ttf_off_cmap12_t *groups,	// Groups
			*group;		// This group

	  // Read the table...
          /* reserved */ read_ushort(font);

	  if (read_ulong(font) == 0)
	  {
	    errorf(font, "Unable to read cmap format 12 table length at offset %u.", coffset);
	    return (false);
	  }

	  /* language = */ read_ulong(font);
	  nGroups        = read_ulong(font);

	  TTF_DEBUG("read_cmap: nGroups=%u\n", nGroups);

	  if (nGroups > TTF_FONT_MAX_GROUPS)
	  {
	    errorf(font, "Invalid cmap format 12 table with %u groups.", nGroups);
	    return (false);
	  }

	  if ((groups = (_ttf_off_cmap12_t *)calloc(nGroups, sizeof(_ttf_off_cmap12_t))) == NULL)
          {
            errorf(font, "Unable to allocate memory for cmap.");
            return (false);
	  }

	  for (gidx = 0, group = groups, font->num_cmap = 0; gidx < nGroups; gidx ++, group ++)
	  {
	    group->startCharCode = read_ulong(font);
	    group->endCharCode   = read_ulong(font);
	    group->startGlyphID  = read_ulong(font);
	    TTF_DEBUG("read_cmap: [%u] startCharCode=%u, endCharCode=%u, startGlyphID=%u\n", gidx, group->startCharCode, group->endCharCode, group->startGlyphID);

            if (group->startCharCode > group->endCharCode)
            {
	      errorf(font, "Bad cmap format 12 table segment %u to %u.", group->startCharCode, group->endCharCode);
	      free(groups);
	      return (false);
            }
            else if (group->startCharCode >= TTF_FONT_MAX_CHAR || group->endCharCode >= TTF_FONT_MAX_CHAR)
            {
              // Ignore ranges outside what we choose to support...
              continue;
            }

            if (group->endCharCode >= font->num_cmap)
              font->num_cmap = group->endCharCode + 1;
	  }

	  // Based on the end code of the segent table, allocate space for the
	  // uncompressed cmap table...
          TTF_DEBUG("read_cmap: num_cmap=%u\n", (unsigned)font->num_cmap);

	  if (font->num_cmap == 0 || font->num_cmap > TTF_FONT_MAX_CHAR)
	  {
	    errorf(font, "Invalid cmap format 12 table with %u characters.", (unsigned)font->num_cmap);
	    free(groups);
	    return (false);
	  }

	  font->cmap = cmapptr = (int *)malloc(font->num_cmap * sizeof(int));

	  if (!font->cmap)
          {
            errorf(font, "Unable to allocate memory for cmap.");
            free(groups);
            return (false);
	  }

	  memset(cmapptr, -1, font->num_cmap * sizeof(int));

	  // Now loop through the groups and assign glyph indices from the
	  // array...
	  for (gidx = 0, group = groups; gidx < nGroups; gidx ++, group ++)
	  {
	    if (group->startCharCode >= TTF_FONT_MAX_CHAR || group->endCharCode >= TTF_FONT_MAX_CHAR)
	      continue;

            for (ch = group->startCharCode; ch <= group->endCharCode && ch < font->num_cmap; ch ++)
              cmapptr[ch] = (int)(group->startGlyphID + ch - group->startCharCode);
          }

	  // Free the group data...
	  free(groups);
	}
        break;

    case 13 :
	{
	  // Format 13: Many-to-one range mappings
	  //
	  // Typically used for fonts of last resort where multiple characters
	  // map to the same glyph.
	  unsigned	ch,		// Current character
			gidx,		// Current group
			nGroups;	// Number of groups
	  _ttf_off_cmap13_t *groups,	// Groups
			*group;		// This group

	  // Read the table...
          /* reserved */ read_ushort(font);

	  if (read_ulong(font) == 0)
	  {
	    errorf(font, "Unable to read cmap format 13 table length at offset %u.", coffset);
	    return (false);
	  }

	  /* language = */ read_ulong(font);
	  nGroups        = read_ulong(font);

	  TTF_DEBUG("read_cmap: nGroups=%u\n", nGroups);

	  if (nGroups > TTF_FONT_MAX_GROUPS)
	  {
	    errorf(font, "Invalid cmap format 13 table with %u groups.", nGroups);
	    return (false);
	  }

	  if ((groups = (_ttf_off_cmap13_t *)calloc(nGroups, sizeof(_ttf_off_cmap13_t))) == NULL)
	  {
	    errorf(font, "Unable to allocate memory for cmap.");
	    return (false);
	  }

	  for (gidx = 0, group = groups, font->num_cmap = 0; gidx < nGroups; gidx ++, group ++)
	  {
	    group->startCharCode = read_ulong(font);
	    group->endCharCode   = read_ulong(font);
	    group->glyphID       = read_ulong(font);
	    TTF_DEBUG("read_cmap: [%u] startCharCode=%u, endCharCode=%u, glyphID=%u\n", gidx, group->startCharCode, group->endCharCode, group->glyphID);

            if (group->startCharCode > group->endCharCode)
            {
	      errorf(font, "Bad cmap format 13 table segment %u to %u.", group->startCharCode, group->endCharCode);
	      free(groups);
	      return (false);
            }
            else if (group->startCharCode >= TTF_FONT_MAX_CHAR || group->endCharCode >= TTF_FONT_MAX_CHAR)
            {
              continue;
            }

            if (group->endCharCode >= font->num_cmap)
              font->num_cmap = group->endCharCode + 1;
	  }

	  // Based on the end code of the segent table, allocate space for the
	  // uncompressed cmap table...
          TTF_DEBUG("read_cmap: num_cmap=%u\n", (unsigned)font->num_cmap);

	  if (font->num_cmap == 0 || font->num_cmap > TTF_FONT_MAX_CHAR)
	  {
	    errorf(font, "Invalid cmap format 13 table with %u characters.", (unsigned)font->num_cmap);
	    free(groups);
	    return (false);
	  }

	  font->cmap = cmapptr = (int *)malloc(font->num_cmap * sizeof(int));

	  if (!font->cmap)
	  {
	    errorf(font, "Unable to allocate cmap.");
	    free(groups);
	    return (false);
	  }

	  memset(cmapptr, -1, font->num_cmap * sizeof(int));

	  // Now loop through the groups and assign glyph indices from the
	  // array...
	  for (gidx = 0, group = groups; gidx < nGroups; gidx ++, group ++)
	  {
            if (group->startCharCode >= TTF_FONT_MAX_CHAR || group->endCharCode >= TTF_FONT_MAX_CHAR)
              continue;

            for (ch = group->startCharCode; ch <= group->endCharCode && ch < font->num_cmap; ch ++)
              cmapptr[ch] = (int)group->glyphID;
          }

	  // Free the group data...
	  free(groups);
	}
        break;

    default :
        errorf(font, "Unsupported cmap format %d tables.", cformat);
        return (false);
  }

#ifdef DEBUG
  cmapptr = font->cmap;
  for (i = 0; i < (int)(font->num_cmap - 8); i += 8)
  {
    if (cmapptr[i] >= 0 || cmapptr[i + 1] >= 0 || cmapptr[i + 2] >= 0 || cmapptr[i + 3] >= 0 || cmapptr[i + 4] >= 0 || cmapptr[i + 5] >= 0 || cmapptr[i + 6] >= 0 || cmapptr[i + 7] >= 0)
      TTF_DEBUG("read_cmap; cmap[%06X]: %6d %6d %6d %6d %6d %6d %6d %6d\n", i, cmapptr[i], cmapptr[i + 1], cmapptr[i + 2], cmapptr[i + 3], cmapptr[i + 4], cmapptr[i + 5], cmapptr[i + 6], cmapptr[i + 7]);
  }
  if (i < (int)font->num_cmap)
  {
    TTF_DEBUG("read_cmap; cmap[%06X]:", i);
    while (i < (int)font->num_cmap)
    {
      TTF_DEBUG(" %6d", cmapptr[i]);
      i ++;
    }
    TTF_DEBUG("\n");
  }
#endif // DEBUG

  return (true);
}


//
// 'read_head()' - Read the head/bhed table.
//

static bool				// O - `true` on success, `false` on error
read_head(ttf_t           *font,	// I - Font
	  _ttf_off_head_t *head)	// O - head table data
{
  memset(head, 0, sizeof(_ttf_off_head_t));

  if (seek_table(font, TTF_OFF_head, 0, false) == 0)
  {
    if (seek_table(font, TTF_OFF_bhed, 0, true) == 0)
      return (false);
  }

  /* majorVersion */       read_ushort(font);
  /* minorVersion */       read_ushort(font);
  head->fontRevision     = read_ulong(font);
  /* checkSumAdjustment */ read_ulong(font);
  /* magicNumber */        read_ulong(font);
  head->flags            = (unsigned short)read_ushort(font);
  head->unitsPerEm       = (unsigned short)read_ushort(font);
  /* created */            read_ulong(font); read_ulong(font);
  /* modified */           read_ulong(font); read_ulong(font);
  head->xMin             = (short)read_short(font);
  head->yMin             = (short)read_short(font);
  head->xMax             = (short)read_short(font);
  head->yMax             = (short)read_short(font);
  head->macStyle         = (unsigned short)read_ushort(font);
  head->lowestRecPPEM    = read_ushort(font);
  /* fontDirectionHint */  read_short(font);
  font->loca_format      = read_ushort(font);

  return (true);
}


//
// 'read_hhea()' - Read the hhea table.
//

static bool				// O - `true` on success, `false` on error
read_hhea(ttf_t           *font,	// I - Font
          _ttf_off_hhea_t *hhea)	// O - hhea table data
{
  int	temp;				// Temporary read value


  memset(hhea, 0, sizeof(_ttf_off_hhea_t));

  if (seek_table(font, TTF_OFF_hhea, 0, false) == 0)
    return (true);

  /* majorVersion */        read_ushort(font);
  /* minorVersion */        read_ushort(font);
  hhea->ascender          = (short)read_short(font);
  hhea->descender         = (short)read_short(font);
  /* lineGap */             read_short(font);
  /* advanceWidthMax */     read_ushort(font);
  /* minLeftSideBearing */  read_short(font);
  /* minRightSideBearing */ read_short(font);
  /* mMaxExtent */          read_short(font);
  /* caretSlopeRise */      read_short(font);
  /* caretSlopeRun */       read_short(font);
  /* caretOffset */         read_short(font);
  /* (reserved) */          read_short(font);
  /* (reserved) */          read_short(font);
  /* (reserved) */          read_short(font);
  /* (reserved) */          read_short(font);
  /* metricDataFormat */    read_short(font);
  if ((temp = read_ushort(font)) < 0)
    return (false);
  else
    hhea->numberOfHMetrics = (unsigned short)temp;

  return (true);
}


//
// 'read_hmtx()' - Read the horizontal metrics from the font.
//

static _ttf_metric_t *			// O - Array of glyph metrics
read_hmtx(ttf_t           *font,	// I - Font
          _ttf_off_hhea_t *hhea)	// O - hhea table data
{
  unsigned	length;			// Length of hmtx table
  unsigned	i;			// Looping var
  _ttf_metric_t	*widths;		// Glyph metrics array


  if ((length = seek_table(font, TTF_OFF_hmtx, 0, true)) == 0)
    return (NULL);

  if (length < (unsigned)(4 * hhea->numberOfHMetrics))
  {
    errorf(font, "Length of hhea table is only %u, expected at least %d.", length, 4 * hhea->numberOfHMetrics);
    return (NULL);
  }

  if ((widths = (_ttf_metric_t *)calloc((size_t)hhea->numberOfHMetrics, sizeof(_ttf_metric_t))) == NULL)
    return (NULL);

  for (i = 0; i < hhea->numberOfHMetrics; i ++)
  {
    widths[i].width        = (short)read_ushort(font);
    widths[i].left_bearing = (short)read_short(font);

    TTF_DEBUG("read_hmtx: widths[%d].width=%d, .left_bearing=%d\n", i, widths[i].width, widths[i].left_bearing);
  }

  return (widths);
}


//
// 'read_kern()' - Read the kerning table.
//

static bool				// O - `true` on success, `false` on error
read_kern(ttf_t *font)			// I - Font
{
  unsigned	i, j,			// Looping vars
		length,			// Table length
		version,		// Table version
		nTables,		// Number of kerning tables
		coverage,		// Coverage of kerning table
		nPairs;			// Number of kerning pairs
  _ttf_kerning_t *k;			// Current kerning pair


  TTF_DEBUG("read_kern(font=%p)\n", (void *)font);

  // Find the kern table...
  if (seek_table(font, TTF_OFF_kern, 0, false) == 0)
  {
    TTF_DEBUG("read_kern: No kern table, returning true.\n");
    return (true);
  }

  // Get the version and number of tables...
  if ((version = (unsigned)read_ushort(font)) != 0)
  {
    TTF_DEBUG("read_kern: Unsupported kern table version %d, returning false.\n", version);
//    errorf(font, "Unsupported kern table version %d.", version);
    return (false);
  }

  if ((nTables = (unsigned)read_ushort(font)) == 0)
  {
    TTF_DEBUG("read_kern: No subtables in kern table, returning false.\n");
    errorf(font, "No subtables in kern table.");
    return (false);
  }

  TTF_DEBUG("read_kern: nTables=%u\n", nTables);

  // Then read all the tables...
  for (i = 0; i < nTables; i ++)
  {
    if ((version = (unsigned)read_ushort(font)) != 0)
    {
      TTF_DEBUG("read_kern: Unsupported kern subtable version %d, returning false.\n", version);
      errorf(font, "Unsupported kern subtable version %d.", version);
      return (false);
    }

    if ((length = (unsigned)read_ushort(font)) == 0)
    {
      TTF_DEBUG("read_kern: Empty kern subtable, returning false.\n");
      errorf(font, "Empty kern subtable.");
      return (false);
    }

    TTF_DEBUG("read_kern: length[%u]=%u\n", i, length);

    if ((coverage = (unsigned)read_ushort(font)) != 1)
    {
      char	buffer[1024];		// Read buffer
      unsigned	bytes;			// Bytes read

      TTF_DEBUG("read_kern: coverage=%u, skipping.\n", coverage);

      for (i = length - 6; i > 0; i -= bytes)
      {
        if ((bytes = length) > sizeof(buffer))
          bytes = sizeof(buffer);

        if ((font->read_cb)(font, buffer, bytes) != bytes)
	{
	  TTF_DEBUG("read_kern: Unable to skip kern subtable, returning false.\n");
	  errorf(font, "Unable to skip kern subtable.");
	  return (false);
	}
      }

      continue;
    }

    if ((nPairs = (unsigned)read_ushort(font)) == 0)
    {
      TTF_DEBUG("read_kern: No pairs in kern subtable, returning false.\n");
      errorf(font, "No pairs in kern subtable.");
      return (false);
    }

    if ((nPairs + font->num_kerning) > TTF_FONT_MAX_KERNING)
    {
      TTF_DEBUG("read_kern: Too many pairs (%u) in kern subtable, returning false.\n", (unsigned)(nPairs + font->num_kerning));
      errorf(font, "Too many pairs in kern subtable.");
      return (false);
    }

    /*searchRange   = */read_ushort(font);
    /*entrySelector = */read_ushort(font);
    /*rangeShift    = */read_ushort(font);

    // Allocate kerning pairs for the font...
    if ((k = realloc(font->kerning, (font->num_kerning + nPairs) * sizeof(_ttf_kerning_t))) == NULL)
    {
      TTF_DEBUG("read_kern: Unable to allocate memory for %u kerning pairs, returning false.\n", nPairs);
      errorf(font, "Unable to allocate memory for %u kerning pairs.", nPairs);
      return (false);
    }

    font->kerning     = k;
    k                 += font->num_kerning;
    font->num_kerning += nPairs;

    // Read the pairs...
    for (j = 0; j < nPairs; j ++)
    {
      k->left  = (unsigned short)read_ushort(font);
      k->right = (unsigned short)read_ushort(font);
      k->adj   = (short)read_short(font);
      k ++;
    }
  }

  if (font->num_kerning)
    qsort(font->kerning, font->num_kerning, sizeof(_ttf_kerning_t), (int (*)(const void *, const void *))compare_kerning);

  TTF_DEBUG("read_kern: %u kerning pairs in font, returning true.\n", (unsigned)font->num_kerning);

  return (true);
}


//
// 'read_loca()' - Read the glyph location index.
//

static bool				// O - `true` on success, `false` on failure
read_loca(ttf_t *font)			// I - Font
{
  size_t	i;			// Looping var


  // Have we already read it?
  if (font->glyph_loca)
    return (true);

  // No, read it...
  if (seek_table(font, TTF_OFF_loca, 0, true) == 0)
  {
    TTF_DEBUG("read_loca: Seek failed.\n");
    return (false);
  }

  TTF_DEBUG("read_loca: num_glyphs=%u\n", (unsigned)font->num_glyphs);

  if ((font->glyph_loca = (unsigned *)calloc(font->num_glyphs + 1, sizeof(unsigned))) == NULL)
    return (false);

  if (font->loca_format == 0)
  {
    // Read 16-bit offsets
    for (i = 0; i <= font->num_glyphs; i ++)
    {
      font->glyph_loca[i] = read_ushort(font) * 2;
      TTF_DEBUG("read_loca: glyph_loca[%u] = %u\n", (unsigned)i, (unsigned)font->glyph_loca[i]);
    }
  }
  else
  {
    // Read 32-bit offsets
    for (i = 0; i <= font->num_glyphs; i ++)
    {
      font->glyph_loca[i] = read_ulong(font);
      TTF_DEBUG("read_loca: glyph_loca[%u] = %u\n", (unsigned)i, (unsigned)font->glyph_loca[i]);
    }
  }

  return (true);
}


//
// 'read_maxp()' - Read the number of glyphs in the font.
//

static int				// O - Number of glyphs or -1 on error
read_maxp(ttf_t *font)			// I - Font
{
  // All we care about is the number of glyphs, so just grab that...
  if (seek_table(font, TTF_OFF_maxp, 4, true) == 0)
    return (-1);
  else
    return (read_ushort(font));
}


//
// 'read_names()' - Read the name strings from a font.
//

static bool				// O - `true` on success, `false` on error
read_names(ttf_t *font)			// I - Font
{
  unsigned	length;			// Length of names table
  int		i,			// Looping var
		format,			// Name table format
		offset;			// Offset to storage
  _ttf_off_name_t *name;		// Current name


  // Find the name table...
  if ((length = seek_table(font, TTF_OFF_name, 0, true)) == 0)
    return (false);

  if ((format = read_ushort(font)) < 0 || format > 1)
  {
    errorf(font, "Unsupported name table format %d.", format);
    return (false);
  }

  TTF_DEBUG("read_names: format=%d\n", format);

  if ((font->names.num_names = read_ushort(font)) < 1)
    return (false);

  if ((font->names.names = (_ttf_off_name_t *)calloc((size_t)font->names.num_names, sizeof(_ttf_off_name_t))) == NULL)
    return (false);

  if ((offset = read_ushort(font)) < 0 || (unsigned)offset >= length)
    return (false);

  font->names.storage_size = length - (unsigned)offset;
  if (font->names.storage_size > TTF_FONT_MAX_NAMES)
  {
    errorf(font, "Name table too large - %u bytes.", (unsigned)font->names.storage_size);
    return (false);
  }

  if ((font->names.storage = malloc(font->names.storage_size)) == NULL)
    return (false);

  memset(font->names.storage, 'A', font->names.storage_size);

  for (i = font->names.num_names, name = font->names.names; i > 0; i --, name ++)
  {
    name->platform_id = (unsigned short)read_ushort(font);
    name->encoding_id = (unsigned short)read_ushort(font);
    name->language_id = (unsigned short)read_ushort(font);
    name->name_id     = (unsigned short)read_ushort(font);
    name->length      = (unsigned short)read_ushort(font);
    name->offset      = (unsigned short)read_ushort(font);

    TTF_DEBUG("name->platform_id=%d, encoding_id=%d, language_id=%d(0x%04x), name_id=%d, length=%d, offset=%d\n", name->platform_id, name->encoding_id, name->language_id, name->language_id, name->name_id, name->length, name->offset);
  }

  if (format == 1)
  {
    // Skip language_id table...
    int count = read_ushort(font);	// Number of language IDs

    TTF_DEBUG("read_names: Skipping language_id table...\n");

    while (count > 0)
    {
      /* length = */read_ushort(font);
      /* offset = */read_ushort(font);
      count --;
    }
  }

  length -= (unsigned)offset;

  if ((font->read_cb)(font, font->names.storage, length) == 0)
  {
    errorf(font, "Unable to read name table: %s", strerror(errno));
    return (false);
  }

  return (true);
}


//
// 'read_os_2()' - Read the OS/2 table.
//

static bool				// O - `true` on success, `false` on error
read_os_2(ttf_t           *font,	// I - Font
          _ttf_off_os_2_t *os_2)	// O - OS/2 table
{
  int		version;		// OS/2 table version
  unsigned char	panose[10];		// panose value


  memset(os_2, 0, sizeof(_ttf_off_os_2_t));

  // Find the OS/2 table...
  if (seek_table(font, TTF_OFF_OS_2, 0, false) == 0)
    return (false);

  if ((version = read_ushort(font)) < 0)
    return (false);

  TTF_DEBUG("read_names: version=%d\n", version);

  /* xAvgCharWidth */       read_short(font);
  os_2->usWeightClass     = (unsigned short)read_ushort(font);
  os_2->usWidthClass      = (unsigned short)read_ushort(font);
  os_2->fsType            = (unsigned short)read_ushort(font);
  /* ySubscriptXSize */     read_short(font);
  /* ySubscriptYSize */     read_short(font);
  /* ySubscriptXOffset */   read_short(font);
  /* ySubscriptYOffset */   read_short(font);
  /* ySuperscriptXSize */   read_short(font);
  /* ySuperscriptYSize */   read_short(font);
  /* ySuperscriptXOffset */ read_short(font);
  /* ySuperscriptYOffset */ read_short(font);
  /* yStrikeoutSize */      read_short(font);
  /* yStrikeoutOffset */    read_short(font);
  os_2->sFamilyClass      = (short)read_short(font);
  /* panose[10] */
  if ((font->read_cb)(font, panose, sizeof(panose)) != sizeof(panose))
    return (false);
  /* ulUnicodeRange1 */     read_ulong(font);
  /* ulUnicodeRange2 */     read_ulong(font);
  /* ulUnicodeRange3 */     read_ulong(font);
  /* ulUnicodeRange4 */     read_ulong(font);
  /* achVendID */           read_ulong(font); read_ulong(font);
                            read_ulong(font); read_ulong(font);
  /* fsSelection */         read_ushort(font);
  /* usFirstCharIndex */    read_ushort(font);
  /* usLastCharIndex */     read_ushort(font);
  os_2->sTypoAscender     = (short)read_short(font);
  os_2->sTypoDescender    = (short)read_short(font);
  /* sTypoLineGap */        read_short(font);
  /* usWinAscent */         read_ushort(font);
  /* usWinDescent */        read_ushort(font);

  if (version >= 4)
  {
    /* ulCodePageRange1 */  read_ulong(font);
    /* ulCodePageRange2 */  read_ulong(font);
    os_2->sxHeight        = (short)read_short(font);
    os_2->sCapHeight      = (short)read_short(font);
  }

  return (true);
}


//
// 'read_post()' - Read the PostScript table.
//

static bool				// O - `true` on success, `false` otherwise
read_post(ttf_t           *font,	// I - Font
          _ttf_off_post_t *post)	// I - PostScript table
{
  memset(post, 0, sizeof(_ttf_off_post_t));

  if (seek_table(font, TTF_OFF_post, 0, false) == 0)
    return (false);

  /* version            = */read_ulong(font);
  post->italicAngle     = (float)read_ulong(font) / 65536.0f;
  /* underlinePosition  = */read_ushort(font);
  /* underlineThickness = */read_ushort(font);
  post->isFixedPitch    = read_ulong(font);

  return (true);
}


//
// 'read_short()' - Read a 16-bit signed integer.
//

static int				// O - 16-bit signed integer value or EOF
read_short(ttf_t *font)			// I - Font
{
  unsigned char	buffer[2];		// Read buffer


  if ((font->read_cb)(font, buffer, sizeof(buffer)) != sizeof(buffer))
    return (EOF);
  else if (buffer[0] & 0x80)
    return (((buffer[0] << 8) | buffer[1]) - 65536);
  else
    return ((buffer[0] << 8) | buffer[1]);
}


//
// 'read_table()' - Read an OFF/TTF offset table.
//

static bool				// O - `true` on success, `false` on error
read_table(ttf_t  *font)		// I - Font
{
  int		i,			// Looping var
		num_entries;		// Number of table entries
  unsigned	temp;			// Temporary value


  // Read the table header:
  //
  //     Fixed  sfnt version (should be 0x10000 for version 1.0)
  //     USHORT numTables
  //     USHORT searchRange
  //     USHORT entrySelector
  //     USHORT rangeShift
  /* sfnt version */
  if ((temp = read_ulong(font)) != 0x10000 /* 1.0 */ &&
      temp != 0x4f54544f /* OTTO */ &&
      temp != 0x74727565 /* true */ &&
      temp != 0x74746366 /* ttcf */)
  {
    errorf(font, "Invalid font file - version is 0x%08x.", temp);
    return (false);
  }

  if (temp == 0x74746366)
  {
    // Font collection, get the number of fonts and then seek to the start of
    // the offset table for the desired font...
    size_t	idx;			// Current index

    TTF_DEBUG("read_table: Font collection\n");

    /* Version */
    if ((temp = read_ulong(font)) != 0x10000 && temp != 0x20000)
    {
      errorf(font, "Unsupported font collection version %f.", temp / 65536.0);
      return (false);
    }

    TTF_DEBUG("read_table: Collection version=%f\n", temp / 65536.0);

    /* numFonts */
    if ((temp = read_ulong(font)) == 0)
    {
      errorf(font, "No fonts in collection.");
      return (false);
    }

    font->num_fonts = (size_t)temp;

    TTF_DEBUG("read_table: numFonts=%u\n", temp);

    if (font->idx >= font->num_fonts)
      return (false);

    /* OffsetTable */
    temp = read_ulong(font);
    for (idx = font->idx; idx > 0; idx --)
      temp = read_ulong(font);

    TTF_DEBUG("read_table: Offset for font %u is %u.\n", (unsigned)font->idx, temp);

    if (!(font->seek_cb)(font, temp))
    {
      errorf(font, "Unable to seek to font %u: %s", (unsigned)font->idx, strerror(errno));
      return (false);
    }

    temp = read_ulong(font);
  }
  else
  {
    // Not a collection so just one font...
    font->num_fonts = 1;
  }

  // Save file version...
  font->fversion = temp;

  // numTables
  if ((num_entries = read_ushort(font)) <= 0)
  {
    errorf(font, "Unable to read font tables.");
    return (false);
  }

  TTF_DEBUG("read_table: num_entries=%d\n", num_entries);

  // searchRange
  if (read_ushort(font) < 0)
  {
    errorf(font, "Unable to read font tables.");
    return (false);
  }

  // entrySelector
  if (read_ushort(font) < 0)
  {
    errorf(font, "Unable to read font tables.");
    return (false);
  }

  // rangeShift
  if (read_ushort(font) < 0)
  {
    errorf(font, "Unable to read font tables.");
    return (false);
  }

 /*
  * Read the table entries...
  */

  for (i = 0; i < num_entries; i ++)
  {
    unsigned tag      = read_ulong(font);
    unsigned checksum = read_ulong(font);
    unsigned offset   = read_ulong(font);
    unsigned length   = read_ulong(font);

    TTF_DEBUG("read_table: [%d] tag='%c%c%c%c' checksum=%u offset=%u length=%u\n", i, (tag >> 24) & 255, (tag >> 16) & 255, (tag >> 8) & 255, tag & 255, checksum, offset, length);

    if (!add_tag(&font->table, tag, checksum, offset, length))
    {
      errorf(font, "Unable to allocate memory for font tables.");
      return (false);
    }
  }

  return (true);
}


//
// 'read_ulong()' - Read a 32-bit unsigned integer.
//

static unsigned				// O - 32-bit unsigned integer value or EOF
read_ulong(ttf_t *font)			// I - Font
{
  unsigned char	buffer[4];		// Read buffer


  if ((font->read_cb)(font, buffer, sizeof(buffer)) != sizeof(buffer))
    return ((unsigned)EOF);
  else
    return ((unsigned)(((unsigned)buffer[0] << 24) | ((unsigned)buffer[1] << 16) | ((unsigned)buffer[2] << 8) | (unsigned)buffer[3]));
}


//
// 'read_ushort()' - Read a 16-bit unsigned integer.
//

static int				// O - 16-bit unsigned integer value or EOF
read_ushort(ttf_t *font)		// I - Font
{
  unsigned char	buffer[2];		// Read buffer


  if ((font->read_cb)(font, buffer, sizeof(buffer)) != sizeof(buffer))
    return (EOF);
  else
    return ((buffer[0] << 8) | buffer[1]);
}


//
// 'seek_table()' - Seek to a specific table in a font.
//

static unsigned				// O - Length of table or 0 if not found
seek_table(ttf_t    *font,		// I - Font
           unsigned tag,		// I - Tag to find
           unsigned offset,		// I - Additional offset
           bool     required)		// I - Required table tag?
{
  size_t	i;			// Looping var
  _ttf_off_dir_t *current;		// Current entry


//  TTF_DEBUG("seek_table(font=%p, tag=%08x(%c%c%c%c), offset=%u, required=%s)\n", (void *)font, tag, (tag >> 24) & 255, (tag >> 16) & 255, (tag >> 8) & 255, tag & 255, offset, required ? "true" : "false");

  // Look up the tag in the table...
  for (i = font->table.num_entries, current = font->table.entries; i  > 0; i --, current ++)
  {
    if (current->tag == tag)
    {
      // Found it, seek and return...
      if ((font->seek_cb)(font, current->offset + offset))
      {
        // Successful seek...
        TTF_DEBUG("seek_table: Success, returning %u.\n", current->length - offset);
        return (current->length - offset);
      }
      else
      {
        // Seek failed...
        errorf(font, "Unable to seek to %c%c%c%c table: %s", (tag >> 24) & 255, (tag >> 16) & 255, (tag >> 8) & 255, tag & 255, strerror(errno));
        return (0);
      }
    }
  }

  // Not found, return 0...
  if (required)
    errorf(font, "%c%c%c%c table not found.", (tag >> 24) & 255, (tag >> 16) & 255, (tag >> 8) & 255, tag & 255);

  return (0);
}


//
// 'update_glyphset()' - Update the glyphset based on the glyph dependencies.
//

static bool				// O - `true` on success, `false` on error
update_glyphset(_ttf_subset_t  *sub,	// I - Subset buffer
                ttf_glyphset_t *g)	// I - Glyphset
{
  ttf_glyphset_t *comp;			// Composite glyphs
  int		gid,			// Current glyph ID
		sub_gid;		// Subset glyph ID
  size_t	num_subset;		// Number of glyphs in the subset
  int		numContours;		// Number of contours in glyph
  unsigned	comp_flags;		// Component flags
  int		comp_gid;		// Component glyph index
  size_t	offset;			// Offset for glyph


  // Load the loca table so we know where each glyph is in the table...
  TTF_DEBUG("update_glyphset: Loading loca table.\n");

  if (!read_loca(g->font))
  {
    TTF_DEBUG("update_glyphset: Failed to load loca table.\n");
    return (false);
  }

  // Always subset glyph 0 (notdef)
  ttfGlyphsetAddGlyph(g, 0);

  // Create a "composite" set we can work with...
  if ((comp = ttfGlyphsetCreate(g->font)) == NULL)
  {
    TTF_DEBUG("update_glyphset: Failed to create glyphset for %p.\n", g->font);
    return (false);
  }

  // Loop through the set to find any composite glyphs...
  TTF_DEBUG("update_glyphset: Scanning glyf table.\n");

  for (gid = g->min_gid, num_subset = 0; gid <= g->max_gid; gid ++)
  {
    // Skip glyphs we are not using or have already processed...
    if (!ttfGlyphsetIsPresent(g, gid))
      continue;				// Don't need to process this glyph

    if (ttfGlyphsetIsPresent(comp, gid))
      continue;				// Already processed this glyph...

    // Add this glyph to the list of glyphs we have processed...
    TTF_DEBUG("update_glyphset: Adding glyph ID %d.", gid);
    ttfGlyphsetAddGlyph(comp, gid);

    num_subset ++;

    // Load this glyph from the table...
    if (seek_table(g->font, TTF_OFF_glyf, g->font->glyph_loca[gid], /*required*/true) == 0)
    {
      ttfGlyphsetDelete(comp);
      return (false);
    }

    if ((numContours = read_short(g->font)) >= 0)
      continue;			// Simple glyph, nothing more to do...

    /* xMin */ read_short(g->font);
    /* yMin */ read_short(g->font);
    /* xMax */ read_short(g->font);
    /* yMax */ read_short(g->font);

    do
    {
      // Read this compound entry...
      comp_flags = read_ushort(g->font);
      comp_gid   = read_ushort(g->font);

      if (comp_gid >= g->font->num_glyphs)
      {
        TTF_DEBUG("update_glyphset: Bad glyph ID %d referenced by %d.\n", comp_gid, gid);
	break;
      }

      if (comp_flags & TTF_OFF_compFlags_MORE_COMPONENTS)
      {
	// Skip remainder of this definition...
	if (comp_flags & TTF_OFF_compFlags_ARG_1_AND_2_ARE_WORDS)
	{
	  /* arg1 */ read_ushort(g->font);
	  /* arg2 */ read_ushort(g->font);
	}
	else
	{
	  /* arg1and2 */ read_ushort(g->font);
	}

	if (comp_flags & TTF_OFF_compFlags_WE_HAVE_A_SCALE)
	{
	  /* scale */ read_short(g->font);
	}
	else if (comp_flags & TTF_OFF_compFlags_WE_HAVE_AN_X_AND_Y_SCALE)
	{
	  /* xscale */ read_short(g->font);
	  /* yscale */ read_short(g->font);
	}
	else if (comp_flags & TTF_OFF_compFlags_WE_HAVE_A_TWO_BY_TWO)
	{
	  /* xscale */  read_short(g->font);
	  /* scale01 */ read_short(g->font);
	  /* scale10 */ read_short(g->font);
	  /* yscale */  read_short(g->font);
	}
      }

      // See if we need to look at this glyph?
      if (!ttfGlyphsetIsPresent(g, comp_gid))
      {
        // We need this glyph, make sure we scan it...
	ttfGlyphsetAddGlyph(g, comp_gid);

	if (comp_gid < gid)
	  gid = comp_gid - 1;		// Backup to scan this one...
      }
    }
    while (comp_flags & TTF_OFF_compFlags_MORE_COMPONENTS);
  }

  ttfGlyphsetDelete(comp);

  TTF_DEBUG("update_glyphset: num_subset=%u\n", (unsigned)num_subset);

  if (num_subset == 0)
    return (false);

  // OK, now we known which glyphs we need to include, build mapping tables...
  sub->num_subset = num_subset;

  if ((sub->loca_subset = calloc(sub->num_subset + 1, sizeof(size_t))) == NULL)
  {
    errorf(g->font, "Unable to allocate memory for glyph index.");
    return (false);
  }

  if ((sub->base_to_subset = calloc(g->font->num_glyphs, sizeof(int))) == NULL)
  {
    errorf(g->font, "Unable to allocate memory for base to subset font glyph map.");
    return (false);
  }

  memset(sub->base_to_subset, -1, g->font->num_glyphs * sizeof(int));

  if ((sub->subset_to_base = calloc(num_subset, sizeof(uint16_t))) == NULL)
  {
    errorf(g->font, "Unable to allocate memory for subset to base font glyph map.");
    return (false);
  }

  for (gid = g->min_gid, sub_gid = 0, offset = 0; gid <= g->max_gid; gid ++)
  {
    if (!ttfGlyphsetIsPresent(g, gid))
      continue;				// Don't need to process this glyph

    sub->base_to_subset[gid]     = (uint16_t)sub_gid;
    sub->subset_to_base[sub_gid] = (uint16_t)gid;

    TTF_DEBUG("update_glyphset: BASE %d -> SUBSET %d\n", gid, sub_gid);
    sub_gid ++;

    offset += (g->font->glyph_loca[gid + 1] - g->font->glyph_loca[gid]);
    sub->loca_subset[sub_gid] = offset;
    TTF_DEBUG("update_glyphset: SUBLOCA %d = %u\n", sub_gid, (unsigned)offset);
  }

  // Decide whether the loca table uses 16-bit or 32-bit offsets...
  sub->loca_format = sub->loca_subset[sub->num_subset] >= 131072 ? 1 : 0;

  return (true);
}


//
// 'write_file_header()' - Write the subset file header.
//

static bool				// O - `true` on success, `false` on error
write_file_header(ttf_t         *font,	// I - Base font
                  _ttf_subset_t *sub)	// I - Subset buffer
{
  size_t	data_size;		// Original size of subset font
  size_t	i;			// Looping var
  _ttf_off_dir_t *current;		// Current table entry
  uint16_t	srange,			// searchRange
		eselector,		// entrySelector value
		rshift;			// rangeShift value


  // Calculate stupid, useless table search parameters that nobody uses...
  for (i = 0; i < 8; i ++)
  {
    if ((2 << i) > sub->table.num_entries)
      break;
  }

  eselector = (uint16_t)i;
  srange    = 16 << i;
  rshift    = (uint16_t)(16 * sub->table.num_entries) - srange;

  TTF_DEBUG("write_file_header: numTables=%u, searchRange=%u, entrySelector=%u, rangeShift=%u\n", (unsigned)sub->table.num_entries, srange, eselector, rshift);

  // Rewind temporarily to write the file header...
  data_size      = sub->data_size;
  sub->data_size = 0;

  // Write the header and tag table...
  write_ulong(sub, font->fversion);
  write_ushort(sub, sub->table.num_entries);
  write_ushort(sub, srange);
  write_ushort(sub, eselector);
  write_ushort(sub, rshift);

  for (i = sub->table.num_entries, current = sub->table.entries; i > 0; i --, current ++)
  {
    write_ulong(sub, current->tag);
    write_ulong(sub, current->checksum);
    write_ulong(sub, current->offset);
    write_ulong(sub, current->length);
  }

  if (sub->data_size > sub->header_size)
  {
    errorf(font, "File header was too big (%lu > %lu bytes).", (unsigned long)sub->data_size, (unsigned long)sub->header_size);
    return (false);
  }

  // Return the the end of the data...
  sub->data_size = data_size;

  return (true);
}


//
// 'write_cmap()' - Write the subset cmap table.
//

static bool				// O - `true` on success, `false` on error
write_cmap(ttf_t         *font,		// I - Base font
           _ttf_subset_t *sub)		// I - Subset buffer
{
  bool		status = true;		// Write status
  size_t	i, j;			// Looping vars
  unsigned	length,			// Length of cmap table
		groups_length;		// Length of CMap groups
  size_t	num_groups;		// Number of CMap groups
  _ttf_off_cmap12_t *groups,		// CMap groups
		*group;			// Current CMap group
  size_t	num_cmap;		// Size of cmaps
  const int	*base_cmap;		// CMap of base font
  int		*sub_cmap;		// CMap of subset font


  // Figure out which characters are part of this font...
  if ((base_cmap = ttfGetCMap(font, &num_cmap)) == NULL)
    return (false);

  if ((sub_cmap = (int *)calloc(num_cmap, sizeof(int))) == NULL)
    return (false);

  for (i = 0; i < num_cmap; i ++)
  {
    if (base_cmap[i] < 0 || sub->base_to_subset[base_cmap[i]] < 0)
    {
      // Not in either font...
      sub_cmap[i] = -1;
    }
    else
    {
      // Map the base font glyph to the subset font (there or not)...
      sub_cmap[i] = sub->base_to_subset[base_cmap[i]];
    }
  }

  // Now build the groups.  Worst case we have "num_subset" groups, so allocate
  // the groups up front...
  if ((groups = (_ttf_off_cmap12_t *)calloc(sub->num_subset, sizeof(_ttf_off_cmap12_t))) == NULL)
  {
    status = false;
    goto done;
  }

  for (i = 0, num_groups = 0, group = groups; i < num_cmap; i ++)
  {
    if (sub_cmap[i] < 0)
      continue;

    for (j = i + 1; j < num_cmap; j ++)
    {
      if (sub_cmap[j] != (sub_cmap[j - 1] + 1))
      {
        j --;
        break;
      }
    }

    if (num_groups >= sub->num_subset)
    {
      TTF_DEBUG("write_cmap: Too many groups, stopped at CID %u.\n", (unsigned)i);
      status = false;
      goto done;
    }

    group->startCharCode = i;
    group->endCharCode   = j;
    group->startGlyphID  = sub_cmap[i];

    num_groups ++;
    group ++;
    i = j;
  }

  // Compute sizes...
  groups_length = 16 + num_groups * 12;
  length        = 12 + groups_length;

  // Write a single cmap table for the subset font...
  if (!add_tag(&sub->table, TTF_OFF_cmap, /*checksum*/0, sub->data_size, length))
    return (false);

  /* version */        status &= write_ushort(sub, 0);
  /* numTables */      status &= write_ushort(sub, 1);
  /* platformID */     status &= write_ushort(sub, TTF_OFF_Windows);
  /* encodingID */     status &= write_ushort(sub, TTF_OFF_Windows_Full);
  /* subtableOffset */ status &= write_ulong(sub, 12);

  /* format */         status &= write_ushort(sub, 12);
  /* reserved */       status &= write_ushort(sub, 0);
  /* length */         status &= write_ulong(sub, groups_length);
  /* language */       status &= write_ulong(sub, 0);
  /* numGroups */      status &= write_ulong(sub, num_groups);

  for (i = num_groups, group = groups; i > 0; i --, group ++)
  {
    /* startCharCode */ status &= write_ulong(sub, group->startCharCode);
    /* endCharCode */   status &= write_ulong(sub, group->endCharCode);
    /* startGlyphID */  status &= write_ulong(sub, group->startGlyphID);
  }

  done:

  free(sub_cmap);
  free(groups);

  return (status);
}


//
// 'write_glyf()' - Write the subset glyf table.
//

static bool				// O - `true` on success, `false` on error
write_glyf(ttf_t         *font,		// I - Base font
           _ttf_subset_t *sub)		// I - Subset buffer
{
  bool		status = true;		// Write status
  size_t	i;			// Looping var
  uint16_t	gid;			// Base font glyph ID
  int		numberOfContours,	// Number of contours
		xMin,			// Minimum X
		yMin,			// Minimum Y
		xMax,			// Maximum X
		yMax;			// Maximum Y
  size_t	glength;		// Size of glyph


  if (!add_tag(&sub->table, TTF_OFF_glyf, /*checksum*/0, sub->data_size, sub->loca_subset[sub->num_subset]))
    return (false);

  for (i = 0; i < sub->num_subset; i ++)
  {
    // Find the base font glyph...
    gid = sub->subset_to_base[i];

    if (seek_table(font, TTF_OFF_glyf, font->glyph_loca[gid], /*required*/true) == 0)
      return (false);

    if ((glength = font->glyph_loca[gid + 1] - font->glyph_loca[gid]) == 0)
      continue;

    // Read and copy this glyph to the subset...
    numberOfContours = read_short(font);
    xMin             = read_short(font);
    yMin             = read_short(font);
    xMax             = read_short(font);
    yMax             = read_short(font);

    TTF_DEBUG("write_glyf: Copying glyph %u to subset %u: glength=%u, numberOfComponents=%d, xMin=%d, yMin=%d, xMax=%d, yMax=%d\n", gid, (unsigned)i, (unsigned)glength, numberOfContours, xMin, yMin, xMax, yMax);

    status &= write_short(sub, numberOfContours);
    status &= write_short(sub, xMin);
    status &= write_short(sub, yMin);
    status &= write_short(sub, xMax);
    status &= write_short(sub, yMax);

    if (numberOfContours >= 0)
    {
      // Simple glyph description
      status &= copy_subset(font, sub, glength - 10);
    }
    else if (numberOfContours < 0)
    {
      // Compound glyph description
      unsigned	comp_flags;		// Component flags
      uint16_t	comp_gid;		// Component glyph index
      unsigned	comp_length;		// Number of extra bytes

      do
      {
	// Read this compound entry...
	comp_flags = read_ushort(font);
	comp_gid   = read_ushort(font);

	if (comp_gid >= font->num_glyphs)
	{
	  TTF_DEBUG("write_glyf: Bad glyph ID %u for %u.\n", comp_gid, gid);
	  return (false);
	}

        comp_length = 0;

	if (comp_flags & TTF_OFF_compFlags_MORE_COMPONENTS)
	{
	  // Skip remainder of this definition...
	  if (comp_flags & TTF_OFF_compFlags_ARG_1_AND_2_ARE_WORDS)
	    comp_length += 4;
	  else
	    comp_length += 2;

	  if (comp_flags & TTF_OFF_compFlags_WE_HAVE_A_SCALE)
	    comp_length += 2;
	  else if (comp_flags & TTF_OFF_compFlags_WE_HAVE_AN_X_AND_Y_SCALE)
	    comp_length += 4;
	  else if (comp_flags & TTF_OFF_compFlags_WE_HAVE_A_TWO_BY_TWO)
	    comp_length += 8;
	}

	// Copy this entry...
        status &= write_ushort(sub, comp_flags);
        status &= write_ushort(sub, sub->base_to_subset[comp_gid]);
        if (comp_length > 0)
          status &= copy_subset(font, sub, comp_length);
      }
      while (comp_flags & TTF_OFF_compFlags_MORE_COMPONENTS);
    }
  }

  return (status);
}


//
// 'write_head()' - Write the subset head table.
//

static bool				// O - `true` on success, `false` on error
write_head(ttf_t         *font,		// I - Base font
           _ttf_subset_t *sub)		// I - Subset buffer
{
  bool	status = true;			// Write status


  if (!add_tag(&sub->table, TTF_OFF_head, /*checksum*/0, sub->data_size, 54))
    return (false);

  /* majorVersion */        status &= write_ushort(sub, 1);
  /* minorVersion */        status &= write_ushort(sub, 0);
  /* fontRevision */        status &= write_ulong(sub, font->head_rev);
  /* checkSumAdjustment */  status &= write_ulong(sub, 0);
  /* magicNumber */         status &= write_ulong(sub, 0x5F0F3CF5);
  /* flags */               status &= write_ushort(sub, font->head_flags);
  /* unitsPerEm */          status &= write_ushort(sub, (unsigned short)font->units);
  /* created */             status &= write_ulong(sub, 0) && write_ulong(sub, 0);
  /* modified */            status &= write_ulong(sub, 0) && write_ulong(sub, 0);
  /* xMin */                status &= write_ushort(sub, font->x_min);
  /* yMin */                status &= write_ushort(sub, font->y_min);
  /* xMax */                status &= write_ushort(sub, font->x_max);
  /* yMax */                status &= write_ushort(sub, font->y_max);
  /* macStyle */            status &= write_ushort(sub, font->head_style);
  /* lowestRecPPEM */       status &= write_ushort(sub, font->head_ppem);
  /* fontDirectionHint */   status &= write_ushort(sub, 2);
  /* indexToLocFormat */    status &= write_ushort(sub, sub->loca_format);
  /* glyphDataFormat */     status &= write_ushort(sub, 0);

  return (status);
}


//
// 'write_hhea()' - Write the subset hhea table.
//

static bool				// O - `true` on success, `false` on error
write_hhea(ttf_t         *font,		// I - Base font
           _ttf_subset_t *sub)		// I - Subset buffer
{
  bool	status = true;			// Write status


  if (!add_tag(&sub->table, TTF_OFF_hhea, /*checksum*/0, sub->data_size, 36))
    return (false);

  /* majorVersion */        status &= write_ushort(sub, 1);
  /* minorVersion */        status &= write_ushort(sub, 0);
  /* ascender */            status &= write_ushort(sub, font->ascent);
  /* descender */           status &= write_ushort(sub, font->descent);
  /* lineGap */             status &= write_ushort(sub, 0); // TODO: Fix me
  /* advanceWidthMax */     status &= write_ushort(sub, 0); // TODO: Fix me
  /* minLeftSideBearing */  status &= write_ushort(sub, 0); // TODO: Fix me
  /* minRightSideBearing */ status &= write_ushort(sub, 0); // TODO: Fix me
  /* xMaxExtent */          status &= write_ushort(sub, 0); // TODO: Fix me
  /* caretSlopeRise */      status &= write_ushort(sub, 0); // TODO: Fix me
  /* caretSlopeRun */       status &= write_ushort(sub, 0); // TODO: Fix me
  /* caretOffset */         status &= write_ushort(sub, 0); // TODO: Fix me
  /* reserved */            status &= write_ushort(sub, 0);
  /* reserved */            status &= write_ushort(sub, 0);
  /* reserved */            status &= write_ushort(sub, 0);
  /* reserved */            status &= write_ushort(sub, 0);
  /* metricDataFormat */    status &= write_ushort(sub, 0);
  /* numberOfHMetrics */    status &= write_ushort(sub, sub->num_subset);

  return (status);
}


//
// 'write_hmtx()' - Write the subset hmtx table.
//

static bool				// O - `true` on success, `false` on error
write_hmtx(ttf_t         *font,		// I - Base font
           _ttf_subset_t *sub)		// I - Subset buffer
{
  bool		status = true;		// Write status
  size_t	i,			// Looping var
		num_cids;		// Number of CIDs in base font
  const int	*cids;			// CIDs in base font
  int		cid;			// Current character ID
  _ttf_metric_t	*m;			// Current metrics


  if ((cids = ttfGetCIDs(font, &num_cids)) == NULL)
    return (false);

  if (!add_tag(&sub->table, TTF_OFF_hmtx, /*checksum*/0, sub->data_size, 4 * sub->num_subset))
    return (false);

  for (i = 0; i < sub->num_subset; i ++)
  {
    cid = cids[sub->subset_to_base[i]];

    if (font->widths[cid >> 8])
      m = font->widths[cid >> 8] + (cid & 255);
    else
      m = font->widths[0];

    /* advanceWidth */ status &= write_ushort(sub, m->width);
    /* lsb */          status &= write_ushort(sub, m->left_bearing);
  }

  return (status);
}


//
// 'write_loca()' - Write the subset loca table.
//

static bool				// O - `true` on success, `false` on error
write_loca(ttf_t         *font,		// I - Base font
           _ttf_subset_t *sub)		// I - Subset buffer
{
  bool		status = true;		// Write status
  size_t	i;			// Looping var
  unsigned	length;			// Length of table


  if (sub->loca_format)
    length = (sub->num_subset + 1) * 4;
  else
    length = (sub->num_subset + 1) * 2;

  if (!add_tag(&sub->table, TTF_OFF_loca, /*checksum*/0, sub->data_size, length))
    return (false);

  if (sub->loca_format)
  {
    // Write 32-bit offsets...
    for (i = 0; i <= sub->num_subset; i ++)
      status &= write_ulong(sub, (unsigned)sub->loca_subset[i]);
  }
  else
  {
    // Write 16-bit offsets...
    for (i = 0; i <= sub->num_subset; i ++)
      status &= write_ushort(sub, (unsigned)(sub->loca_subset[i] / 2));
  }

  return (status);
}


//
// 'write_maxp()' - Write the subset maxp table.
//

static bool				// O - `true` on success, `false` on error
write_maxp(ttf_t         *font,		// I - Base font
           _ttf_subset_t *sub)		// I - Subset buffer
{
  bool		status = true;		// Write status
  unsigned	length;			// Length of table
  unsigned	version;		// Version number
  uint8_t	buffer[26];		// "max" values


  // Copy most of the original font's 'maxp' table, updating the numGlyphs value
  if ((length = seek_table(font, TTF_OFF_maxp, /*offset*/0, /*required*/true)) == 0)
    return (false);

  version       = read_ulong(font);
  /* numGlyphs */ read_ushort(font);

  if ((font->read_cb)(font, buffer, sizeof(buffer)) != sizeof(buffer))
    return (false);

  TTF_DEBUG("write_maxp: version=%u, numGlyphs=%u, maxXxx=[%02X%02X %02X%02X ... %02X%02X]\n", version, (unsigned)sub->num_subset, buffer[0], buffer[1], buffer[2], buffer[3], buffer[24], buffer[25]);

  // Write it out to the subset...
  if (!add_tag(&sub->table, TTF_OFF_maxp, /*checksum*/0, sub->data_size, length))
    return (false);

  status &= write_ulong(sub, version);
  status &= write_ushort(sub, sub->num_subset);
  status &= write_subset(sub, buffer, sizeof(buffer));

  return (status);
}


//
// 'write_name()' - Write the subset name table.
//

static bool				// O - `true` on success, `false` on error
write_name(ttf_t         *font,		// I - Base font
           _ttf_subset_t *sub)		// I - Subset buffer
{
  bool		status = true;		// Write status
  unsigned	storage_offset,		// Offset to start of name storage
		storage_size;		// Size of name storage
  int		i,			// Looping var
		num_names = 0;		// Number of names
  const char	*names[7],		// Names
		*nameptr;		// Pointer into name
  int		nids[7];		// Name IDs
  unsigned	offsets[7],		// Offsets to each name
		lengths[7];		// Lengths of each name


  // We want to store up to 7 names using the version 0 format:
  //
  // Copyright
  // Font Family
  // Font Sub-Family
  // Unique ID
  // Font Full Name
  // Font Version
  // PostScript Name
  //
  // All are stored as Windows English strings

  num_names    = 0;
  storage_size = 0;

  if (font->copyright)
  {
    names[num_names] = font->copyright;
    nids[num_names]  = TTF_OFF_Copyright;
    num_names ++;
  }

  if (font->family)
  {
    names[num_names] = font->family;
    nids[num_names]  = TTF_OFF_FontFamily;
    num_names ++;
  }

  if (font->sub_family)
  {
    names[num_names] = font->sub_family;
    nids[num_names]  = TTF_OFF_FontSubfamily;
    num_names ++;
  }

  if (font->unique_id)
  {
    names[num_names] = font->unique_id;
    nids[num_names]  = TTF_OFF_UniqueID;
    num_names ++;
  }

  if (font->full_name)
  {
    names[num_names] = font->full_name;
    nids[num_names]  = TTF_OFF_FontFullName;
    num_names ++;
  }

  if (font->version)
  {
    names[num_names] = font->version;
    nids[num_names]  = TTF_OFF_FontVersion;
    num_names ++;
  }

  names[num_names] = sub->postscript_name;
  nids[num_names]  = TTF_OFF_PostScriptName;
  num_names ++;

  for (i = 0; i < num_names; i ++)
  {
    lengths[i] = 2 * strlen(names[i]);	// Converting to UCS-2

    if (i > 0)
      offsets[i] = offsets[i - 1] + lengths[i - 1];
    else
      offsets[i] = 0;
  }

  storage_offset = 6 + num_names * 12;
  storage_size   = offsets[num_names - 1] + lengths[num_names - 1];

  // Write the name table...
  if (!add_tag(&sub->table, TTF_OFF_name, /*checksum*/0, sub->data_size, storage_offset + storage_size))
    return (false);

  /* version */       status &= write_ushort(sub, 0);
  /* count */         status &= write_ushort(sub, num_names);
  /* storageOffset */ status &= write_ushort(sub, storage_offset);

  for (i = 0; i < num_names; i ++)
  {
    /* platformID */   status &= write_ushort(sub, TTF_OFF_Windows);
    /* encodingID */   status &= write_ushort(sub, TTF_OFF_Windows_BMP);
    /* languageID */   status &= write_ushort(sub, TTF_OFF_Windows_English);
    /* nameID */       status &= write_ushort(sub, nids[i]);
    /* length */       status &= write_ushort(sub, lengths[i]);
    /* stringOffset */ status &= write_ushort(sub, offsets[i]);
  }

  for (i = 0; i < num_names; i ++)
  {
    for (nameptr = names[i]; *nameptr; nameptr ++)
      status &= write_ushort(sub, *nameptr);
  }

  return (status);
}


//
// 'write_short()' - Write a 16-bit signed integer.

static bool				// O - `true` on success, `false` on error
write_short(_ttf_subset_t *sub,		// I - Subset buffer
            int           value)	// I - Value
{
  uint8_t	buffer[2];		// Output buffer


  // Convert value to big-endian form...
  buffer[0] = (value & 0xff00) >> 8;
  buffer[1] = value & 255;

  // Write it...
  return (write_subset(sub, buffer, sizeof(buffer)));
}


//
// 'write_subset()' - Write bytes to the subset buffer.
//

static bool				// O - `true` on success, `false` on error
write_subset(_ttf_subset_t *sub,	// I - Subset buffer
             const uint8_t *buffer,	// I - Bytes to write
             size_t        bytes)	// I - Number of bytes to write
{
  if ((sub->data_size + bytes) > sub->data_alloc)
  {
    // Allocate more memory...
    uint8_t	*temp;			// Temporary buffer pointer

    if (sub->data_alloc > TTF_MAX_SUBSET)
      return (false);			// Too big

    if ((temp = realloc(sub->data, sub->data_size + bytes + 32768)) == NULL)
      return (false);			// Allocation failed

    sub->data       = temp;
    sub->data_alloc = sub->data_size + bytes + 32768;
  }

  memcpy(sub->data + sub->data_size, buffer, bytes);
  sub->data_size += bytes;

  return (true);
}


//
// 'write_ulong()' - Write a 32-bit unsigned integer.
//

static bool				// O - `true` on success, `false` on error
write_ulong(_ttf_subset_t *sub,		// I - Subset buffer
            unsigned      value)	// I - Value
{
  uint8_t	buffer[4];		// Output buffer


  // Convert value to big-endian form...
  buffer[0] = value >> 24;
  buffer[1] = (value >> 16) & 255;
  buffer[2] = (value >> 8) & 255;
  buffer[3] = value & 255;

  // Write it...
  return (write_subset(sub, buffer, sizeof(buffer)));
}


//
// 'write_ushort()' - Write a 16-bit unsigned integer.

static bool				// O - `true` on success, `false` on error
write_ushort(_ttf_subset_t *sub,	// I - Subset buffer
             unsigned      value)	// I - Value
{
  uint8_t	buffer[2];		// Output buffer


  // Convert value to big-endian form...
  buffer[0] = (value >> 8) & 255;
  buffer[1] = value & 255;

  // Write it...
  return (write_subset(sub, buffer, sizeof(buffer)));
}
