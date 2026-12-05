code:     WG2
title:    Two machines cook the same island to the byte (native against WebAssembly, 1 and 8 threads)
hand:     builder
size:     S
branch:   claude/cool-ptolemy-r0ub6o
status:   done
touch:    tools/land_bytes.sh, tools/land_bytes.js, tools/land_bytes.cpp, tests/land_bytes_test.cpp
depends:  WL1
pictures: no
expected: 120
started:  2026-12-05T03:39Z
updated:  2026-12-05T04:39Z
finished: 2026-12-05T04:39Z
note:     Branch claude/cool-ptolemy-r0ub6o (44da911). LOG: 2026-12-05 WG2: tools/land_bytes.sh cooks five lands (129 to 1025 cells) natively and in WebAssembly, each with 1 and 8 threads: all 20 the same to the byte. 1025: native 2.5 s (1.8 s on 8 threads), WebAssembly 3.5 s (2.4 s). FOR THE DEPLOYER: add tools/land_bytes.sh to the Check workflow (needs Emscripten, about 35 s).
