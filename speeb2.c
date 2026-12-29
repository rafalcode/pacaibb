/* speeb2.c SPEEch Bubble 2: elliptical balloon, taken from speeb1.c
 * takes a JPG and puts a speech bubble in it
 * according to points you define in a text file.
 * The rectangle in that file is the text area: the ellipse goes around it,
 * through its four corners, so it sticks out beyond the rectangle.
 * The drawing itself is in balloon.c */
#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<cairo_jpg.h>
#include"balloon.h"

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
#define THROWAWAYMEMSZ 128
#define CONFLINES 8 // number of lines needed in the conft file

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
    // same on both sides, so the text is centred in the ellipse
    r0->lm = TXTMARG;
    r0->rm = TXTMARG;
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

void prtinfo(balinfo_t *bi)
{
    printf("ellipse centre=(%4.2f,%4.2f) extent=(%4.2f,%4.2f)\n", bi->cx, bi->cy, bi->ew, bi->eh);
    if(bi->offedge)
        printf("Warning: balloon goes over the edge of the image. Move the rect or make it smaller.\n");
    if(bi->notail)
        printf("Spike is inside the balloon, so no tail drawn.\n");
    if(bi->badmarkup)
        printf("Warning: could not understand the markup, so the text is shown as is.\n");
    printf("font size used=%2.1f\n", bi->fsz);
#ifdef DBG
    printf("inkrect(pixels) x:%i/y:%i/w:%i/h:%i\n", bi->ink.x, bi->ink.y, bi->ink.width, bi->ink.height);
    printf("logirect(pixels) x:%i/y:%i/w:%i/h:%i\n", bi->logi.x, bi->logi.y, bi->logi.width, bi->logi.height);
#endif
    if(bi->tootall)
        printf("Warning: text does not fit vertically, even at the smallest font size.\n");
    if(bi->toowide)
        printf("Warning: text does not fit horizontally, even at the smallest font size: a word is too long.\n");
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

   balinfo_t bi=drawballoon(cr, r0, mx, my, la->l[7], w, h);
   prtinfo(&bi);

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
