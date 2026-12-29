/* bubview.c: BUBble VIEWer
 * shows a JPG, you click three points on it, and see the speech balloon straight away.
 * Then save the points and text to a conft file, for speeb2 and the others.
 * Same idea as imclicker.py, but without cv2 */
#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include<math.h>
#include<gtk/gtk.h>
#include<cairo_jpg.h>
#include"balloon.h"

#define NPTS 3
#define MINRECT 20 // smallest width and height allowed for the text rect, in pixels
#define MAXWINW 1200 // starting size of the picture area is never bigger than this
#define MAXWINH 800
#define DEFTEXT "Your text here"

typedef struct /* view_t: everything the callbacks need */
{
    char *jpg; // name of the image
    char *text;
    char *conft; // name of the output file
    cairo_surface_t *img; // the image itself, never drawn on
    cairo_surface_t *comp; // copy of the image, with the balloon drawn on it. NULL if no balloon yet
    int w, h; // size of image
    int px[NPTS], py[NPTS]; // clicked points, in pixels of the image
    int n; // how many have been clicked
    int asked; // s was pressed, but the file exists: a second s will overwrite
    GtkWidget *win, *area, *status;
} view_t;

static const char *ptnames[NPTS]={"the spike (mouth)", "the topleft corner of the text", "the bottomright corner of the text"};

static void say(view_t *v, const char *msg)
{
    gtk_label_set_text(GTK_LABEL(v->status), msg);
}

static void saynext(view_t *v)
{
    char *m=g_strdup_printf("Click %s.   u: undo   Esc: quit", ptnames[v->n]);
    say(v, m);
    g_free(m);
}

/* how the image is placed in the area: scaled down to fit (never up), and centred */
static void placement(view_t *v, int aw, int ah, double *sc, double *ox, double *oy)
{
    *sc=fmin(1., fmin((double)aw/v->w, (double)ah/v->h));
    *ox=(aw - v->w * *sc)/2.;
    *oy=(ah - v->h * *sc)/2.;
}

/* min and abs, so it does not matter which two opposite corners were clicked */
static rpla_t getrect(view_t *v)
{
    rpla_t r={0};
    r.x=MIN(v->px[1], v->px[2]);
    r.y=MIN(v->py[1], v->py[2]);
    r.w=abs(v->px[2]-v->px[1]);
    r.h=abs(v->py[2]-v->py[1]);
    r.lm=r.rm=TXTMARG;
    return r;
}

/* The balloon is drawn on a full size copy of the image, and only that gets scaled for the window.
 * Drawing straight to the window would be simpler, but text can wrap differently when scaled. */
static void makecomp(view_t *v)
{
    v->comp=cairo_surface_create_similar_image(v->img, cairo_image_surface_get_format(v->img), v->w, v->h);
    cairo_t *cr=cairo_create(v->comp);
    cairo_set_source_surface(cr, v->img, 0, 0);
    cairo_paint(cr);
    rpla_t r=getrect(v);
    balinfo_t bi=drawballoon(cr, &r, v->px[0], v->py[0], v->text, v->w, v->h);
    cairo_destroy(cr);

    char *m=g_strdup_printf("Font size %.1f.%s%s%s%s   s: save %s   u: undo   Esc: quit", bi.fsz,
            bi.offedge ? " Balloon goes over the edge!" : "",
            bi.notail ? " Spike is inside the balloon!" : "",
            (bi.tootall || bi.toowide) ? " Text does not fit!" : "",
            bi.badmarkup ? " Bad markup!" : "", v->conft);
    say(v, m);
    g_free(m);
}

static void ondraw(GtkDrawingArea *area, cairo_t *cr, int aw, int ah, gpointer data)
{
    view_t *v=data;
    double sc, ox, oy;
    placement(v, aw, ah, &sc, &ox, &oy);
    cairo_translate(cr, ox, oy);
    cairo_save(cr);
    cairo_scale(cr, sc, sc);
    cairo_set_source_surface(cr, v->comp ? v->comp : v->img, 0, 0);
    cairo_paint(cr);
    cairo_restore(cr);
    if(v->comp)
        return;
    // no balloon yet: mark the points clicked so far
    for(int i=0;i<v->n;++i) {
        cairo_arc(cr, (v->px[i]+.5)*sc, (v->py[i]+.5)*sc, 5, 0, 2*M_PI);
        cairo_set_source_rgb(cr, 1, .2, .2);
        cairo_fill_preserve(cr);
        cairo_set_source_rgb(cr, 1, 1, 1);
        cairo_set_line_width(cr, 1.5);
        cairo_stroke(cr);
    }
}

static void onclick(GtkGestureClick *g, int npress, double x, double y, gpointer data)
{
    view_t *v=data;
    if(v->n == NPTS)
        return; // have them all, u will undo
    double sc, ox, oy;
    placement(v, gtk_widget_get_width(v->area), gtk_widget_get_height(v->area), &sc, &ox, &oy);
    int ix=floor((x-ox)/sc), iy=floor((y-oy)/sc); // back to pixels of the image
    if(ix<0 || iy<0 || ix>=v->w || iy>=v->h)
        return; // outside the image
    if(v->n == NPTS-1 && (abs(ix-v->px[1])<MINRECT || abs(iy-v->py[1])<MINRECT)) {
        say(v, "Too close to the other corner. Click the bottomright corner of the text again.");
        return;
    }
    v->px[v->n]=ix;
    v->py[v->n]=iy;
    v->n++;
    if(v->n == NPTS)
        makecomp(v);
    else
        saynext(v);
    gtk_widget_queue_draw(v->area);
}

