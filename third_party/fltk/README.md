# FLTK 1.4.4 for Windows

Sources from [fltk/fltk release-1.4.4](https://github.com/fltk/fltk/tree/release-1.4.4).
This tree contains the FLTK and image libraries, their bundled dependencies
and the CMake files used by the Visual Studio project. It omits upstream
applications, examples, tests, manuals and drivers for other platforms.

KSwordFrame changes on 2026-12-12 apply to both Windows graphics backends.
The GDI font cache allocates pages of 128 glyphs on demand. Fl_Input_ passes
unsigned bytes to isspace when scanning UTF-8 input in debug builds.

See [COPYING](COPYING) for the FLTK license and [CREDITS.txt](CREDITS.txt)
for contributors. The changes to FLTK use the same license. The bundled
JPEG, PNG, zlib and NanoSVG code retains its original notices.
