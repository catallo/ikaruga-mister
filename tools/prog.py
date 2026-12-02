"""prog.py: which of the disc's two programs the tools work on. The image holds the game (work/main.bin) and the test
program (work/test.bin: the GAME TEST MENU that the NAOMI's BIOS runs for its GAME TEST MODE), both loaded at
8C020000. IKA_PROG=test in the environment turns lst.py, matchcheck.py and difftest.py (and tools/check.sh with
them) to the test program: its image, its names (names_test.tsv, made by tools/crossmatch.py from the game's names
for the routines the two share, and match_test/names), its sources and tests (match_test/, laid out as match/; its C
includes match/include's headers too), its routines' bounds (work/ghidra_out_test) and its own results."""
import os
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
TEST = os.environ.get('IKA_PROG') == 'test'
IMAGE = ROOT / ('work/test.bin' if TEST else 'work/main.bin')
MATCH = ROOT / ('match_test' if TEST else 'match')
GHIDRA = ROOT / ('work/ghidra_out_test' if TEST else 'work/ghidra_out')
OBJDIR = ROOT / ('work/match_test/obj' if TEST else 'work/match/obj')
BUILT = ROOT / ('build/test.bin' if TEST else 'build/main.bin')
NAMES = [ROOT / 'names_test.tsv'] if TEST else [ROOT / 'names_sdk.tsv', ROOT / 'names_cwrt.tsv', ROOT / 'names_game.tsv']
# the program's own code (not Sega's libraries): Treasure's game, or the test menu
OWN = (0x8C04D528, 0x8C04FA98) if TEST else (0x8C078374, 0x8C0D5890)
INCLUDES = [MATCH / 'include', ROOT / 'match/include'] if TEST else [ROOT / 'match/include']
