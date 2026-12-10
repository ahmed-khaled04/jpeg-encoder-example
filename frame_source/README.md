# Frame source (instead of CARLA)

We are not using CARLA, so I wrote a Python file that makes the video frames
instead. It's called `pave_automatic_control.py` because that's the name
`carla_agent.py` already imports in the tutorial, so nothing else has to change.

## What it sends

Each frame is 480 x 240 pixels, 4 bytes per pixel (BGRA, like CARLA).
That's 480 * 240 * 4 = 460800 bytes, which is the size of the `videoFrame` signal.

By default it draws a simple road with a moving car. It can also play a folder
of images or a video:

```
--source images --source-path my_pics/
--source video  --source-path drive.mp4
```

## How to test it

```
python3 -m unittest test_frame_source -v
python3 pave_automatic_control.py --frames 20 --preview-dir preview
```

The second command saves the frames as pictures in `preview/` so you can look at them.
You need `numpy` (`pip3 install numpy`).

## How to use it in carla_agent.py

1. Copy `pave_automatic_control.py` into `jpegEncoderDigitalTwin/src/carla_agent/`.
2. Keep `import pave_automatic_control as carlaAgent`.
3. The constructor and while loop code stay the same as the tutorial.
4. In main, add the arguments like this:

```python
carlaAgent.add_arguments(inputArgs)
args = inputArgs.parse_args()
args.width, args.height = [int(x) for x in args.res.split('x')]
```

There's no CARLA server, so for `make sim` you can use `CARLA_SERVER_HOST=127.0.0.1`.

## Notes

- If the video comes out with red and blue swapped, use `--pixel-format rgba`.
- It sends a Python list by default. If the generated code needs bytes, use `--frame-output bytes`.
