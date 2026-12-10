# Member 1: Python frame source (replaces CARLA)

We don't use the CARLA simulator. In its place, `pave_automatic_control.py` produces
the camera frames. It keeps the interface the tutorial's `carla_agent.py` already
calls, so the rest of the pipeline doesn't change.

```
pave_automatic_control.py ──videoFrame (460800 B)──> jpegEncoder (aarch64) ──JPEG──> dashboard ──> GStreamer window
        Member 1                                     Member 3                         Member 4
                     carla_agent.py (Member 2) sends it over the GenericPayload gateway
```

## What changed from the original plan

| Task | Original (CARLA) | Now |
|---|---|---|
| T1 | Download and install CARLA 0.9.14 | Write the Python frame source (`pave_automatic_control.py`) |
| T2 | Start the CARLA server, record `CARLA_SERVER_HOST` | No server. Check the frame source on its own (tests + preview images) |
| T3 | Build Docker image `ubuntu-bionic-ros-carla-vscode` | Still needed: the digital twin runs `carla_agent` in this image. The image needs `numpy` |

## The frame contract (agreed with every member)

| Item | Value | Defined in |
|---|---|---|
| Signal | `videoFrame : uint8_t[460800]` | `vsiBuildCommands` |
| Size | 480 × 240 pixels | `IMG_WIDTH` / `IMG_HEIGHT` in `jpegEncoder.h` |
| Pixel | 4 bytes, **B G R A**, alpha = 255 | same as a CARLA camera |
| Order | row by row, top-left first | |
| Total | 480 × 240 × 4 = **460800 bytes** | |

If anyone changes one of these numbers, all three places must change together.

## How it works

- `PaveCarla(args)` picks the source: `synthetic` (default, an animated road scene),
  `images` (a folder of pictures), or `video` (a video file, needs OpenCV).
- `game_step(args, sim_time_ns, 0, 1, 2)` turns the simulation time into a frame
  number (`fps`, default 20) and returns that frame. VSI steps every 10 ms, so the
  same frame is returned for 5 steps in a row, then the next frame. This is
  deterministic: the same time always gives the same image.
- If one frame fails (for example a bad image file), it logs the error and repeats
  the last good frame, so the 12-second simulation keeps running.
- CARLA options such as `--host` and `--port` are accepted and ignored, so
  `make sim CARLA_SERVER_HOST=...` still works.

## Check it yourself

```bash
cd member1_frame_source
python3 -m unittest test_frame_source -v                  # 11 tests
python3 pave_automatic_control.py --frames 20 --preview-dir preview
```

Open the images in `preview/` to see the frames. Other sources:

```bash
python3 pave_automatic_control.py --source images --source-path my_pics/ --preview-dir preview
python3 pave_automatic_control.py --source video  --source-path drive.mp4 --preview-dir preview
```

## Hand-over to Member 2

1. Copy `pave_automatic_control.py` into `jpegEncoderDigitalTwin/src/carla_agent/`,
   next to `carla_agent.py`. The tutorial's `sys.path.append('./')` lets it import.
2. Global Variables region: keep `import pave_automatic_control as carlaAgent`. The
   CARLA egg `sys.path` lines are harmless but no longer needed. Drop the
   `transforms3d` import unless the image has it.
3. Constructor and while-loop regions: exactly as in the tutorial.
4. Main method region, instead of writing all the CARLA arguments by hand:
   ```python
   import pave_automatic_control as carlaAgent
   carlaAgent.add_arguments(inputArgs)
   args = inputArgs.parse_args()
   args.width, args.height = [int(x) for x in args.res.split('x')]
   ```
5. **Check** what type the generated code expects in `mySignals.videoFrame`.
   The default is a Python `list` of 460800 ints. If the generated send code wants
   `bytes`, run with `--frame-output bytes`.

## Open questions for the team

- **Member 3**: does `jpeg_hw_encode()` in `jpeg_api.cxx` expect BGRA or RGBA? If the
  video comes out with red and blue swapped, run with `--pixel-format rgba`.
- **Everyone**: the image `ubuntu-bionic-ros-carla-vscode` has Python 3.6. The frame
  source works on 3.6+ and needs `numpy` (`pip3 install numpy`). Pillow is needed
  only for `--source images`.
