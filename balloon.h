/* balloon.h: the elliptical speech balloon, shared by speeb2.c and bubview.c */
#ifndef BALLOON_H
#define BALLOON_H
#include<pango/pangocairo.h>

#define TXTMARG 5 // left and right text margin inside the rect

typedef struct /* rpla_t: rectanglemetn placement type xy and top left pos, w and h width and height. */
{
    float x,y;
    float w,h;
    float lm, rm; // left marg and right margin .. for the text!
} rpla_t;

typedef struct /* balinfo_t: how the drawing went, so the caller can report it */
{
    double cx, cy; // centre of ellipse
    double ew, eh; // full width and height of ellipse
    double fsz; // font size that was used, in points
    PangoRectangle ink, logi; // extents of the text
    int offedge; // balloon goes over the edge of the image
    int notail; // spike is inside the balloon
    int tootall, toowide; // text does not fit, even at the smallest font
    int badmarkup; // pango could not parse the markup, so text was shown as is
} balinfo_t;

/* draw balloon and text, going around the text area r, tail to mx,my. imw and imh are the image size */
balinfo_t drawballoon(cairo_t *cr, rpla_t *r, float mx, float my, const char *thetext, int imw, int imh);
#endif
