"""主题配色 WCAG 对比度检查（读取 src/themes/*.cpp 中的实际常量数据）。

用法：python vuque_player/scripts/check_theme_contrast.py
退出码 0 表示全部通过；1 表示存在不达标组合。
"""

import re
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parents[1] / "src" / "themes"


def luminance(color):
    hex_color = color.lstrip("#")
    channels = [int(hex_color[i:i + 2], 16) / 255 for i in (0, 2, 4)]
    linear = [c / 12.92 if c <= 0.03928 else ((c + 0.055) / 1.055) ** 2.4 for c in channels]
    return 0.2126 * linear[0] + 0.7152 * linear[1] + 0.0722 * linear[2]


def contrast(a, b):
    la, lb = luminance(a), luminance(b)
    return (max(la, lb) + 0.05) / (min(la, lb) + 0.05)


def color(value):
    value = value.strip()
    if value.startswith("#"):
        return value
    match = re.match(r"rgba?\((\d+),(\d+),(\d+)", value)
    if match:
        return "#{:02x}{:02x}{:02x}".format(*(int(x) for x in match.groups()))
    return "#000000"


def load_theme(path):
    text = path.read_text(encoding="utf-8")
    match = re.search(r'R"VARS\((.*?)\)VARS"', text, re.S)
    if not match:
        return None
    variables = dict(
        (key.strip(), value.strip())
        for key, value in (part.split(":", 1) for part in match.group(1).split(";") if ":" in part)
    )
    group = "dark" if path.stem.startswith("dark") else "light"
    return {
        "id": path.stem,
        "group": group,
        "bg": color(variables.get("--bg", "#000000")),
        "panel": color(variables.get("--panel-solid", "#000000")),
        "text": [color(variables.get(k, "#000000")) for k in ("--text", "--text-bright", "--text-2", "--muted", "--muted-2")],
        "accent": color(variables["--accent"]),
        "button_a": color(variables["--accent"]),
        "button_b": color(variables["--accent-end" if group == "dark" else "--accent-deep"]),
        "accent_on": color(variables.get("--accent-on", "#ffffff")),
        "tag_text": color(variables.get("--accent-soft-text", "#ffffff")),
    }


def main():
    failures = []
    print(f"{'主题':<20}{'正文/背景':>12}{'强调按钮':>12}{'图形/背景':>12}{'强调标签':>12}")
    for path in sorted(SRC.glob("*.cpp")):
        theme = load_theme(path)
        if not theme:
            continue
        text_ratio = min(contrast(c, theme["bg"]) for c in theme["text"])
        button_ratio = min(contrast(theme["accent_on"], c) for c in (theme["button_a"], theme["button_b"]))
        graphic_ratio = contrast(theme["accent"], theme["bg"])
        # 标签底色为强调色 14% 叠加在面板上，用面板近似校验前景可读性。
        tag_ratio = contrast(theme["tag_text"], theme["panel"])
        print(f"{theme['id']:<20}{text_ratio:>12.2f}{button_ratio:>12.2f}{graphic_ratio:>12.2f}{tag_ratio:>12.2f}")
        for name, value, minimum in (
            ("正文/背景", text_ratio, 4.5),
            ("强调按钮", button_ratio, 4.5),
            ("图形/背景", graphic_ratio, 3.0),
            ("强调标签", tag_ratio, 4.5),
        ):
            if value < minimum:
                failures.append(f"{theme['id']} {name}: {value:.2f} < {minimum}")
    print()
    if failures:
        print("未通过：")
        for failure in failures:
            print(" - " + failure)
        return 1
    print("全部主题通过 WCAG 校验。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
