"""Build a separate shrine-practice executable using the local recomp build cache."""
import argparse
from pathlib import Path
import shutil
import subprocess
import tempfile
import sys

sys.path.insert(0, str(Path(__file__).resolve().parent))
import check_build


def replace_once(source, old, new):
    if source.count(old) != 1:
        raise SystemExit(f'Unsupported generated layout at {old[:70]}')
    return source.replace(old, new)


PREDICATE = """
extern void f_700069a030(Cpu *);
static int practice_in_shrine(const Cpu *current, uint64_t live_sp) {
    Cpu query = *current;
    query.sp = live_sp;
    f_700069a030(&query);
    return (uint32_t)query.x[0] == 1;
}
"""


def build(root):
    kit = root / 'build-kit'
    cache = root / 'build-cache/work'
    build_dir = cache / 'build'
    manifest = (build_dir / 'build.ninja').read_text()
    old_target = '../build-cache/work/build/totk.exe'
    with tempfile.TemporaryDirectory(dir=cache, prefix='shrine-') as temp:
        work = Path(temp)
        rel = '../build-cache/work/' + work.name
        manifest = manifest.replace(old_target, rel + '/practice.exe')
        manifest = manifest.replace('--Map=$builddir/totk.map', '--Map=' + rel + '/practice.map')
        for chunk in ('0200', '0231'):
            name = f'main_{chunk}'
            src = cache / f'gen/main/{name}.c'
            code = replace_once(src.read_text(), '#include "cpu.h"', '#include "cpu.h"\n' + PREDICATE)
            if chunk == '0200':
                entry = 'void f_70015d6930(Cpu *c) {'
                code = replace_once(code, entry, entry + """
    /* Unit withdrawals using the consumption key shared by arrows and devices. */
    if ((uint32_t)c->x[1] == UINT32_MAX && (uint32_t)c->x[3] == 0x22344481u &&
        practice_in_shrine(c, c->sp)) c->x[1] = 0;
""")
            else:
                start = code.index('L_7001b73a08:;')
                end = code.index('L_7001b73a24:;', start)
                line = '    x8 = (uint32_t)((uint32_t)x8 - (uint32_t)c->x[10] * (uint32_t)c->x[9]);'
                guarded = replace_once(code[start:end], line, '    if (!practice_in_shrine(c, sp_))\n    ' + line)
                code = code[:start] + guarded + code[end:]
            (work / f'{name}.c').write_text(code)
            manifest = manifest.replace(f'../build-cache/work/gen/main/{name}.c ', f'{rel}/{name}.c ')
            manifest = manifest.replace(f'../build-cache/work/build/obj/main/{name}.o', f'{rel}/{name}.o')
        recipe = work / 'build.ninja'
        recipe.write_text(manifest)
        subprocess.run([kit / 'bin/ninja.exe', '-f', recipe, rel + '/practice.exe'], cwd=kit, check=True)
        staged = work / 'totk-shrine-practice.exe'
        shutil.copy2(work / 'practice.exe', staged)
        staged.replace(root / staged.name)
        print('Installed:', root / staged.name)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game_dir', type=Path)
    args = parser.parse_args()
    check_build.main()
    build(args.game_dir.resolve())
