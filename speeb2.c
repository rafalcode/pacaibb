/* speeb2.c SPEEch Bubble 2: elliptical balloon, taken from speeb1.c
 * takes a JPG and puts a speech bubble in it
 * according to points you define in a text file.
 * The rectangle in that file is the text area: the ellipse goes around it,
 * through its four corners, so it sticks out beyond the rectangle. */
#include<stdio.h>
#include<math.h>
#include<pango/pangocairo.h>
#include<cairo_jpg.h>

#define DBG
#define GBUF 4
#define CONDREALLOC(x, b, c, a, t, a2, t2); \
    if((x)>=((b)-1)) { \
        (b) += (c); \
        (a)=realloc((a), (b)*sizeof(t)); \
        (a2)=realloc((a2), (b)*sizeof(t2)); \
        for(i=((b)-(c));i<(b);++i) { \
            ((a)[i]) = NULL; \
            ((a2)[i]) = 0; \
        } \
    }

#define IMW 800
#define IMH 600
#define LWD 2 // line width
#define TAILHALF 0.13 // half the gap in the ellipse where the tail joins, in radians
#define FONTDEF "FS Albert 28" // the size here is the biggest that will be used
#define MINFONTSZ 8 // smallest font size (points) to try when shrinking text to fit
#define FONTSTEP 0.5 // how much smaller each try is, in points
#define THROWAWAYMEMSZ 128
#define CONFLINES 8 // number of lines needed in the conft file

typedef struct /* rpla_t: rectanglemetn placement type xy and top left pos, w and h width and height. */
{
    float x,y;
    float w,h;
    float lm, rm; // left marg and right margin .. for the text!
} rpla_t;

typedef struct /* larr_t line array struct */
{
    char **l;
    size_t *lz;
    int lbf;
    int asz;
} larr_t;

void prtcoords(rpla_t *r, float *mx, float *my)
{
    printf("Starting point of spike=(%4.4f,%4.4f)\n", *mx, *my);
    printf("xcoord of text margin=(%4.4f,%4.4f)\n", r->lm, r->rm);
    printf("topleft point of rect=(%4.4f,%4.4f)\n", r->x, r->y);
    printf("Extent of rect=(%4.4f,%4.4f)\n", r->w, r->h);
}

char *valpart(char *line) // value part of a conft line: accepts both "label=value" and a bare "value"
{
    char *eq=strchr(line, '=');
    return eq ? eq+1 : line;
}

void popcoords(rpla_t *r0, float *mx, float *my, larr_t *la) // populate the coords
{
    *mx = atof(valpart(la->l[1]));
    *my = atof(valpart(la->l[2]));
    r0->x=atoi(valpart(la->l[3]));
    r0->y=atoi(valpart(la->l[4]));
    r0->w=atoi(valpart(la->l[5]));
    r0->h=atoi(valpart(la->l[6]));
    // hard code these tow for now.
    r0->lm = 5; // same on both sides, so the text is centred in the ellipse
    r0->rm = 5;
    prtcoords(r0, mx, my);
}

char *genofn(char *ifn)
{
    char *outname=calloc(THROWAWAYMEMSZ, sizeof(char));
    char *dot=strchr(ifn, '.');
    sprintf(outname, "%.*s_speeb.png", (int)(dot-ifn), ifn);
    return outname;
}

larr_t *slurplines(char *fn)
{
    FILE *stream;
    // char *line = NULL;
    size_t len = 0;
    int i;

    stream = fopen(fn, "r");
    if (stream == NULL) {
        perror("fopen");
        exit(EXIT_FAILURE);
    }

    larr_t *la=malloc(sizeof(larr_t));
    la->lbf=GBUF;
    la->asz=0;
    la->l=malloc(la->lbf*sizeof(char*)); // does need this, yes, though later it won't be free'd
    la->lz=malloc(la->lbf*sizeof(size_t)); // does need this, yes, though later it won't be free'd
    for(i=0;i<la->lbf;++i) {
        la->lz[i]=0;
        la->l[i]=NULL;
    }

    while ((la->lz[la->asz] = getline(la->l+la->asz, &len, stream)) != -1) {
        // nread is number of returned characters
        CONDREALLOC(la->asz, la->lbf, GBUF, la->l, char*, la->lz, size_t);
        // printf("Retrieved line of length (returned val method): %zu\n", nread);
        // printf("Retrieved line of length (strlen method): %zu\n", strlen(line));
        // fwrite(line, nread, 1, stdout);
        if(la->l[la->asz][la->lz[la->asz]-1]=='\n') // check the newline
            la->l[la->asz][la->lz[la->asz]-1]='\0'; // smash the newline, of course you could save a byte and reallocate, etc. etc.
        la->asz++;
    }

    /* now to see if normalise works */
    for(i=la->asz;i<la->lbf;++i)
        free(la->l[i]);
    la->l=realloc(la->l, la->asz*sizeof(char*)); // normalize
    la->lz=realloc(la->lz, la->asz*sizeof(size_t)); // normalize

    /* Ok that's it */
    fclose(stream);
    return la;
}

