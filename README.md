[READ_ME_FIRST.txt](https://github.com/user-attachments/files/36002016/READ_ME_FIRST.txt)
LAB LIGHT + SOUND - PORTABLE HANDOFF 1.0.1
Firmware 2.4.0 | Manual 1.1.1 | 4 November 2026

START HERE
Read BENCH_READINESS.html for the concise first-run checks and remaining hardware questions.
Open START_HERE.html in a modern browser. On Windows, OPEN_MANUAL.cmd opens it
using your default browser. Operator_Manual.pdf is the printable alternative.
Copy the entire folder, not a single HTML file. If using the ZIP, extract it first.
The drive can have any letter on the next computer. All operational links are local
relative paths. A web server, Python, administrator access and internet are not
needed to read the manual, checklist, source or bundled DC4104 manual.

SOFTWARE READINESS
Fresh recheck: 14/14 target builds, 14/14 baseline host cases, 14/14 extended host
cases passed. See READINESS_REPORT.json and readiness_review/ for evidence.
The file checker now rejects empty/incomplete manifests and duplicate paths.

WHAT THIS PACKAGE CAN DO ON ANOTHER PC
- Display the manual and PDF offline.
- Supply all seven complete sketches and their matching headers.
- Provide the 12 light-only and 6 additional audiovisual bench cases and blank CSV.
- Supply recorded compiler/host-test evidence and SHA-256 integrity checks.

UPLOADING A BOARD
Use Arduino IDE with Arduino AVR Boards for Uno R3, or PJRC Teensy support for
Teensy 4.1, with USB Type Serial. A USB data cable and compatible USB permissions/
drivers are needed. Download/install the IDE and board packages if that PC does
not already have them. The IDE/toolchains are not bundled. See manual chapter 5.
The historical v2.0.0 Windows wizard is not included because it targets older code.
All 14 board/preset combinations were freshly compiled from the E-drive source on the source PC. No second-PC upload or physical apparatus pass is claimed.

FILES
START_HERE.html             Complete operator manual
Operator_Manual.pdf         Printable manual
firmware/sketches/          Seven complete release sketch folders
firmware/validation/        Existing target-compile and host-test logs
bench/BENCH_CHECKLIST.html  Printable 18-case coverage checklist
bench/RESULTS_TEMPLATE.csv  Blank results with expected settings and source hashes
bench/release/             Identical firmware copy retained for bench-local links
sources/DC4104_manual.pdf   Manufacturer-authored driver manual, retained source
SHA256SUMS.txt              Package integrity hashes
VERIFY_FILES.ps1            Optional Windows PowerShell integrity verifier
PORTABILITY_REPORT.json    Scope and results of portability checks

EXPECTED BEHAVIOR AFTER UPLOAD
Every initialization automatically waits 30 seconds, runs for one hour, then
sets both outputs LOW. No Start command or computer is needed for that sequence.
Keep loads disabled during upload. Optional serial commands are x Stop, ? status,
and s rearm from STOPPED. Firmware defaults: D10 light, D11 sound, shared GND.
GPIO controls external drivers, not LED/speaker power. Strip interface remains
unidentified and must be resolved before connecting the existing strips.

SAVE RESULTS
Copy the blank CSV to a separate run folder before recording observations.
Use UNMEASURED with a reason for unavailable measurements. Keep raw traces and
actual firmware replies. Source compilation is not physical validation.

OPTIONAL FILE VERIFICATION
Open Windows PowerShell in this folder and run .\VERIFY_FILES.ps1 if local policy
permits scripts. Do not weaken computer policy to run it. SHA256SUMS.txt can also
be checked with another SHA-256 tool. The verifier writes nothing and reports
missing or modified distributed files. Added run-result files are not included.

External publication/product links require internet. PDF readers may restrict
opening local linked files; use the HTML manual or File Explorer as a fallback.
