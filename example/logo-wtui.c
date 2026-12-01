/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev-SVG
 * File......: logo-wtui.c
 *
 */

#include "xdev-svg.h"

#define LOGO_BG        "#0a0e17"
#define LOGO_FRAME     "#0d1117"
#define LOGO_BORDER    "#2a3441"
#define LOGO_INNER     "#1f2937"
#define LOGO_AMBER     "#ffb347"
#define LOGO_CYAN      "#7ee7ff"
#define LOGO_WHITE     "#e6e6e7"
#define LOGO_GRAY      "#7d8590"
#define LOGO_LINE      "#2a3441"

#define LOGO_FONT "'Courier New','Lucida Console','Consolas',monospace"

int main( void )
{
   const int width = 700;
   const int height = 400;
   const int inset = 10;
   Svg *svg = SvgInit( "logo-wtui.svg", width, height, 0 );

   if( !svg )
      return 1;

   SvgFilledRect( svg, 0, 0, width, height, LOGO_BG, 20 );

   SvgPen( svg, 1, LOGO_BORDER, F );
   SvgRect( svg, inset, inset, width - 2 * inset, height - 2 * inset, 14, LOGO_BORDER );

   SvgFilledRect( svg, 450, 100, 200, 200, LOGO_FRAME, 28 );

   SvgPen( svg, 3, LOGO_AMBER, F );
   SvgRect( svg, 450, 100, 200, 200, 28, LOGO_AMBER );

   SvgPen( svg, 1, LOGO_INNER, F );
   SvgRect( svg, 464, 114, 172, 172, 18, LOGO_INNER );

   const SvgTextStyle braceStyle = {
      .font   = LOGO_FONT,
      .size   = 100,
      .weight = 700,
      .color  = LOGO_CYAN,
      .align  = SVG_ALIGN_CENTER
   };

   const SvgTextStyle iconLetterStyle = {
      .font   = LOGO_FONT,
      .size   = 160,
      .weight = 900,
      .color  = LOGO_AMBER,
      .align  = SVG_ALIGN_CENTER
   };

   SvgTextEx( svg, 478, 228, "{", &braceStyle );
   SvgTextEx( svg, 550, 252, "C", &iconLetterStyle );
   SvgTextEx( svg, 622, 228, "}", &braceStyle );

   const SvgTextStyle headingStyle = {
      .font   = LOGO_FONT,
      .size   = 20,
      .weight = 400,
      .color  = LOGO_GRAY,
      .align  = SVG_ALIGN_CENTER,
      .letterSpacing = 3
   };

   /* Texts are centered on the arrow, which runs from x = 50 to x = 436. */
   const double arrowCenter = 243;

   SvgTextEx( svg, arrowCenter, 100, "PROGRAMMING IN", &headingStyle );

   const SvgTextStyle xbaseStyle = {
      .font   = LOGO_FONT,
      .size   = 60,
      .weight = 700,
      .color  = LOGO_WHITE,
      .align  = SVG_ALIGN_CENTER,
      .letterSpacing = 5
   };

   SvgTextEx( svg, arrowCenter, 175, "xBase", &xbaseStyle );

   SvgPen( svg, 1, LOGO_LINE, F );
   SvgLine( svg, 50, 200, 424, 200, LOGO_LINE );

   double arrowHead[ 3 ][ 2 ] = { { 436, 200 }, { 422, 193 }, { 422, 207 } };

   SvgFilledPolygon( svg, arrowHead, 3, LOGO_LINE, 0 );

   const SvgTextStyle captionStyle = {
      .font   = LOGO_FONT,
      .size   = 17,
      .weight = 400,
      .color  = LOGO_GRAY,
      .align  = SVG_ALIGN_LEFT,
      .letterSpacing = 2
   };

   const SvgTextStyle captionLanguageStyle = {
      .font   = LOGO_FONT,
      .size   = 17,
      .weight = 400,
      .color  = LOGO_AMBER,
      .align  = SVG_ALIGN_LEFT,
      .letterSpacing = 2
   };

   /* "using C" is drawn in two colors, so it is centered by hand: a monospace character is 0.6 of the font size wide. */
   const double captionAdvance = 17 * 0.6 + 2;
   const double captionLeft = arrowCenter - 7 * captionAdvance / 2;

   SvgTextEx( svg, captionLeft, 240, "using ", &captionStyle );
   SvgTextEx( svg, captionLeft + 6 * captionAdvance, 240, "C", &captionLanguageStyle );

   SvgClose( svg );

   return 0;
}
