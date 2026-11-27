# Data/Localization/ELB_Korean.csv의 한국어 번역을 Content/Localization/Game/ko/Game.po의 msgstr에 채운다.
# 에디터 없이 일반 Python으로 실행한다. run_localization.ps1이 내보내기와 가져오기 사이에 부른다.
# 기본 실행은 바뀔 항목만 출력하는 미리보기이고, --apply일 때만 파일을 쓴다. 여러 번 실행해도 결과가 같다.

import csv
import os
import re
import sys

ROOT = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
TRANSLATIONS = os.path.join(ROOT, "Data", "Localization", "ELB_Korean.csv")
PO_PATH = os.path.join(ROOT, "Content", "Localization", "Game", "ko", "Game.po")


def po_escape(text):
    return text.replace("\\", "\\\\").replace('"', '\\"')


def main():
    apply = "--apply" in sys.argv[1:]
    with open(TRANSLATIONS, encoding="utf-8", newline="") as f:
        translations = {"{},{}".format(row["Namespace"], row["Key"]): row["Korean"] for row in csv.DictReader(f)}

    with open(PO_PATH, encoding="utf-8") as f:
        lines = f.read().split("\n")

    context = None
    used = set()
    changed = 0
    for index, line in enumerate(lines):
        match = re.match(r'^msgctxt "(.*)"$', line)
        if match:
            context = match.group(1)
            continue
        if line.startswith("msgstr ") and context is not None:
            if context in translations:
                new_line = 'msgstr "{}"'.format(po_escape(translations[context]))
                used.add(context)
                if line != new_line:
                    print("번역: {} -> {}".format(context, translations[context]))
                    lines[index] = new_line
                    changed += 1
            context = None

    missing_in_po = sorted(set(translations) - used)
    for context in missing_in_po:
        print("경고: 번역 파일에는 있지만 Game.po에 없는 항목: " + context)

    print("바뀐 번역 {}개{}".format(changed, "" if apply else " (미리보기, --apply를 주면 저장)"))
    if apply and changed:
        with open(PO_PATH, "w", encoding="utf-8", newline="\n") as f:
            f.write("\n".join(lines))
    return 1 if missing_in_po else 0


if __name__ == "__main__":
    sys.exit(main())
