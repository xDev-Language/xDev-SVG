/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev-SVG
 * File......: xdev-svg.c
 *
 */

#include <locale.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "xdev-svg.h"

struct Svg
{
   FILE  *file;
   int    width;
   int    height;
   double viewSize;
   double penWidth;
   char   penColor[ 32 ];
   xBool  penRound;
};

/* ---------------------------------------------------------------------------------------------
   Helper functions
   --------------------------------------------------------------------------------------------- */

// Write numbers with a decimal point. The format contains only fixed text and numbers, with no commas.
static void svgPrintf( Svg *svg, const char *format, ... )
{
   const char *decimal = localeconv()->decimal_point;
   va_list args;

   va_start( args, format );

   if( strcmp( decimal, "." ) == 0 )
      vfprintf( svg->file, format, args );
   else
   {
      char buffer[ 4096 ];
      char *text = buffer, *point;
      size_t length = strlen( decimal );

      vsnprintf( buffer, sizeof( buffer ), format, args );

      while( ( point = strstr( text, decimal ) ) != NULL )
      {
         fwrite( text, 1, ( size_t )( point - text ), svg->file );
         fputc( '.', svg->file );
         text = point + length;
      }

      fputs( text, svg->file );
   }

   va_end( args );
}

// Escape the five characters that XML represents with entities
static void xmlEscape( Svg *svg, const char *text )
{
   for( ; *text != 0; ++text )
   {
      switch( *text )
      {
      case '&':
         fputs( "&amp;", svg->file );
         break;

      case '<':
         fputs( "&lt;", svg->file );
         break;

      case '>':
         fputs( "&gt;", svg->file );
         break;

      case '"':
         fputs( "&quot;", svg->file );
         break;

      case '\'':
         fputs( "&apos;", svg->file );
         break;

      default:
         fputc( *text, svg->file );
         break;
      }
   }
}

// XML text attribute
static void attribute( Svg *svg, const char *name, const char *value )
{
   fprintf( svg->file, " %s=\"", name );
   xmlEscape( svg, value );
   fputc( '"', svg->file );
}

// Stroke attributes. An empty color ("") uses the pen color. A round pen gives rounded caps and joins.
static void strokeAttributes( Svg *svg, const char *color )
{
   svgPrintf( svg, " stroke-width=\"%.3f\"", svg->penWidth );
   attribute( svg, "stroke", IIF( *color == 0, svg->penColor, color ) );

   if( svg->penRound )
      fputs( " stroke-linecap=\"round\" stroke-linejoin=\"round\"", svg->file );
}

static void hexagonPoints( Svg *svg, double cx, double cy, double r, int type )
{
   double offset = IIF( type == 0, PI / 2, PI / 3 );

   for( int i = 0; i < 6; ++i )
      svgPrintf( svg, "%s%.3f %.3f", IIF( i == 0, "", " " ), cx + r * cos( PI / 3 * i + offset ), cy + r * sin( PI / 3 * i + offset ) );
}

static void circleOutline( Svg *svg, double cx, double cy, double r, const char *color )
{
   svgPrintf( svg, "<circle cx=\"%.3f\" cy=\"%.3f\" r=\"%.3f\"", cx, cy, r );
   strokeAttributes( svg, color );
   fputs( " fill=\"none\"/>\n", svg->file );
}

// Start the <rect> tag. Include rx and ry only when the radius is positive.
static void rectTag( Svg *svg, double x, double y, double width, double height, double radius )
{
   svgPrintf( svg, "<rect x=\"%.3f\" y=\"%.3f\" width=\"%.3f\" height=\"%.3f\"", x, y, width, height );

   if( radius > 0 )
      svgPrintf( svg, " rx=\"%.3f\" ry=\"%.3f\"", radius, radius );
}

// Start the <ellipse> tag
static void ellipseTag( Svg *svg, double cx, double cy, double rx, double ry )
{
   svgPrintf( svg, "<ellipse cx=\"%.3f\" cy=\"%.3f\" rx=\"%.3f\" ry=\"%.3f\"", cx, cy, rx, ry );
}

