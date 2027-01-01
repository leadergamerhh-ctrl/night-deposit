"""The pin board over the planning table (phase 4, step 3, point 8): oak frame, cork, two chains to the roof. 1.6 x 1.0 m. Metres; the front looks to -y, 0 is the middle of its front face.
What hangs on it is a picture the game paints: Game/NRScreenBoard.h, on a plane 2 mm before the cork (Game/NRScreen.cpp)."""
from kit import buildings as B
from kit import props as P
from nr_mesh import MATS
MATS.setdefault("TwnCork", (None, (.36, .20, .095), .9, 0, 0))


def board():
    m = P.PM("SM_Pin_Board"); m.box(-.80, .80, .004, .022, -.50, .50, "TwnCork"); m.box(-.80, .80, .022, .034, -.50, .50, "BldWalnut")
    for a, b, c, d in ((-.835, .835, .50, .545), (-.835, .835, -.545, -.50), (-.835, -.80, -.50, .50), (.80, .835, -.50, .50)): P.cb(m, a, b, -.016, .040, c, d, "BldOak", .005)
    P.cb(m, -.80, .80, -.070, .010, -.562, -.545, "BldOak", .003)             # a shelf for pins and the thread
    for s in (-1, 1):
        m.box(s * .62 - .02, s * .62 + .02, .034, .042, -.54, .54, "Iron"); P.pipe(m, [(s * .62, .020, .545), (s * .62, .020, 2.76)], .005, "Iron", 6); P.ball(m, (s * .62, .020, .552), .013, "Brass", 10, 6)
    B.turn(m, [(.026, 0), (.028, .004), (.028, .030), (.024, .034), (0, .034)], "PaintRed", (.70, -.032, -.545), 16); P.pipe(m, [(.700, -.060, -.52), (.64, -.064, -.543), (.55, -.05, -.5435)], .0016, "PaintRed", 5)   # a reel of red thread
    return m


def models(): return [board()]
