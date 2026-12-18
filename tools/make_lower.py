# Panneau du dessous (STACK) : même contenu que le panneau étendu de la v1, mis aux dimensions de la façade
# (3600 x 1080 px, 1 px = 1 unité du repère), sans cadre. Repère v1 -> v2 : X = 2,25 x, Y = 33 + 2,25 (y - 946).
import os, numpy as np, cv2
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
W, H = 3600, 1080
rng = np.random.default_rng(11)
yy, xx = np.mgrid[0:H, 0:W].astype(np.float32)
X = lambda x: x * 2.25
Y = lambda y: 33 + (y - 946) * 2.25

def noise(s, amp):
    n = cv2.GaussianBlur(rng.standard_normal((H, W)).astype(np.float32), (0, 0), s)
    return n / (n.std() + 1e-6) * amp
def rr(x0, y0, x1, y1, r, soft=1.0):
    cx = np.clip(xx, x0 + r, x1 - r); cy = np.clip(yy, y0 + r, y1 - r)
    return np.clip(0.5 - (np.hypot(xx - cx, yy - cy) - r) / soft, 0, 1)

img = (33 + noise(1.8, 1.0))[..., None] * np.array([0.97, 0.99, 1.02], np.float32)          # panneau (v1 : 33 + grain)
scr = rr(X(50), Y(990), X(800), Y(1380), 8 * 2.25)
img = img * (1 - scr[..., None]) + ((16 + noise(2.2, 0.8))[..., None] * np.ones(3)) * scr[..., None]
inn = cv2.GaussianBlur(1 - scr, (0, 0), 9)                                                 # ombre intérieure de l'écran
img *= (1 - 0.5 * scr * np.clip(np.roll(np.roll(inn, 4, 0), 4, 1), 0, 1))[..., None]
Image.fromarray(np.clip(img + 0.5, 0, 255).astype(np.uint8)).save(os.path.join(ROOT, 'assets', 'v2', 'lower_bg.jpg'), quality=93)
print('lower_bg.jpg', W, H)
