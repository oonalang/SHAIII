from pathlib import Path
import re


root = Path(__file__).resolve().parents[1] / "src/main/jni"
runtime = (root / "UI/ApplicationUI.h").read_text()
preview = (root / "Preview/PixelSourcePages.h").read_text()

# Compare the scope of the controls that have values or reveal child controls.
original = runtime[runtime.index("static void Visuals() {"):runtime.index("static void SkinHaxControls() {")]
labels = r'(?:Toggle|Slider|Choice|Color|ControlCard|CollapsingHeader)\("([^"]+)"'
preview_labels = r'ui\.(?:Toggle|Slider|Choice|Color|Blueprints|Disclosure)\("([^"]+)"|ui\.Card\(\d, "([^"]+)"'
expected = set(re.findall(labels, original))
actual = {first or second for first, second in re.findall(preview_labels, preview)}
actual -= {"Your session", "Quick access", "Device", "Weapon skins", "SHAI", "SHAI 1.1", "Toolchain"}

assert expected == actual, f"Missing controls {sorted(expected - actual)}. Extra controls {sorted(actual - expected)}."
assert not any(label in preview for label in ('"Auto Shoot"', '"Target Lock"', '"New Profile"', '"Smooth"'))

route = re.search(r"Pages\[\]\{([^\n]+)\};", runtime)
src = re.search(r"SourcePageNames\[\]\{([^}]+)\};", preview)
assert route and src
assert re.findall(r'"([^"]+)"', route[1]) == re.findall(r'"([^"]+)"', src[1])
number = r'(-?(?:\d+(?:\.\d*)?|\.\d+))f?'
source_ranges = re.findall(r'Slider\("([^"]+)",\s*&[^,]+,\s*' + number + r'\s*,\s*' + number + r'(?=\s*[,\)])', original)
preview_ranges = re.findall(r'ui\.Slider\("([^"]+)",\s*' + number + r'\s*,\s*' + number + r'(?=\s*,)', preview)
lookup = {name: (float(low), float(high)) for name, low, high in preview_ranges}
for name, low, high in source_ranges:
    assert lookup[name] == (float(low), float(high)), f"Range differs for {name}"

print(f"Verified {len(expected)} source control and group labels, {len(source_ranges)} slider ranges, and the source page names.")
