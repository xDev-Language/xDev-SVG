/*
 * Copyright (c) 2024-2026 xDev-Language
 *
 * Library...: xDev-SVG
 * File......: logo-c.c
 *
 */

#include "xdev-svg.h"

#define LOGO_BG         "#530972"
#define LOGO_BORDER     "#FAF2FE"
#define LOGO_FACE       "#5C6BBF"
#define LOGO_SHADE      "#283492"
#define LOGO_SIDE       "#3848AA"
#define LOGO_WHITE      "#FFFFFF"

int main( void )
{
   int x, y, x1, y1, x2, y2;
   double a;
   int i, r = 200;

   Svg *svg = SvgInit( "logo-c.svg", 830, 450, 0 );

   SvgSetBackground( svg, LOGO_BG );

   x = 415;
   y = 225;

   a = 2 * PI / 6;

   SvgHexagon( svg, x, y, r + 10, 6, 0, LOGO_BORDER );
   SvgFilledHexagon( svg, x, y, r, 0, LOGO_FACE );

   for( i = 0; i < 2; i++ )
   {
      x1 = x + r * cos( a * i + PI / 6 );
      y1 = y + r * sin( a * i + PI / 6 );
      x2 = x + r * cos( a * ( i + 1 ) + PI / 6 );
      y2 = y + r * sin( a * ( i + 1 ) + PI / 6 );
      SvgFilledTriangle( svg, x, y, x1, y1, x2, y2, LOGO_SHADE );
   }

   SvgCircle( svg, x, y, 100, 66, LOGO_WHITE );

   x1 = x + r * cos( a * 5 + PI / 6 );
   y1 = y + r * sin( a * 5 + PI / 6 );
   x2 = x + r * cos( a * ( 5 + 1 ) + PI / 6 );
   y2 = y + r * sin( a * ( 5 + 1 ) + PI / 6 );
   SvgFilledTriangle( svg, x, y, x1, y1, x2, y2, LOGO_SIDE );

   SvgClose( svg );

   return 0;
}
