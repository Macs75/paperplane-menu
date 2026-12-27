#!/bin/sh
# See smoke_retroarch_saves.py. Needs out/retroarch and out/h700-retroarch (scripts/stage_packages.py), and PaperPlane's
# Mesa install and glvnd's trees (scripts/trixie_env.sh). Both chips' RetroArch, one after the other, or only the one
# named: sh tests/run_smoke_retroarch_saves.sh [rk3326|h700].
set -eu
cd "$(dirname "$0")/.."
case ${1:-} in '' | rk3326 | h700) ;; *) echo "usage: $0 [rk3326|h700]" >&2; exit 2 ;; esac
# The chip's retroarch.cfg and retroarch-protected.cfg, rendered from frontend/templates into out/frontend-files/.
for chip in ${1:-rk3326 h700}; do python3 -I scripts/render_frontend.py --platform $chip >/dev/null; done
. scripts/trixie_env.sh
for chip in ${1:-rk3326 h700}; do
  if [ $chip = h700 ]; then built out/h700-retroarch/retroarch; else built out/retroarch/retroarch; fi
done
mesa_ready >/dev/null
rc=0
for chip in ${1:-rk3326 h700}; do
  docker run --rm --name "pp-menu-ra-saves-$chip-$$" --platform linux/arm64 --pull=never --network none -e CHIP=$chip \
    -v "$PWD":/repo:ro -v "$MESA_TARBALL":/mesa/mesa-install.tar.gz:ro $GLVND_MOUNTS "$TRIXIE_IMG" \
    sh -c 'tar -xzf /mesa/mesa-install.tar.gz -C / && cp -a /mesa/glvnd/usr/. /usr/ && ldconfig &&
      exec python3 -I /repo/tests/smoke_retroarch_saves.py' || rc=1
done
exit $rc