// Use "x y x y ..." for the points attribute
static void pointsAttribute( Svg *svg, double points[][ 2 ], int count )
{
   for( int i = 0; i < count; ++i )
      svgPrintf( svg, "%s%.3f %.3f", IIF( i == 0, "", " " ), points[ i ][ 0 ], points[ i ][ 1 ] );
}

// Point "x y" on a circle at an angle in degrees. 0 points right and 90 points down.
static void arcPoint( Svg *svg, double cx, double cy, double r, double angle )
{
   svgPrintf( svg, "%.3f %.3f", cx + r * cos( angle * PI / 180 ), cy + r * sin( angle * PI / 180 ) );
}

// Path command " A ..." for an arc from startAngle to endAngle that spans less than a full circle
static void arcTo( Svg *svg, double cx, double cy, double r, double startAngle, double endAngle )
{
   double sweep = endAngle - startAngle;

   svgPrintf( svg, " A %.3f %.3f 0 %d %d ", r, r, IIF( fabs( sweep ) > 180, 1, 0 ), IIF( sweep > 0, 1, 0 ) );
   arcPoint( svg, cx, cy, r, endAngle );
}

// Circular sector path from the center to the arc, along the arc, and back to the center
static void piePath( Svg *svg, double cx, double cy, double r, double startAngle, double endAngle )
{
   svgPrintf( svg, "M %.3f %.3f L ", cx, cy );
   arcPoint( svg, cx, cy, r, startAngle );
   arcTo( svg, cx, cy, r, startAngle, endAngle );
   fputs( " Z", svg->file );
}

// Polygon path with corners rounded to radius, reduced where an adjoining edge is short
static void roundedPolygonPath( Svg *svg, double points[][ 2 ], int count, double radius )
{
   for( int i = 0; i < count; ++i )
   {
      double *prev = points[ IIF( i == 0, count - 1, i - 1 ) ];
      double *corner = points[ i ];
      double *next = points[ IIF( i == count - 1, 0, i + 1 ) ];
      /* Vectors from the corner to its two neighbors */
      double ux = prev[ 0 ] - corner[ 0 ];
      double uy = prev[ 1 ] - corner[ 1 ];
      double vx = next[ 0 ] - corner[ 0 ];
      double vy = next[ 1 ] - corner[ 1 ];
      double lenU = sqrt( ux * ux + uy * uy );
      double lenV = sqrt( vx * vx + vy * vy );
      double cosine, t, r;

      fputs( IIF( i == 0, "M ", " L " ), svg->file );

      /* Leave a repeated point sharp */
      if( lenU == 0 || lenV == 0 )
      {
         svgPrintf( svg, "%.3f %.3f", corner[ 0 ], corner[ 1 ] );
         continue;
      }

      ux /= lenU;
      uy /= lenU;
      vx /= lenV;
      vy /= lenV;
      cosine = ux * vx + uy * vy;

      /* Leave a straight or cusp-shaped corner sharp */
      if( fabs( cosine ) > 0.9999 )
      {
         svgPrintf( svg, "%.3f %.3f", corner[ 0 ], corner[ 1 ] );
         continue;
      }

      /* Distance from the corner to the arc tangency point, capped at half the shorter edge */
      t = radius * sqrt( ( 1 + cosine ) / ( 1 - cosine ) );
      t = MIN( t, MIN( lenU, lenV ) / 2 );
      r = t * sqrt( ( 1 - cosine ) / ( 1 + cosine ) );

      /* The arc runs clockwise on screen when the path turns right at this corner */
      svgPrintf( svg, "%.3f %.3f A %.3f %.3f 0 0 %d %.3f %.3f", corner[ 0 ] + ux * t, corner[ 1 ] + uy * t, r, r, IIF( ux * vy - uy * vx < 0, 1, 0 ), corner[ 0 ] + vx * t, corner[ 1 ] + vy * t );
   }

   fputs( " Z", svg->file );
}

