#!/usr/bin/env python3
"""
pave_automatic_control.py -- Python frame source that replaces the CARLA simulator.

The tutorial's carla_agent.py does:

    import pave_automatic_control as carlaAgent
    self.paveCarla = carlaAgent.PaveCarla(args)                       # constructor
    self.mySignals.videoFrame = self.paveCarla.game_step(             # every sim step
        self.args, vsiCommonPythonApi.getSimulationTimeInNs(), 0, 1, 2)

This module keeps that exact interface, so carla_agent.py, the JPEG encoder and
the dashboard work unchanged. Instead of asking a CARLA server for a camera
image, it produces the image itself.

Frame contract (must match the digital twin):
    signal      videoFrame : uint8_t[460800]
    resolution  480 x 240  (IMG_WIDTH / IMG_HEIGHT in jpegEncoder.h)
    format      4 bytes per pixel, BGRA by default (CARLA's camera format)
    480 * 240 * 4 = 460800 bytes

Frame sources (--source):
    synthetic   an animated road scene drawn with numpy (default, no files needed)
    images      a folder of .png/.jpg/.bmp files, played in name order (needs Pillow or OpenCV)
    video       a video file (needs OpenCV)

Written for Python 3.6+ (the ubuntu-bionic image ships Python 3.6). Requires numpy.

Run it on its own to check it before handing over:
    python3 pave_automatic_control.py --preview-dir preview --frames 10
"""

import argparse
import os
import sys
import time

try:
    import numpy as np
except ImportError:  # pragma: no cover - reported clearly instead of a bare traceback
    sys.stderr.write("pave_automatic_control: numpy is required (pip3 install numpy)\n")
    raise

# ---------------------------------------------------------------------------
# Contract with the rest of the digital twin. Change these only together with
# vsiBuildCommands (videoFrame size) and jpegEncoder.h (IMG_WIDTH/IMG_HEIGHT).
# ---------------------------------------------------------------------------
FRAME_WIDTH = 480
FRAME_HEIGHT = 240
BYTES_PER_PIXEL = 4
FRAME_BYTES = FRAME_WIDTH * FRAME_HEIGHT * BYTES_PER_PIXEL  # 460800

IMAGE_EXTENSIONS = (".png", ".jpg", ".jpeg", ".bmp", ".ppm")


def _log(msg):
    sys.stdout.write("[frame-source] " + msg + "\n")
    sys.stdout.flush()


# ---------------------------------------------------------------------------
# Argument parsing helpers (for the "Main method" custom code region in carla_agent.py)
# ---------------------------------------------------------------------------
def add_arguments(parser):
    """Add every option this module understands to an argparse parser.

    CARLA-only options (--host, --port, --filter, ...) are accepted and ignored,
    so existing launch commands such as `make sim CARLA_SERVER_HOST=...` still work.
    """
    g = parser.add_argument_group("frame source (CARLA replacement)")
    g.add_argument("--res", default="%dx%d" % (FRAME_WIDTH, FRAME_HEIGHT),
                   help="frame resolution WIDTHxHEIGHT (must give %d bytes)" % FRAME_BYTES)
    g.add_argument("--source", default=os.environ.get("FRAME_SOURCE", "synthetic"),
                   choices=["synthetic", "images", "video"],
                   help="where frames come from (default: synthetic)")
    g.add_argument("--source-path", default=os.environ.get("FRAME_SOURCE_PATH", ""),
                   help="folder (for --source images) or file (for --source video)")
    g.add_argument("--fps", type=float, default=float(os.environ.get("FRAME_FPS", "20")),
                   help="frames per second of simulated time (default 20)")
    g.add_argument("--pixel-format", default="bgra", choices=["bgra", "rgba"],
                   help="byte order of each pixel (default bgra, same as CARLA)")
    g.add_argument("--frame-output", default="list", choices=["list", "bytes", "numpy"],
                   help="Python type returned by game_step (default list)")

    # Accepted for compatibility with the CARLA tutorial; not used.
    c = parser.add_argument_group("ignored CARLA options")
    c.add_argument("--host", default="127.0.0.1")
    c.add_argument("-p", "--port", type=int, default=2000)
    c.add_argument("--filter", default="vehicle.*")
    c.add_argument("--behavior", default="normal")
    c.add_argument("--agent", default="Behavior")
    c.add_argument("--seed", type=int, default=None)
    return parser