void lay0(cairo_t *cr, rpla_t *r, char *thetext)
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

    size_t tsz = strlen(thetext);
    char *parstr=calloc(tsz, sizeof(char)); // the actual text to show.

    PangoAttrList *attlst;
    pango_parse_markup(thetext, -1, '\0', &attlst, &parstr, NULL, NULL);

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
    printf("font size used=%2.1f\n", fsz);
#ifdef DBG
    printf("inkrect(pixels) x:%i/y:%i/w:%i/h:%i\n", inkrect.x, inkrect.y, inkrect.width, inkrect.height);
    printf("logirect(pixels) x:%i/y:%i/w:%i/h:%i\n", logirect.x, logirect.y, logirect.width, logirect.height);
#endif
    // vertical space left over. Only negative if even the smallest font was too big.
    float vspa=r->h-(float)logirect.height;
    if(vspa <.0)
        printf("Warning: text does not fit vertically, even at the smallest font size.\n");
    if(logirect.width > availw)
        printf("Warning: text does not fit horizontally, even at the smallest font size: a word is too long.\n");

    // half the leftover space goes above the text, which centres it vertically
    cairo_move_to (cr, r->lm + r->x, r->y + vspa/2. - logirect.y);
	pango_cairo_update_layout(cr, playout); /* if the target surface or transformation properties of the cairo instance have changed, update the pango layout to reflect this */

	pango_cairo_layout_path(cr, playout); // draw the pango layout onto the cairo surface
	g_object_unref(playout);	// free the layout
    free(parstr);
	pango_font_description_free(desc);
}

/* path of the balloon: ellipse through the corners of r, with a tail to the spike at mx,my */
void balloonpath(cairo_t *cr, rpla_t *r, float mx, float my, int imw, int imh)
{
    double cx=r->x + r->w/2., cy=r->y + r->h/2.;
    double a=r->w/2.*M_SQRT2, b=r->h/2.*M_SQRT2; // semi axes: sqrt(2) puts the corners on the ellipse
    printf("ellipse centre=(%4.2f,%4.2f) extent=(%4.2f,%4.2f)\n", cx, cy, 2*a, 2*b);
    if(cx-a <0 || cy-b <0 || cx+a >imw || cy+b >imh)
        printf("Warning: balloon goes over the edge of the image. Move the rect or make it smaller.\n");

    // spike as seen from the centre, with the ellipse squashed to a circle of radius 1
    double sx=(mx-cx)/a, sy=(my-cy)/b;
    int tail = hypot(sx, sy) > 1.;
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
    else
        printf("Spike is inside the balloon, so no tail drawn.\n");
    cairo_close_path(cr);
}

int main(int argc, char* argv[])
{
    if(argc!=2) {
        printf("Please give 1 argument: a configuration file with 8 lines as follows:\n");
        printf("(lines 2-7 can be a bare number, or label=number)\n");
        printf("1) name of JPG file on which textrect will go\n");
        printf("2) xcoord of originating mouth (spike)\n");
        printf("3) ycoord of originating mouth (spike)\n");
        printf("4) xcoord of topleft edge textrect\n");
        printf("5) ycoord of topleft edge textrect\n");
        printf("6) width of textrect\n");
        printf("7) height of textrect\n");
        printf("8) Text which you want to appear\n");
        exit(EXIT_FAILURE);
    }
    int i;

    // read in conf .. decides everything
    larr_t *la=slurplines(argv[1]);
    if(la->asz < CONFLINES) {
        fprintf(stderr, "Error: %s has only %i line(s), but %i are needed. Run without arguments to see what they are.\n", argv[1], la->asz, CONFLINES);
        exit(EXIT_FAILURE);
    }

    cairo_surface_t *surf0 = cairo_image_surface_create_from_jpeg(la->l[0]);
    int w = cairo_image_surface_get_width (surf0);
    int h = cairo_image_surface_get_height (surf0);
    printf("Input JPG - w=%i,h=%i\n", w, h); 
    cairo_t *cr = cairo_create(surf0);	// tell the cairo instance 'cr' to output to 'surface'

    /* here is our text rect */
    rpla_t *r0 = malloc(sizeof(rpla_t));
    float mx, my;
    popcoords(r0, &mx, &my, la);

   /* the balloon: white, with a black outline */
   balloonpath(cr, r0, mx, my, w, h);
   cairo_set_source_rgb(cr, 1, 1, 1);
   cairo_fill_preserve(cr);
   cairo_set_source_rgb(cr, 0, 0, 0);
   cairo_set_line_width(cr, LWD);
   cairo_stroke(cr);

   /* Rect 0: txt */
   cairo_set_source_rgb(cr, 0, 0, 0);
   lay0(cr, r0, la->l[7]);
   cairo_fill(cr);

   cairo_destroy(cr);	// free the cairo instance
   char *outn=genofn(la->l[0]);
   printf("Output png saved to %s\n", outn); 
   cairo_surface_write_to_png(surf0, outn);

    cairo_surface_destroy(surf0);	// free the surface

    /* and now to free line array */
    for(i=0;i<la->asz;++i)
        free(la->l[i]);
    free(la->l);
    free(la->lz);
    free(la);
    free(r0);
    free(outn);

    return 0;
}
