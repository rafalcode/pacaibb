#!/usr/bin/env python3
# imclicker.py
# actually this is more or less a copy of cc1.py
# but cc1.py is a terrible name! So imclicker.py
# (image clicker) is alot better.
# alt+ mouse left lick to pan
# normal mouse left lick to record a point. Three are needed, in this order:
#   1) the spike (mouth)  2) topleft corner of textrect  3) bottomright corner of textrect
# u to undo the last click.
# ESC to leave this script, note that q will not do. In this sense it behaves like alsamixer


import sys, cv2, numpy as np
from pathlib import Path

argquan=len(sys.argv)
if argquan != 2:
    print("This script requires one argument: a JPEG image filename")
    print("Click 3 points on the image: spike (mouth), topleft and then bottomright of the text rectangle.")
    print("Press u to undo a click, and ESC when done. You will then be asked for the text.")
    print("A complete 8 line file with extension \"conft\" is written, ready for the speeb and instcap programs.")
    sys.exit(2)

# set output text file, and ask now rather than after all the clicking
fout = Path(sys.argv[1]).stem + ".conft"
if Path(fout).exists():
    if input(f"{fout} already exists. Overwrite it? [y/N] ").strip().lower() not in ("y", "yes"):
        print(f"OK, {fout} left as it is.")
        sys.exit(1)

print("AOK. Click the 3 points, u to undo. Press ESC (not Alt-F4) when done")

# somewhat incredibly for me, img is a string and now becomes a variable:
# ignore any EXIF orientation, because the C programs do too, and the coordinates must match theirs.
img = cv2.imread(sys.argv[1], cv2.IMREAD_COLOR | cv2.IMREAD_IGNORE_ORIENTATION)
# we now use the .shape() method to get widht and height of input image
# print(f"Input jpg width={img.shape[0]} height={img.shape[1]}\n")
# imgrot = cv2.rotate(img, cv2.ROTATE_90_CLOCKWISE)
origw = img.shape[1]
rotated = img.shape[0] > img.shape[1]
if rotated:
    img = cv2.rotate(img, cv2.ROTATE_90_COUNTERCLOCKWISE)

# Mouse callback function
click_list = []
PTNAMES = ("spike", "topleft of rect", "bottomright of rect")

def callback(event, x, y, flags, param):
    if event == cv2.EVENT_LBUTTONDOWN and not (flags & cv2.EVENT_FLAG_ALTKEY):
        if len(click_list) == len(PTNAMES):
            print("Already have all 3 points: u to undo the last, ESC to finish")
            return
        # portrait images are shown rotated, so convert back to the coordinates of the actual file
        if rotated: x, y = origw-1-y, x
        print(f"{PTNAMES[len(click_list)]}: {x},{y}")
        click_list.append((x,y))

cv2.namedWindow('img', cv2.WINDOW_NORMAL) # WINDOW_AUTO is the default, but NROMAL is best for my purposes.
cv2.setMouseCallback('img', callback)

# Mainloop - show the image and collect the data
while True:
    cv2.imshow('img', img)    
    # Wait, and allow the user to quit with the 'esc' key
    k = cv2.waitKey(1)
    # If user presses 'esc' break 
    if k == 27: break
    if k == ord('u') and click_list:
        click_list.pop()
        print(f"undone, next click is: {PTNAMES[len(click_list)]}")
cv2.destroyAllWindows()

if len(click_list) != len(PTNAMES):
    print(f"Only {len(click_list)} of the 3 points were clicked, so no file written.")
    sys.exit(1)

(mx, my), (x0, y0), (x1, y1) = click_list
# min and abs, so it does not matter which two opposite corners were clicked
rx, ry, rw, rh = min(x0,x1), min(y0,y1), abs(x1-x0), abs(y1-y0)

text = input("Text for the rectangle, one line (pango markup OK, so write & as &amp; and < as &lt;): ")

# write output text file: bare numbers, because all of speeb0, speeb1 and instcap0 can read those
with open(fout, 'w') as outfile:
    for line in (Path(sys.argv[1]), mx, my, rx, ry, rw, rh, text):
        outfile.write(f"{line}\n")
print(f"Written to {fout}")
