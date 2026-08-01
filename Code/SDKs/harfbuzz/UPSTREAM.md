# HarfBuzz upstream record

- Repository: `https://github.com/harfbuzz/harfbuzz`
- Release: `14.2.1`
- Commit: `56feae4035bdd48f62ba2b8d8c16232d4d89b3a4`
- Release archive SHA-256: `a54a5d8e9380a41fbb762ce367bcbf7704792dfca0d93f1bbca86c5a57902e0e`
- Imported paths: `src/`, `COPYING`, and `AUTHORS`
- License: MIT-style HarfBuzz license; the unmodified license is in `COPYING`.

Local compatibility patch:

- `src/hb-ft.cc` guards `FT_Set_Default_Properties` behind FreeType 2.8,
  because CryEngine currently vendors FreeType 2.5.5. This only affects the
  internal fallback library constructed by HarfBuzz; shaping an existing
  `FT_Face` is unchanged.

The source is vendored so configure and build never download dependencies.
Only the core amalgamated `src/harfbuzz.cc` translation unit is compiled. It
includes the FreeType bridge and links to CryEngine's pinned FreeType target.
