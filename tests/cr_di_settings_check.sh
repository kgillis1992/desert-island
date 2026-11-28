#!/bin/sh
# Host/emulator only; no hardware access.
set -eu
cd "$(dirname "$0")/.."
if [ ! -f build/gen/ui_fonts.h ] || [ ! -f build/gen/cr_fonts.h ]; then
    sh tools/emu/build.sh
fi
out=$(mktemp -d "${TMPDIR:-/tmp}/cr-di-check.XXXXXX")
# Only this invocation's scratch directory is removed.
trap 'python3 -c "import shutil, sys; shutil.rmtree(sys.argv[1])" "$out"' EXIT
trap 'exit 130' INT
trap 'exit 143' TERM
export DYLD_FALLBACK_LIBRARY_PATH="${DYLD_FALLBACK_LIBRARY_PATH:-/opt/homebrew/lib}"
cc=${CC:-cc}
. tests/cr_di_profile.sh
$cc -std=c11 -O1 -Wall -Wextra -Werror -DCR_DI_SETTINGS_DEFAULT_CHECK -o "$out"/cr_di_settings_default_test tests/cr_di_settings_test.c
"$out"/cr_di_settings_default_test
$cc $profile_flags -std=gnu11 -O1 -w -Ibuild/gen -Ifirmware/src -Itests -DCZ_FACTORY_RAW -o "$out"/cr_di_settings_test tests/cr_di_settings_test.c -lm
"$out"/cr_di_settings_test
$cc -std=c11 -O1 -Wall -Wextra -Wno-unused-function -Wno-unused-parameter -Ibuild/gen -Ifirmware/src -o "$out"/cr_di_screen_test tests/cr_di_screen_test.c firmware/src/cr_engine.c
"$out"/cr_di_screen_test
$cc -std=gnu11 -O1 -w -Ibuild/gen -Ifirmware/src -Itests -DCZ_FACTORY_RAW -o "$out"/cr_backup_test tests/cr_backup_test.c -lm
"$out"/cr_backup_test
$cc -std=c11 -Wall -Wextra -Werror -pedantic -O2 -o "$out"/cr_settings_test tests/cr_settings_test.c firmware/src/cr_settings.c firmware/src/cr_engine.c
"$out"/cr_settings_test
$cc -std=c11 -O1 -w -Ibuild/gen -Ifirmware/src -o "$out"/settings_test tests/settings_test.c
"$out"/settings_test
$cc -std=c11 -O1 -w -o "$out"/storage_test tests/storage_test.c
"$out"/storage_test