def apply_res(args):
    """Same line the tutorial adds after parse_args()."""
    args.width, args.height = [int(x) for x in args.res.split("x")]
    return args


def _opt(args, name, default):
    """Read an option even if the parser in carla_agent.py didn't define it."""
    value = getattr(args, name, None) if args is not None else None
    return default if value in (None, "") else value


# ---------------------------------------------------------------------------
# Frame generators. Each returns an (H, W, 3) uint8 RGB array for a frame index.
# ---------------------------------------------------------------------------
class SyntheticScene(object):
    """Animated driving scene: sky, grass, perspective road, moving lane dashes,
    a car that weaves left and right, and a progress bar showing the frame count.
    Everything is computed from the frame index, so the output is deterministic."""

    def __init__(self, width, height):
        self.w, self.h = width, height
        self.horizon = int(height * 0.42)
        ys, xs = np.mgrid[0:height, 0:width]
        self.xs = xs.astype(np.float32)
        self.ys = ys.astype(np.float32)

        img = np.zeros((height, width, 3), np.uint8)
        # Sky gradient (light at the horizon, darker at the top)
        t = (self.ys[:self.horizon, :] / max(self.horizon, 1))[..., None]
        img[:self.horizon] = (np.array([70, 120, 200]) * (1 - t)
                              + np.array([170, 205, 240]) * t).astype(np.uint8)
        # Grass
        img[self.horizon:] = (60, 140, 60)

        # Road trapezoid: depth goes 0 at the horizon -> 1 at the bottom
        self.depth = np.clip((self.ys - self.horizon) / float(height - self.horizon), 0, 1)
        self.half_road = 6 + self.depth * width * 0.45
        self.dx = np.abs(self.xs - width / 2.0)
        below = self.ys >= self.horizon
        road = below & (self.dx < self.half_road)
        img[road] = (90, 90, 95)
        edge = below & (np.abs(self.dx - self.half_road * 0.92) < 1 + self.depth * 3)
        img[edge] = (235, 235, 235)
        self.background = img
        self.centre_band = below & (self.dx < 1 + self.depth * 5)
        # Perspective "distance" used to scroll the dashes
        self.z = 1.0 / (self.depth + 0.05)

    def frame(self, index):
        img = self.background.copy()

        # Centre lane dashes, scrolling toward the viewer
        phase = (self.z * 0.9 - index * 0.25) % 1.0
        img[self.centre_band & (phase < 0.5)] = (250, 210, 40)

        # Car: weaves across the lane, drawn as a body plus a darker cabin
        cx = int(self.w / 2 + np.sin(index * 0.08) * self.w * 0.12)
        cy = int(self.h * 0.80)
        bw, bh = int(self.w * 0.12), int(self.h * 0.12)
        x0, x1 = max(cx - bw // 2, 0), min(cx + bw // 2, self.w)
        y0, y1 = max(cy - bh // 2, 0), min(cy + bh // 2, self.h)
        img[y0:y1, x0:x1] = (200, 30, 30)
        img[y0:y0 + bh // 2, x0 + bw // 6:x1 - bw // 6] = (60, 60, 80)

        # Progress bar at the top: shows the frame counter visually
        bar = int((index % 100) / 100.0 * self.w)
        img[0:4, :bar] = (255, 255, 255)
        return img


class ImageFolderSource(object):
    """Plays a folder of images in name order, looping at the end."""

    def __init__(self, path, width, height):
        if not path or not os.path.isdir(path):
            raise ValueError("--source images needs --source-path <folder>, got %r" % path)
        self.files = sorted(os.path.join(path, f) for f in os.listdir(path)
                            if f.lower().endswith(IMAGE_EXTENSIONS))
        if not self.files:
            raise ValueError("no images (%s) in %s" % (", ".join(IMAGE_EXTENSIONS), path))
        self.w, self.h = width, height
        self._cache_index, self._cache_frame = None, None
        _log("images: %d files from %s" % (len(self.files), path))

    def frame(self, index):
        i = index % len(self.files)
        if i != self._cache_index:
            self._cache_frame = _load_image_rgb(self.files[i], self.w, self.h)
            self._cache_index = i
        return self._cache_frame


class VideoSource(object):
    """Reads a video file with OpenCV, looping at the end."""

    def __init__(self, path, width, height):
        try:
            import cv2
        except ImportError:
            raise ValueError("--source video needs OpenCV (pip3 install opencv-python)")
        if not path or not os.path.isfile(path):
            raise ValueError("--source video needs --source-path <file>, got %r" % path)
        self.cv2, self.path, self.w, self.h = cv2, path, width, height
        self.cap = cv2.VideoCapture(path)
        if not self.cap.isOpened():
            raise ValueError("OpenCV cannot open video %s" % path)
        self.position = -1
        self.current = None
        _log("video: %s" % path)

    def _read(self):
        ok, bgr = self.cap.read()
        if not ok:  # end of file: loop
            self.cap.release()
            self.cap = self.cv2.VideoCapture(self.path)
            ok, bgr = self.cap.read()
            if not ok:
                raise ValueError("video %s has no readable frames" % self.path)
        bgr = self.cv2.resize(bgr, (self.w, self.h), interpolation=self.cv2.INTER_AREA)
        return bgr[:, :, ::-1].copy()  # BGR -> RGB

    def frame(self, index):
        # Simulation time only moves forward; read until we reach the wanted frame.
        while self.position < index:
            self.current = self._read()
            self.position += 1
        return self.current


def _load_image_rgb(path, width, height):
    try:
        from PIL import Image
        with Image.open(path) as im:
            im = im.convert("RGB").resize((width, height))
            return np.asarray(im, dtype=np.uint8).copy()
    except ImportError:
        pass
    try:
        import cv2
    except ImportError:
        raise ValueError("--source images needs Pillow or OpenCV (pip3 install pillow)")
    bgr = cv2.imread(path, cv2.IMREAD_COLOR)
    if bgr is None:
        raise ValueError("cannot read image %s" % path)
    bgr = cv2.resize(bgr, (width, height), interpolation=cv2.INTER_AREA)
    return bgr[:, :, ::-1].copy()


# ---------------------------------------------------------------------------
# The class carla_agent.py uses
# ---------------------------------------------------------------------------
class PaveCarla(object):
    """Drop-in replacement for the CARLA wrapper used by carla_agent.py."""

    def __init__(self, args=None):
        width = int(_opt(args, "width", FRAME_WIDTH))
        height = int(_opt(args, "height", FRAME_HEIGHT))
        if width * height * BYTES_PER_PIXEL != FRAME_BYTES:
            raise ValueError(
                "resolution %dx%d gives %d bytes per frame, but the videoFrame signal is "
                "uint8_t[%d] and the encoder expects %dx%d. Use --res %dx%d."
                % (width, height, width * height * BYTES_PER_PIXEL, FRAME_BYTES,
                   FRAME_WIDTH, FRAME_HEIGHT, FRAME_WIDTH, FRAME_HEIGHT))
        self.width, self.height = width, height
        self.fps = float(_opt(args, "fps", 20.0))
        if self.fps <= 0:
            raise ValueError("--fps must be positive")
        self.pixel_format = _opt(args, "pixel_format", "bgra")
        self.frame_output = _opt(args, "frame_output", "list")

        source = _opt(args, "source", "synthetic")
        path = _opt(args, "source_path", "")
        if source == "synthetic":
            self.source = SyntheticScene(width, height)
        elif source == "images":
            self.source = ImageFolderSource(path, width, height)
        elif source == "video":
            self.source = VideoSource(path, width, height)
        else:
            raise ValueError("unknown --source %r" % source)

        self.frames_sent = 0
        self._last_index = None
        self._last_frame = self._pack(np.zeros((height, width, 3), np.uint8))
        _log("source=%s %dx%d %s fps=%g output=%s (%d bytes/frame)"
             % (source, width, height, self.pixel_format, self.fps,
                self.frame_output, FRAME_BYTES))

    def frame_index(self, sim_time_ns):
        """Which video frame belongs to this simulation time."""
        return int(sim_time_ns * self.fps // 1000000000)

    def game_step(self, args, sim_time_ns, *_unused):
        """Return the videoFrame for this simulation step.

        The extra arguments (0, 1, 2 in the tutorial) selected CARLA cameras and
        are ignored. The VSI step (10 ms) is faster than the video (default 20 fps),
        so the same frame is returned until the next frame is due. Never raises:
        on an error it logs and repeats the last good frame, so one bad image
        doesn't stop the whole digital twin.
        """
        index = self.frame_index(sim_time_ns)
        if index == self._last_index:
            return self._last_frame
        try:
            self._last_frame = self._pack(self.source.frame(index))
            self._last_index = index
            self.frames_sent += 1
        except Exception as exc:  # keep the simulation alive
            _log("frame %d failed (%s); repeating last frame" % (index, exc))
        return self._last_frame

    def _pack(self, rgb):
        """(H, W, 3) RGB -> flat 460800-byte BGRA/RGBA in the requested Python type."""
        out = np.empty((self.height, self.width, 4), np.uint8)
        if self.pixel_format == "bgra":
            out[..., 0], out[..., 1], out[..., 2] = rgb[..., 2], rgb[..., 1], rgb[..., 0]
        else:
            out[..., :3] = rgb
        out[..., 3] = 255
        flat = out.reshape(-1)
        assert flat.size == FRAME_BYTES
        if self.frame_output == "bytes":
            return flat.tobytes()
        if self.frame_output == "numpy":
            return flat
        return flat.tolist()

    def destroy(self):
        """Matches CARLA-wrapper cleanup calls; nothing to release for synthetic frames."""
        cap = getattr(self.source, "cap", None)
        if cap is not None:
            cap.release()


# ---------------------------------------------------------------------------
# Standalone check: python3 pave_automatic_control.py --preview-dir preview
# ---------------------------------------------------------------------------
def _save_preview(frame_flat, width, height, pixel_format, path):
    px = np.asarray(frame_flat, dtype=np.uint8).reshape(height, width, 4)
    rgb = px[..., [2, 1, 0]] if pixel_format == "bgra" else px[..., :3]
    try:
        from PIL import Image
        Image.fromarray(np.ascontiguousarray(rgb)).save(path + ".png")
        return path + ".png"
    except ImportError:  # PPM needs no library and opens in most image viewers
        with open(path + ".ppm", "wb") as f:
            f.write(("P6 %d %d 255\n" % (width, height)).encode("ascii"))
            f.write(np.ascontiguousarray(rgb).tobytes())
        return path + ".ppm"


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    add_arguments(parser)
    parser.add_argument("--frames", type=int, default=10, help="frames to generate")
    parser.add_argument("--preview-dir", default="",
                        help="save the generated frames as images in this folder")
    args = apply_res(parser.parse_args(argv))

    agent = PaveCarla(args)
    step_ns = int(1e9 / agent.fps)
    start = time.time()
    for i in range(args.frames):
        frame = agent.game_step(args, i * step_ns, 0, 1, 2)
        if len(frame) != FRAME_BYTES:
            _log("ERROR: frame %d has %d bytes, expected %d" % (i, len(frame), FRAME_BYTES))
            return 1
        if args.preview_dir:
            if not os.path.isdir(args.preview_dir):
                os.makedirs(args.preview_dir)
            saved = _save_preview(frame, agent.width, agent.height, agent.pixel_format,
                                  os.path.join(args.preview_dir, "frame_%04d" % i))
            _log("saved " + saved)
    elapsed = time.time() - start
    _log("OK: %d frames of %d bytes, %.1f ms per frame"
         % (args.frames, FRAME_BYTES, 1000.0 * elapsed / max(args.frames, 1)))
    agent.destroy()
    return 0


if __name__ == "__main__":
    sys.exit(main())
