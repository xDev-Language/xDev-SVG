/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev-SVG
 * File......: xdev-svg.h
 *
 */

#ifndef XDEV_SVG_H
#define XDEV_SVG_H

#include <math.h>

#ifdef __cplusplus
extern "C"
{
#endif

#ifndef XBOOL_DEFINED
   #define XBOOL_DEFINED
   typedef enum xBool
   {
      F = 0,
      T = ( ! 0 )
   } xBool;
#endif

/* ---------------------------------------------------------------------------------------------
   Macros
   --------------------------------------------------------------------------------------------- */

#define NIL ( -2147483647 - 1 )
#define IIF( condition, trueValue, falseValue ) ( ( condition ) ? ( trueValue ) : ( falseValue ) )
#define UNUSED( n ) ( ( void )( n ) )
#define MAX( left, right ) IIF( ( left ) > ( right ), left, right )
#define MIN( left, right ) IIF( ( left ) < ( right ), left, right )

#define FONT_WEIGHT_THIN        100
#define FONT_WEIGHT_EXTRA_LIGHT  200
#define FONT_WEIGHT_LIGHT        300
#define FONT_WEIGHT_NORMAL       400
#define FONT_WEIGHT_MEDIUM       500
#define FONT_WEIGHT_SEMI_BOLD    600
#define FONT_WEIGHT_BOLD         700
#define FONT_WEIGHT_EXTRA_BOLD   800
#define FONT_WEIGHT_BLACK        900

#define SVG_ALIGN_LEFT           0
#define SVG_ALIGN_CENTER         1
#define SVG_ALIGN_RIGHT          2

#define PI 3.14159265358979323846

typedef struct Svg Svg;

typedef struct SvgTextStyle
{
   const char *font;
   double      size;
   int         weight;
   const char *color;
   int         align;
   double      letterSpacing;  /* Extra spacing in pixels. Zero uses the SVG default. */
} SvgTextStyle;

Svg *SvgInit( const char *path, int width, int height, double viewSize );
void SvgClose( Svg *svg );
void SvgSetBackground( Svg *svg, unsigned int color );
void SvgPen( Svg *svg, double width, const char *color, xBool round );
void SvgComment( Svg *svg, const char *comment );
void SvgLine( Svg *svg, double x1, double y1, double x2, double y2, const char *color );
void SvgFilledRect( Svg *svg, double x, double y, double width, double height, const char *color, double radius );
void SvgRect( Svg *svg, double x, double y, double width, double height, double radius, const char *color );
void SvgFilledCircle( Svg *svg, double cx, double cy, double r, const char *color );
void SvgCircle( Svg *svg, double cx, double cy, double r, double width, unsigned int color );
void SvgFilledTriangle( Svg *svg, double x1, double y1, double x2, double y2, double x3, double y3, unsigned int color );
void SvgHexagon( Svg *svg, double cx, double cy, double r, double width, int type, unsigned int color );
void SvgFilledHexagon( Svg *svg, double cx, double cy, double r, int type, unsigned int color );
void SvgFilledEllipse( Svg *svg, double cx, double cy, double rx, double ry, const char *color );
void SvgEllipse( Svg *svg, double cx, double cy, double rx, double ry, const char *color );
void SvgFilledPolygon( Svg *svg, double points[][ 2 ], int count, const char *color, double radius );
void SvgPolygon( Svg *svg, double points[][ 2 ], int count, double radius, const char *color );
void SvgFilledPath( Svg *svg, const char *path, const char *color );
void SvgPath( Svg *svg, const char *path, const char *color );
void SvgArc( Svg *svg, double cx, double cy, double r, double startAngle, double endAngle, const char *color );
void SvgFilledPie( Svg *svg, double cx, double cy, double r, double startAngle, double endAngle, const char *color );
void SvgPie( Svg *svg, double cx, double cy, double r, double startAngle, double endAngle, const char *color );
void SvgText( Svg *svg, int x, int y, const char *text, const char *font, int size, int font_weight, unsigned int color );
void SvgTextEx( Svg *svg, double x, double y, const char *text, const SvgTextStyle *style );

#ifdef __cplusplus
}
#endif

#endif /* XDEV_SVG_H */
