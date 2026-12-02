"""namecheck.py : every name in the names files means one address.

The tools read names_sdk.tsv, names_cwrt.tsv, names_game.tsv and match/names/*.tsv into one map, name -> address:
a name given twice to different addresses keeps only the last, and every source and test that uses the other
breaks (a test errors with "no signature", a call links to the wrong routine). Prints each such name with its
places; exit 1 if any. With CHECK_TRACKED=1 only the names files git knows are read (tools/matchcheck.py).
"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / 'tools'))
argv, sys.argv = sys.argv[1:], [sys.argv[0]]
import matchcheck as mc  # noqa: E402


def main():
    seen = {}
    for f in [ROOT / 'names_sdk.tsv', ROOT / 'names_cwrt.tsv', ROOT / 'names_game.tsv',
              *mc.kept(sorted((ROOT / 'match/names').glob('*.tsv')))]:
        for n, line in enumerate(f.read_text().splitlines(), 1):
            p = line.split('\t')
            if line.startswith('#') or len(p) < 2:
                continue
            try:
                a = int(p[0], 16)
            except ValueError:
                continue
            seen.setdefault(p[1], {}).setdefault(a, []).append(f'{f.relative_to(ROOT)}:{n}')
    bad = 0
    for name, places in sorted(seen.items()):
        if len(places) > 1:
            bad += 1
            print(f'{name}: ' + '; '.join(f'{a:08X} ({", ".join(w)})' for a, w in sorted(places.items())))
    print(f'{bad} name(s) given to more than one address')
    sys.exit(1 if bad else 0)


if __name__ == '__main__':
    main()
