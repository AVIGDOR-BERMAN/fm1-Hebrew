NER – M-VAVE FM-1
This repository builds the NER firmware from `FM1.c` for both targets supported by FM-1 Studio:
Host simulator – runs the program on the GitHub Actions runner and produces screenshots, audio, and a run log.
M-VAVE FM-1 – compiles and packages the installable `NER.fwsc` firmware and `NER.bin`.
Build
Open the Actions tab.
Select Build M-VAVE FM-1 firmware.
Choose Run workflow, or push a change to `FM1.c`.
Download the NER-FM1-build artifact from the completed run.
The artifact contains the firmware package, binary, checksums, build log, and—if the simulator stage completes—its screenshots, `sound.wav`, and run log.
The workflow uses `actions/checkout@v5` and `actions/upload-artifact@v5`, together with the upstream FM-1 Studio `firmware/build.sh` builder.
Installation
The GitHub build creates firmware files; it does not install them on the synthesizer. Back up the device and follow the FM-1 Studio installation instructions before flashing. A successful simulator run and firmware compilation do not replace testing on the physical FM-1.