/* ---------------------------------------------------------------------------------------------
   SVG
   --------------------------------------------------------------------------------------------- */

// Create an SVG of width x height using coordinates from 0 to viewSize. A viewSize of 0 uses pixels.
// Return NULL if the file cannot be created (read-only directory, file in use, no space, or out of memory).
// On Windows, use only ASCII characters in the path.
Svg *SvgInit( const char *path, int width, int height, double viewSize )
{
   Svg *svg = ( Svg * )calloc( 1, sizeof( Svg ) );

   if( !svg )
      return NULL;

   svg->file = fopen( path, "wb" );
   if( !svg->file )
   {
      free( svg );
      return NULL;
   }

   svg->width = width;
   svg->height = height;
   svg->viewSize = viewSize;
   SvgPen( svg, 1, "black", F );

   fputs( "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n", svg->file );
   fputs( "<!DOCTYPE svg PUBLIC \"-//W3C//DTD SVG 1.1//EN\" \"http://www.w3.org/Graphics/SVG/1.1/DTD/svg11.dtd\">\n", svg->file );
   fprintf( svg->file, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\"", width, height );

   if( viewSize > 0 )
      svgPrintf( svg, " viewBox=\"0 0 %g %g\">\n", viewSize, viewSize );
   else
      fprintf( svg->file, " viewBox=\"0 0 %d %d\">\n", width, height );

   return svg;
}

// Finish the drawing and close the file. Return F if something was not written, for example on a full disk.
xBool SvgClose( Svg *svg )
{
   xBool written;

   fputs( "</svg>\n", svg->file );
   written = IIF( ferror( svg->file ), F, T );

   /* The last part of the file is written only here */
   if( fclose( svg->file ) != 0 )
      written = F;

   free( svg );

   return written;
}

// Set the pen for subsequent outlines. round enables rounded caps and joins.
void SvgPen( Svg *svg, double width, const char *color, xBool round )
{
   svg->penWidth = width;
   snprintf( svg->penColor, sizeof( svg->penColor ), "%s", color );
   svg->penRound = round;
}

// Add a space before a second consecutive hyphen or after a trailing hyphen. XML forbids "--" in comments.
void SvgComment( Svg *svg, const char *comment )
{
   fputs( "<!-- ", svg->file );

   for( ; *comment != 0; ++comment )
   {
      fputc( *comment, svg->file );

      if( *comment == '-' && ( comment[ 1 ] == '-' || comment[ 1 ] == 0 ) )
         fputc( ' ', svg->file );
   }

   fputs( " -->\n", svg->file );
}

// Draw a line with the pen
void SvgLine( Svg *svg, double x1, double y1, double x2, double y2, const char *color )
{
   svgPrintf( svg, "<line x1=\"%.3f\" y1=\"%.3f\" x2=\"%.3f\" y2=\"%.3f\"", x1, y1, x2, y2 );
   strokeAttributes( svg, color );
   fputs( "/>\n", svg->file );
}

// Rectangle filled with a color
void SvgFilledRect( Svg *svg, double x, double y, double width, double height, double radius, const char *color )
{
   rectTag( svg, x, y, width, height, radius );
   attribute( svg, "fill", color );
   fputs( "/>\n", svg->file );
}

// Outline a rectangle with the pen
void SvgRect( Svg *svg, double x, double y, double width, double height, double radius, const char *color )
{
   rectTag( svg, x, y, width, height, radius );
   strokeAttributes( svg, color );
   fputs( " fill=\"none\"/>\n", svg->file );
}

// Circle filled with a color
void SvgFilledCircle( Svg *svg, double cx, double cy, double r, const char *color )
{
   svgPrintf( svg, "<circle cx=\"%.3f\" cy=\"%.3f\" r=\"%.3f\"", cx, cy, r );
   attribute( svg, "fill", color );
   fputs( "/>\n", svg->file );
}

void SvgCircle( Svg *svg, double cx, double cy, double r, double width, const char *color )
{
   svgPrintf( svg, "<circle cx=\"%.3f\" cy=\"%.3f\" r=\"%.3f\" stroke-width=\"%.3f\"", cx, cy, r, width );
   attribute( svg, "stroke", color );
   fputs( " fill=\"none\"/>\n", svg->file );
}

