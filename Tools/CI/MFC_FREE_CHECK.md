# MFC-free static check

Run this checker only for modules that have been migrated and marked `MFC_FREE`;
the legacy repository as a whole is not expected to pass yet.

```sh
python Tools/CI/check_mfc_free.py Code/Sandbox/Plugins/EditorUDR
python Tools/CI/check_mfc_free.py ModuleA ModuleB/CMakeLists.txt
```

It recursively scans C/C++ headers and sources, resource scripts, CMake files,
and `wscript`. Common vendor directories such as `Code/SDKs`, `thirdparty`,
`vendor`, and `external` are skipped. Add another exclusion with
`--exclude-dir generated`; use `--no-default-excludes` when vendor code must be
checked explicitly.

Temporary exceptions must be explicit, repeatable path globs. Add `::RULE_ID`
to limit an exception to one rule:

```sh
python Tools/CI/check_mfc_free.py \
  --allow-pattern '**/LegacyBridge.cpp::mfc-runtime-api' \
  Code/Sandbox/Plugins/MyMigratingPlugin
```

Paths are normalized to `/` and matched case-insensitively. Exit status is `0`
when clean, `1` when findings are printed as `file:line`, and `2` for bad input
or unreadable/non-UTF-8 files.

Run the self-tests with:

```sh
python -m unittest discover -s Tools/CI/tests -p 'test_check_mfc_free.py'
```

## Whole-Sandbox MFC UI baseline

`check_mfc_ui_baseline.py` complements the target-scoped check. It fingerprints
legacy MFC UI class inheritance, `BEGIN_MESSAGE_MAP` declarations, and Win32
`DIALOG` resources across `Code/Sandbox`. A fingerprint absent from the checked-in
baseline is a regression; deleting a legacy fingerprint is allowed.

```sh
python Tools/CI/check_mfc_ui_baseline.py \
  --baseline Tools/CI/mfc_ui_baseline.txt Code/Sandbox
```

After intentionally removing legacy UI, regenerate the output and review the
baseline shrinkage before replacing the file:

```sh
python Tools/CI/check_mfc_ui_baseline.py --emit-baseline Code/Sandbox
```
