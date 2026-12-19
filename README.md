# raylib

[raylib](https://www.raylib.com) for sysl — a window, 2D and 3D drawing, textures, fonts and text,
models and animations, sound and music, keyboard, mouse, gamepad and touch input — with raymath's
vectors, matrices and quaternions as sysl operators and methods.

*An independent sysl package for raylib. It is not affiliated with or endorsed by raylib's authors or trademark holders.*

```
dependencies {
  raylib { git = "github.com/sysl-lang/raylib", version = "0.1.1" }
}
```

raylib is installed, not vendored: it draws through OpenGL and opens its window through GLFW, which
needs a desktop and a GPU, not a board.

```
brew install raylib
```

On Debian or Ubuntu use `libraylib-dev`, or build raylib from source (it installs `raylib.pc`).
pkg-config finds it either way. Bound against **raylib 6.2**.
It needs sysl 0.22.0 or later: the C layer marks every `const` pointer `*const`.

```sysl
import sh.sysl.raylib.*

main()
    val window = init_window(800, 450, "hello").expect("a window")
    set_target_fps(60)

    var position = Vector2(400, 225)
    var velocity = Vector2(180, 120)

    while !window_should_close()
        position += velocity * frame_time()
        if position.x < 20 || position.x > 780 then velocity.x = -velocity.x
        if position.y < 20 || position.y > 430 then velocity.y = -velocity.y

        begin_drawing()
        clear_background(RAYWHITE)
        draw_circle_v(position, 20, MAROON)
        draw_text("bounce", 10, 10, 20, DARKGRAY)
        end_drawing()
```

There is no `close_window()`: the window closes when the last reference to it goes.
[`raylib-demo`](https://github.com/sysl-lang/raylib-demo) is a small game built on this.

## Two layers

`sh.sysl.raylib.c` declares raylib verbatim:

- all **619** functions of `raylib.h` and all **146** of `raymath.h`;
- every record, with an `@assert` checking its size and each field's offset against what the C
  compiler measures;
- every enum value, as a `c const`.

`sysl import-c` wrote this layer from the headers. One line is written by hand: the
`TraceLogCallback` typedef. Its `va_list` parameter is declined by the generator, and sysl can
spell it.

raymath is a header of `inline` functions that libraylib does not export, so `c/raymath.c` is the
translation unit that gives them symbols (`RAYMATH_IMPLEMENTATION`).

`sh.sysl.raylib` is what an application imports, and the only thing it needs to import:

- **Names are snake_case and drop raylib's `Get`**: `DrawCircleV` is `draw_circle_v`, `GetFrameTime`
  is `frame_time`. Constants keep raylib's names: `KEY_SPACE`, `FLAG_WINDOW_RESIZABLE`, `RAYWHITE`.
- **Text is a `string`**, copied to a C string for each call. Text raylib returns comes back as a
  `string`.
- **A list of points is a slice**, and an empty one is safe.
- **Every resource frees itself.** `Image`, `Wave`, `Texture`, `RenderTexture`, `Font`, `Shader`,
  `Mesh`, `Material`, `Model`, `Sound`, `Music` and `AudioStream` are each a `&T` with a `Drop`.
- **A GPU resource keeps the window open**, because unloading it is a GL call. Textures, render
  textures, fonts, shaders, meshes and models are loaded through the `Window`
  (`window.load_texture(path)`) and hold a reference to it.
- **Audio resources keep the device open** the same way: sounds, music and streams are loaded
  through the `AudioDevice`. An `Image` or a `Wave` is plain memory and needs neither handle.
- **A load that fails returns `None`**, where raylib returns a zeroed struct and leaves you to call
  `Is…Valid`.
- **raylib's log can go to a closure.** `on_log((level, text) -> …)` receives each message already
  formatted: raylib calls back with a `printf` format and a `va_list`, and an exported trampoline
  formats them with the C library's `vsnprintf`. `trace_log` writes to the same place.

### raymath

```sysl
val v = Vector2(3, 4)
v.length()                         // 5
v + Vector2(1, 1)                  // + - * / and unary -, componentwise or by an f32
v * frame_time()
Vector3(1, 0, 0).cross(Vector3(0, 1, 0))
val m = matrix_translate(1, 2, 3) * matrix_rotate_z(0.5)
p.transform(m.invert())
quat_from_axis_angle(Vector3(0, 0, 1), PI / 2).slerp(quat_identity(), 0.5)
```

The operators are sysl arithmetic and are inlined. Every other method calls raymath, so edge cases
such as normalizing a zero vector or inverting a degenerate matrix behave exactly as in raylib.
`==` is exact; `approx_eq` is raymath's tolerance comparison.

`Quaternion` is `Vector4`, as in raylib. So `*` on a quaternion is the componentwise product, and
the quaternion product is `q.quat_multiply(r)`.

**A limit of sysl 0.11.5: a literal scalar on the right of `*` or `/` does not compile yet.**

- `v * 2` and `v * 2.0` are both refused, because the type has both a vector-by-vector and a
  vector-by-scalar operator.
- A typed `f32` works: `v * frame_time()`, or `v * k` with `val k = 2.0f32`.
- So does `v.scale(2)`.

A compiler fix is in progress.

## What the pleasant layer leaves out, and why

All of these are still in `sh.sysl.raylib.c`; they are left out of `sh.sysl.raylib` on purpose.

| raylib | why |
|---|---|
| `TextFormat`, `TextSplit`, `TextJoin`, `TextToUpper`, … (the `Text*` string utilities, `LoadTextLines`) | they return pointers into one static buffer that the next call overwrites. sysl's `string`, `sysl.text` and interpolation do each of them |
| `FileExists`, `LoadFileText`, `GetFileName`, `LoadDirectoryFiles`, … (the file and path helpers) | `sysl.fs` and `sysl.path` do the same, with errors a program can read |
| `MemAlloc`, `MemRealloc`, `MemFree` | sysl manages its own memory. The binding uses them internally where raylib frees what it is given |
| `UnloadX`, `IsXValid` | replaced by `Drop` and by returning an `Option` |
| `GetShapesTexture` | returns a texture raylib owns, and a `&Texture` wrapping it would unload it. `shapes_texture_rectangle` is bound |
| `LoadMaterials` | at unload time, textures loaded from the `.mtl` can't be told apart from ones a program set later. A model loaded with `load_model` carries the same materials and owns them |
| `UnloadVrStereoConfig` | frees nothing; the config is a value |
| `Vector2Zero`, `Vector3One`, … | write `Vector2(0, 0)` |

The four file-access hooks (`SetLoadFileDataCallback`…) and the audio callbacks are bound, but each
takes a named function: raylib gives them no context to carry a closure in.

## Tests

`sysl test .` runs headless, because a window cannot open from a test runner. It covers everything
that does not need a GL context:

- raymath, the colours and the palette, 2D collision and splines;
- every image operation;
- Base64, CRC-32, MD5, SHA-1 and SHA-256, against their standards' published vectors;
- DEFLATE;
- waves read from a WAV written byte by byte;
- font rasterization and atlas packing, from a system TrueType font;
- meshes built from data, automation lists, codepoints, and the log.

Everything that needs a window — drawing, textures, shaders, models, audio playback — is compiled
by every test build and run by `raylib-demo`.