// Fill the whole image with a color
void SvgSetBackground( Svg *svg, const char *color )
{
   double x = 0;
   double y = 0;
   double width = svg->width;
   double height = svg->height;

   /* The square of viewSize lies in the middle, so a longer side of the image reaches beyond it */
   if( svg->viewSize > 0 )
   {
      double scale = svg->viewSize / MIN( width, height );

      width *= scale;
      height *= scale;
      x = ( svg->viewSize - width ) / 2;
      y = ( svg->viewSize - height ) / 2;
   }

   svgPrintf( svg, "<rect x=\"%g\" y=\"%g\" width=\"%g\" height=\"%g\"", x, y, width, height );
   attribute( svg, "fill", color );
   fputs( "/>\n", svg->file );
}

void SvgFilledTriangle( Svg *svg, double x1, double y1, double x2, double y2, double x3, double y3, const char *color )
{
   svgPrintf( svg, "<polygon points=\"%.3f %.3f %.3f %.3f %.3f %.3f\"", x1, y1, x2, y2, x3, y3 );
   attribute( svg, "fill", color );
   fputs( "/>\n", svg->file );
}

void SvgHexagon( Svg *svg, double cx, double cy, double r, double width, int type, const char *color )
{
   fputs( "<polygon points=\"", svg->file );
   hexagonPoints( svg, cx, cy, r, type );
   svgPrintf( svg, "\" stroke-width=\"%.3f\"", width );
   attribute( svg, "stroke", color );
   fputs( " fill=\"none\"/>\n", svg->file );
}

void SvgFilledHexagon( Svg *svg, double cx, double cy, double r, int type, const char *color )
{
   fputs( "<polygon points=\"", svg->file );
   hexagonPoints( svg, cx, cy, r, type );
   fputc( '"', svg->file );
   attribute( svg, "stroke", color );
   fputs( " stroke-width=\"1\"", svg->file );
   attribute( svg, "fill", color );
   fputs( "/>\n", svg->file );
}

// Ellipse filled with a color, with horizontal radius rx and vertical radius ry
void SvgFilledEllipse( Svg *svg, double cx, double cy, double rx, double ry, const char *color )
{
   ellipseTag( svg, cx, cy, rx, ry );
   attribute( svg, "fill", color );
   fputs( "/>\n", svg->file );
}

// Outline an ellipse with the pen
void SvgEllipse( Svg *svg, double cx, double cy, double rx, double ry, const char *color )
{
   ellipseTag( svg, cx, cy, rx, ry );
   strokeAttributes( svg, color );
   fputs( " fill=\"none\"/>\n", svg->file );
}

// Filled polygon defined by points { { x, y }, ... }
void SvgFilledPolygon( Svg *svg, double points[][ 2 ], int count, double radius, const char *color )
{
   if( radius > 0 )
   {
      fputs( "<path d=\"", svg->file );
      roundedPolygonPath( svg, points, count, radius );
   }
   else
   {
      fputs( "<polygon points=\"", svg->file );
      pointsAttribute( svg, points, count );
   }

   fputc( '"', svg->file );
   attribute( svg, "fill", color );
   fputs( "/>\n", svg->file );
}

// Outline a polygon defined by points { { x, y }, ... } with the pen
void SvgPolygon( Svg *svg, double points[][ 2 ], int count, double radius, const char *color )
{
   if( radius > 0 )
   {
      fputs( "<path d=\"", svg->file );
      roundedPolygonPath( svg, points, count, radius );
   }
   else
   {
      fputs( "<polygon points=\"", svg->file );
      pointsAttribute( svg, points, count );
   }

   fputc( '"', svg->file );
   strokeAttributes( svg, color );
   fputs( " fill=\"none\"/>\n", svg->file );
}

