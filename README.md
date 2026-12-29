# pacaibb
stands for Pango-Cairo Building Blocks

Beware pango, it can be a bit tricky and v. hard to debug. Especially pango_layout which is
are high level convenience functions. Particularly its unit, pango_units, which are PANGO_SCALE=1024
times bigger normal pixel units. So if you use pixel units without multiplying by PANGO_SCALE
you'' notice no effect. I particularly foiund thi swith set_indent, which I recknoned was not working!
It was, the value just needed multiplication by PANGO_SCALE!

terminology:
- ellipsization this is where a string is cut short and then a "..." (ellipsis) is added.

## two meanings of "blocks" ...
though a block is a block of text, this repo primarily refers to the coding
building blocks to se tup pango cairo bloks of text

## came from?
pacairodems, used for AusEPT in March 2021.

# trying to understand pango layout
.. from the height perspective. Quite tricky,, it's not clear
from the docs:
https://docs.gtk.org/Pango/class.Layout.html
so actually I found out, it's all the cairo context: cr.
This line
cairo_move_to (cr, fiddle_lmar+r.x+hspa/2., r.y+vspa/2.);
was causing the vertical centering. when I did this
cairo_move_to (cr, fiddle_lmar+r.x+hspa/2., ystartpos);
and actually ystartpos can be 0 and it's fine.

however there still problems with the right side

# JPEG reduce programs
One or two things to  remember about these. 
- JPEG requires an extra library as cairo is not good with JPGs
- Whether lansdcape or potrait you need only reduce on one dimension. I.e for landscape that's width. What the height will be will depend on the height of the input image
and not what you can set. This is an easy one to miss so watch it.



# jpred0.c
This is part of the image reduction programs (imred0.c) but it uses rahra's cairo_jpg repository
to allow cairo to read in a jpg into a cairo surface. Note I compiled this as a shared
library and put it into /usr/local

In terms of output, png is a good idea as it's failry efficient. PDF is not so good
it seems to take all the jpg even if you only deal with a part of it.

# imclicker.py: making a conft file by clicking on an image
We want to purposefully click an image and get the pixel coordinates of the location recorded onto a file.
There are very many image viewers and maybe one or two do this, but a python script will also do it,
using cv2's imshow(). It needs OpenCV for python (cv2) and numpy.

    ./imclicker.py throw.jpg

- Left click three points, in this order: the spike (mouth), the topleft corner of the text rectangle, and its bottomright corner.
- Press u to undo the last click.
- With big images, you can pan around with the mouse by holding down ALT and left clicking. These clicks are not recorded.
- Press ESC when done (q will not do). With fewer than three points, no file is written.
- Then type the text in the terminal, on one line. Pango markup is OK, so write & as `&amp;` and < as `&lt;`.

The output is named after the image, so throw.jpg gives throw.conft, in the current directory.
If that file already exists, you are asked first whether to overwrite it.

Portrait images are shown rotated, but the coordinates recorded are those of the actual file.

# bubview: the same, but showing the balloon
A small image viewer in C with GTK 4, so no cv2. Click the same three points, and the elliptical balloon appears
on the image straight away, exactly as speeb2 will draw it.

    ./bubview throw.jpg "To <b>hell</b> with you!"

- u undoes the last click, s saves the conft file, and Esc quits.
- If the conft file already exists, you have to press s twice to overwrite it.
- The image is scaled down to fit the window. There is no zoom or pan yet.

The drawing code is in balloon.c, which speeb2 uses too.

## the conft file
It has 8 lines, and the order matters:

1. name of the JPG file
2. xcoord of the spike
3. ycoord of the spike
4. xcoord of the topleft corner of the rectangle
5. ycoord of the topleft corner of the rectangle
6. width of the rectangle
7. height of the rectangle
8. the text

Lines 2 to 7 can be bare numbers, which is what imclicker.py writes, or label=number, as in throw.conftx.
speeb0, speeb1, speeb2 and instcap0 all read both.

# speeb*, the speech bubble programs
now the nature of the speech bubble needs some clarification. Should it be white background? And so 
block out part of the photograph. It certainly does block out, but that is actualy the traditional speech bubble.

speeb0 and speeb1 draw a rectangular balloon, speeb2 an elliptical one. All use the same conft file.
In speeb2 the rectangle is the text area, and the ellipse goes through its four corners. So the balloon is
about 1.41 times the width and height of the rectangle, and you need to leave room for that around it.
speeb2 uses the largest font size that lets the text fit in the rectangle, but never less than 8 points.

# a.png
This is two paragraphs from Walter Pater on a 1000x1000 png with dark pink text on black background which was quite attractive. I was mystified how it was generated.
And it took me a while to find out, despite the fact that I had done it 10 days before. the answer is, it's mycarisimp.co

# son*.c series
I wante dot focus on building blocks so these had some idea of importing sonnets. In the end, chagex01.c took over

# chagex?.c series
GOt from chatgpt (therefore CHAG and EX for example). chagex2.c does the feathered outline on text
so you have black text on dark backgrounds.
