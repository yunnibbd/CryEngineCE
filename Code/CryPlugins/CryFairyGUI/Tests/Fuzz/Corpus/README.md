# FUI fuzz seed corpus

`header.seed` gives libFuzzer the package magic immediately. The SHA-1-named files
are the coverage corpus retained from the LLVM 22.1.4 Windows ASan/libFuzzer
supplementary gate on 2026-07-31. They are malformed inputs selected by libFuzzer,
not valid FairyGUI packages or Golden assets.

CI may also add the decoded `joystick.fui.b64` fixture to a temporary corpus before
a long-running fuzz job; no Editor installation or network download is required.
Run corpus merge/minimization before replacing the retained set, and never promote
a crash artifact until its parser defect has a deterministic regression test.