// Filled shape made of lines, arcs, and curves. path contains SVG path data (M, L, A, Q, C, Z).
void SvgFilledPath( Svg *svg, const char *path, const char *color )
{
   fputs( "<path", svg->file );
   attribute( svg, "d", path );
   attribute( svg, "fill", color );
   fputs( "/>\n", svg->file );
}

// Outline a path with the pen. path is the same as in SvgFilledPath().
void SvgPath( Svg *svg, const char *path, const char *color )
{
   fputs( "<path", svg->file );
   attribute( svg, "d", path );
   strokeAttributes( svg, color );
   fputs( " fill=\"none\"/>\n", svg->file );
}

// Draw a circular arc with the pen. Angles are in degrees, with 0 pointing right and 90 pointing down.
void SvgArc( Svg *svg, double cx, double cy, double r, double startAngle, double endAngle, const char *color )
{
   /* A full arc is a closed circle with no caps at the join */
   if( fabs( endAngle - startAngle ) >= 360 )
   {
      circleOutline( svg, cx, cy, r, color );
      return;
   }

   fputs( "<path d=\"M ", svg->file );
   arcPoint( svg, cx, cy, r, startAngle );
   arcTo( svg, cx, cy, r, startAngle, endAngle );

   fputc( '"', svg->file );
   strokeAttributes( svg, color );
   fputs( " fill=\"none\"/>\n", svg->file );
}

// Filled circular sector. Angles follow the same convention as in SvgArc().
void SvgFilledPie( Svg *svg, double cx, double cy, double r, double startAngle, double endAngle, const char *color )
{
   if( fabs( endAngle - startAngle ) >= 360 )
   {
      SvgFilledCircle( svg, cx, cy, r, color );
      return;
   }

   fputs( "<path d=\"", svg->file );
   piePath( svg, cx, cy, r, startAngle, endAngle );
   fputc( '"', svg->file );
   attribute( svg, "fill", color );
   fputs( "/>\n", svg->file );
}

// Outline a circular sector with the pen. Angles follow the same convention as in SvgArc().
void SvgPie( Svg *svg, double cx, double cy, double r, double startAngle, double endAngle, const char *color )
{
   if( fabs( endAngle - startAngle ) >= 360 )
   {
      circleOutline( svg, cx, cy, r, color );
      return;
   }

   fputs( "<path d=\"", svg->file );
   piePath( svg, cx, cy, r, startAngle, endAngle );
   fputc( '"', svg->file );
   strokeAttributes( svg, color );
   fputs( " fill=\"none\"/>\n", svg->file );
}

// Text at integer coordinates with a color.
void SvgText( Svg *svg, int x, int y, const char *text, const char *font, int size, int font_weight, const char *color )
{
   fprintf( svg->file, "<text x=\"%d\" y=\"%d\"", x, y );
   attribute( svg, "font-family", font );
   fprintf( svg->file, " font-size=\"%d\" font-weight=\"%d\"", size, font_weight );
   attribute( svg, "fill", color );
   fputc( '>', svg->file );
   xmlEscape( svg, text );
   fputs( "</text>\n", svg->file );
}

// Text at x, y. style->align is SVG_ALIGN_LEFT, SVG_ALIGN_CENTER, or SVG_ALIGN_RIGHT.
void SvgTextEx( Svg *svg, double x, double y, const char *text, const SvgTextStyle *style )
{
   svgPrintf( svg, "<text x=\"%.3f\" y=\"%.3f\" font-family=\"", x, y );
   xmlEscape( svg, style->font );
   svgPrintf( svg, "\" font-size=\"%.3f\" font-weight=\"%d\"", style->size, style->weight );
   attribute( svg, "fill", style->color );

   if( style->letterSpacing != 0.0 )
      svgPrintf( svg, " letter-spacing=\"%.3fpx\"", style->letterSpacing );

   fprintf( svg->file, " text-anchor=\"%s\">", IIF( style->align == SVG_ALIGN_CENTER, "middle", IIF( style->align == SVG_ALIGN_RIGHT, "end", "start" ) ) );
   xmlEscape( svg, text );
   fputs( "</text>\n", svg->file );
}
