# ATL-free static check

`check_atl_free.py` rejects Microsoft ATL/WTL headers, classes, conversion
helpers, window/message-map facilities, and toolchain paths. It intentionally
has no first-party allowlist.

Run the repository gate with:

```sh
cmake --build solutions_cmake/win64 --config Profile --target check_atl_free
```

Or invoke the scanner directly for a changed module:

```sh
python Tools/CI/check_atl_free.py Code/Sandbox/EditorQt
```

Common SDK/vendor directories are excluded by default. The checked-in Wwise
SoundEngine spatializer remains supported, but its legacy Wwise Authoring DLL
was removed because that SDK interface required ATL. Authoring support must use
an ATL-free Wwise SDK interface before being added back.

Run the self-tests with:

```sh
python -m unittest discover -s Tools/CI/tests -p 'test_check_atl_free.py'
```