static void undo(view_t *v)
{
    if(!v->n)
        return;
    v->n--;
    v->asked=0;
    g_clear_pointer(&v->comp, cairo_surface_destroy);
    saynext(v);
    gtk_widget_queue_draw(v->area);
}

static void save(view_t *v)
{
    if(v->n != NPTS)
        return;
    char *m;
    if(!v->asked && g_file_test(v->conft, G_FILE_TEST_EXISTS)) {
        v->asked=1;
        m=g_strdup_printf("%s already exists. Press s again to overwrite it.", v->conft);
        say(v, m);
        g_free(m);
        return;
    }
    v->asked=0;
    rpla_t r=getrect(v);
    FILE *f=fopen(v->conft, "w");
    int ok = f != NULL;
    if(f) {
        ok = fprintf(f, "%s\n%i\n%i\n%i\n%i\n%i\n%i\n%s\n", v->jpg, v->px[0], v->py[0],
                (int)r.x, (int)r.y, (int)r.w, (int)r.h, v->text) > 0;
        ok = !fclose(f) && ok;
    }
    m=g_strdup_printf(ok ? "Saved to %s.   u: undo   Esc: quit" : "Could not write to %s!", v->conft);
    say(v, m);
    g_free(m);
}

static gboolean onkey(GtkEventControllerKey *k, guint key, guint code, GdkModifierType mod, gpointer data)
{
    view_t *v=data;
    switch(key) {
        case GDK_KEY_Escape: gtk_window_destroy(GTK_WINDOW(v->win)); return TRUE;
        case GDK_KEY_u: undo(v); return TRUE;
        case GDK_KEY_s: save(v); return TRUE;
    }
    return FALSE;
}

static void onactivate(GtkApplication *app, gpointer data)
{
    view_t *v=data;
    v->win=gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(v->win), v->jpg);

    v->area=gtk_drawing_area_new();
    double sc=fmin(1., fmin((double)MAXWINW/v->w, (double)MAXWINH/v->h));
    gtk_window_set_default_size(GTK_WINDOW(v->win), v->w*sc, v->h*sc+40); // 40 is about right for the status line
    gtk_widget_set_hexpand(v->area, TRUE);
    gtk_widget_set_vexpand(v->area, TRUE);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(v->area), ondraw, v, NULL);
    GtkGesture *click=gtk_gesture_click_new(); // left button only, by default
    g_signal_connect(click, "pressed", G_CALLBACK(onclick), v);
    gtk_widget_add_controller(v->area, GTK_EVENT_CONTROLLER(click));

    v->status=gtk_label_new(NULL);
    gtk_label_set_ellipsize(GTK_LABEL(v->status), PANGO_ELLIPSIZE_END);
    gtk_widget_set_margin_top(v->status, 6);
    gtk_widget_set_margin_bottom(v->status, 6);

    GtkWidget *box=gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_box_append(GTK_BOX(box), v->area);
    gtk_box_append(GTK_BOX(box), v->status);
    gtk_window_set_child(GTK_WINDOW(v->win), box);

    GtkEventController *keys=gtk_event_controller_key_new();
    g_signal_connect(keys, "key-pressed", G_CALLBACK(onkey), v);
    gtk_widget_add_controller(v->win, keys);

    saynext(v);
    gtk_window_present(GTK_WINDOW(v->win));
}

int main(int argc, char *argv[])
{
    if(argc!=2 && argc!=3) {
        printf("Usage: %s image.jpg [\"text of the balloon\"]\n", argv[0]);
        printf("Click 3 points: the spike (mouth), then the topleft and bottomright corners of the text.\n");
        printf("Keys: u to undo a click, s to save a conft file, Esc to quit.\n");
        printf("Pango markup in the text is OK, so write & as &amp; and < as &lt;\n");
        exit(EXIT_FAILURE);
    }
    view_t v={0};
    v.jpg=argv[1];
    while(!strncmp(v.jpg, "./", 2)) // the speeb programs look for the first dot in the name
        v.jpg+=2;
    v.text=g_strdup(argc==3 ? argv[2] : DEFTEXT);
    g_strdelimit(v.text, "\n\r", ' '); // it must be one line in the conft file

    v.img=cairo_image_surface_create_from_jpeg(v.jpg);
    if(cairo_surface_status(v.img) != CAIRO_STATUS_SUCCESS) {
        fprintf(stderr, "Error: could not read %s as a JPG\n", v.jpg);
        exit(EXIT_FAILURE);
    }
    v.w=cairo_image_surface_get_width(v.img);
    v.h=cairo_image_surface_get_height(v.img);

    // same name as the image but with .conft, in the current directory
    char *base=g_path_get_basename(v.jpg);
    char *dot=strrchr(base, '.');
    if(dot && dot!=base)
        *dot='\0';
    v.conft=g_strconcat(base, ".conft", NULL);
    g_free(base);

    GtkApplication *app=gtk_application_new(NULL, G_APPLICATION_NON_UNIQUE);
    g_signal_connect(app, "activate", G_CALLBACK(onactivate), &v);
    int ret=g_application_run(G_APPLICATION(app), 0, NULL);

    g_object_unref(app);
    if(v.comp)
        cairo_surface_destroy(v.comp);
    cairo_surface_destroy(v.img);
    g_free(v.text);
    g_free(v.conft);
    return ret;
}
