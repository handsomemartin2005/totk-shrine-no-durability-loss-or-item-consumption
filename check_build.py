"""Check candidate patch sites against the player's own 1.2.1 build."""
import argparse
from pathlib import Path
import sys


BUILD_ID = '9b4e43650501a4d4489b4bbfdb740f26af3cf850'
SITES = {
    'shrine predicate entry': (0x69A030, 0xA9BE7BFD),
    'shrine predicate second word': (0x69A034, 0xF9000BF3),
    'durability calculation': (0x1B73A14, 0x1B09A148),
    'arrow quantity delta': (0x15D66C0, 0x12800001),
    'device quantity delta': (0x1A6949C, 0x12800001),
}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('game_dir', type=Path)
    root = parser.parse_args().game_dir.resolve()
    sys.path.insert(0, str(root / 'build-kit' / 'recomp'))
    from nso import Nso
    image = Nso(str(root / 'exefs' / 'main'))
    if image.build_id != BUILD_ID:
        raise SystemExit(f'Unsupported main build: {image.build_id}')
    for name, (offset, expected) in SITES.items():
        if image.u32(offset) != expected:
            raise SystemExit(f'Mismatch: {name} at {offset:#x}')
        print(f'Matched {name} at {offset:#x}')
    print('Static compatibility check passed. Gameplay behavior requires an in-game test.')


if __name__ == '__main__':
    main()
