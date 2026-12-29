/* balloon.c: draws an elliptical speech balloon with text in it, using pango and cairo.
 * Taken out of speeb2.c so that bubview.c can use it too.
 * It prints nothing: what happened is returned in a balinfo_t */
#include<stdio.h>
#include<stdlib.h>
#include<math.h>
#include"balloon.h"

#define LWD 2 // line width
#define TAILHALF 0.13 // half the gap in the ellipse where the tail joins, in radians
#define FONTDEF "FS Albert 28" // the size here is the biggest that will be used
#define MINFONTSZ 8 // smallest font size (points) to try when shrinking text to fit
#define FONTSTEP 0.5 // how much smaller each try is, in points

static void lay0(cairo_t *cr, rpla_t *r, const char *thetext, balinfo_t *bi)
{
    /* OK, over to pango, first creat out layout, it's linked to the cairo context context */
    PangoLayout *playout = pango_cairo_create_layout(cr);

    /* select font */
    PangoFontDescription *desc= pango_font_description_from_string(FONTDEF);
    if(desc == NULL) {
        printf("Failed: pango_font_description_from_string() came back NULL\n");
        exit(EXIT_FAILURE);
    }
    pango_layout_set_font_description(playout, desc);

    char *parstr=NULL; // the actual text to show, without the markup.
    PangoAttrList *attlst=NULL;
    if(!pango_parse_markup(thetext, -1, '\0', &attlst, &parstr, NULL, NULL)) {
        bi->badmarkup=1;
        parstr=g_strdup(thetext);
    }

    /* this next one important, the -1 is for free run of text, no wrapping width is appliedi, the NUL termination is all that is needed. */
    pango_layout_set_text(playout, parstr, -1);
    pango_layout_set_attributes(playout, attlst);
    pango_layout_set_line_spacing(playout, 0.9);
    pango_layout_set_alignment(playout, PANGO_ALIGN_CENTER);
    // the width is in pango units. Text wraps to it, and is centred in it.
    pango_layout_set_width(playout, (int)(r->w - r->rm - r->lm)*PANGO_SCALE);

    PangoRectangle inkrect;
    PangoRectangle logirect;
    pango_layout_get_pixel_extents(playout, &inkrect, &logirect);

    // too tall, or a word too long for the width? Then try smaller and smaller fonts.
    float availw = r->w - r->rm - r->lm;
    double fsz = (double)pango_font_description_get_size(desc)/PANGO_SCALE;
    while((logirect.height > r->h || logirect.width > availw) && fsz-FONTSTEP >= MINFONTSZ) {
        fsz -= FONTSTEP;
        pango_font_description_set_size(desc, (int)(fsz*PANGO_SCALE));
        pango_layout_set_font_description(playout, desc); // the layout takes a copy, so set it again
        pango_layout_get_pixel_extents(playout, &inkrect, &logirect);
    }
    bi->fsz=fsz;
    bi->ink=inkrect;
    bi->logi=logirect;
    // vertical space left over. Only negative if even the smallest font was too big.
    float vspa=r->h-(float)logirect.height;
    bi->tootall = vspa <.0;
    bi->toowide = logirect.width > availw;

    // half the leftover space goes above the text, which centres it vertically
    cairo_move_to (cr, r->lm + r->x, r->y + vspa/2. - logirect.y);
    pango_cairo_update_layout(cr, playout); /* if the target surface or transformation properties of the cairo instance have changed, update the pango layout to reflect this */

    pango_cairo_layout_path(cr, playout); // draw the pango layout onto the cairo surface
    g_object_unref(playout);    // free the layout
    g_free(parstr);
    if(attlst)
        pango_attr_list_unref(attlst);
    pango_font_description_free(desc);
}

/* path of the balloon: ellipse through the corners of r, with a tail to the spike at mx,my */
static void balloonpath(cairo_t *cr, rpla_t *r, float mx, float my, int imw, int imh, balinfo_t *bi)
{
    double cx=r->x + r->w/2., cy=r->y + r->h/2.;
    double a=r->w/2.*M_SQRT2, b=r->h/2.*M_SQRT2; // semi axes: sqrt(2) puts the corners on the ellipse
    bi->cx=cx;
    bi->cy=cy;
    bi->ew=2*a;
    bi->eh=2*b;
    bi->offedge = cx-a <0 || cy-b <0 || cx+a >imw || cy+b >imh;

    // spike as seen from the centre, with the ellipse squashed to a circle of radius 1
    double sx=(mx-cx)/a, sy=(my-cy)/b;
    int tail = hypot(sx, sy) > 1.;
    bi->notail = !tail;
    double ang = atan2(sy, sx);

    cairo_new_path(cr);
    cairo_save(cr);
    cairo_translate(cr, cx, cy);
    cairo_scale(cr, a, b);
    if(tail) // all the way round, except for the gap facing the spike
        cairo_arc(cr, 0, 0, 1, ang+TAILHALF, ang-TAILHALF+2*M_PI);
    else
        cairo_arc(cr, 0, 0, 1, 0, 2*M_PI);
    cairo_restore(cr); // before stroking, otherwise the line width gets scaled too
    if(tail)
        cairo_line_to(cr, mx, my);
    cairo_close_path(cr);
}

balinfo_t drawballoon(cairo_t *cr, rpla_t *r, float mx, float my, const char *thetext, int imw, int imh)
{
    balinfo_t bi={0};
    /* the balloon: white, with a black outline */
    balloonpath(cr, r, mx, my, imw, imh, &bi);
    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_fill_preserve(cr);
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_set_line_width(cr, LWD);
    cairo_stroke(cr);

    lay0(cr, r, thetext, &bi);
    cairo_fill(cr);
    return bi;
}
