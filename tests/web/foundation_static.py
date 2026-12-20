"""Dependency-free structure, data, link, token and JavaScript syntax checks."""
from html.parser import HTMLParser
from pathlib import Path
import re
import subprocess
import unittest

ROOT = Path(__file__).resolve().parents[2]
WEB = ROOT / "web"
PAGES = ("index.html", "estimator.html", "monthly-analysis.html",
         "optimization.html", "weather-locations.html", "reports.html", "about.html")


class Page(HTMLParser):
    def __init__(self, path):
        super().__init__(convert_charrefs=True)
        self.elements = []
        self.feed(path.read_text(encoding="utf-8"))

    def handle_starttag(self, tag, attributes):
        self.elements.append((tag, dict(attributes)))

    def find(self, tag):
        return [attrs for name, attrs in self.elements if tag == name]


def luminance(color):
    values = [int(color[i:i+2], 16) / 255 for i in (1, 3, 5)]
    return sum(weight * (v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4)
               for weight, v in zip((.2126, .7152, .0722), values))


def contrast(a, b):
    high, low = sorted((luminance(a), luminance(b)), reverse=True)
    return (high + .05) / (low + .05)


class Foundation(unittest.TestCase):
    def test_page_structure(self):
        for file in PAGES:
            with self.subTest(page=file):
                doc = Page(WEB / file)
                self.assertEqual(len(doc.find("h1")), 1)
                self.assertEqual(len(doc.find("title")), 1)
                self.assertEqual(doc.find("html")[0]["lang"], "en")
                self.assertEqual(doc.find("main"), [
                    {"id": "main-content", "data-page": file, "tabindex": "-1"}])
                self.assertEqual(len(doc.find("noscript")), 1)
                self.assertTrue(any(a.get("href") == "#main-content" for a in doc.find("a")))
                ids = [attrs["id"] for _, attrs in doc.elements if "id" in attrs]
                self.assertEqual(len(ids), len(set(ids)))
                for label in doc.find("label"):
                    self.assertIn(label["for"], ids)
                labels = {label["for"] for label in doc.find("label")}
                for control in doc.find("input") + doc.find("select"):
                    self.assertTrue(control.get("id") in labels or bool(control.get("aria-label")),
                                    f"Unlabelled input: {control}")
                for img in doc.find("img"):
                    self.assertTrue(img.get("alt"))
                self.assertEqual([a["src"] for a in doc.find("script")],
                                 ["js/state.js", "js/advanced.js", "js/model.js", "js/weather-api.js", "assets/vendor/chart.umd.min.js", "js/session.js", "js/app.js", "js/exports.js", "js/pages.js"])
                self.assertEqual([a["href"] for a in doc.find("link")],
                                 ["css/themes.css", "css/main.css", "css/components.css"])

    def test_internal_links_and_assets(self):
        for file in PAGES:
            doc = Page(WEB / file)
            links = [a.get("href", "") for a in doc.find("a")]
            self.assertTrue(set(PAGES).issubset(links), file)
            for tag, key in (("a", "href"), ("script", "src"), ("link", "href"), ("img", "src")):
                for attrs in doc.find(tag):
                    href = attrs.get(key, "")
                    if href and not href.startswith(("#", "https://", "http://", "mailto:")):
                        self.assertTrue((WEB / href.split("#")[0]).is_file(), href)

    def test_downloads_match_canonical(self):
        source = ROOT / "data/weather_monthly.csv"
        self.assertEqual(source.read_bytes(), (WEB / "data/weather_monthly.csv").read_bytes())
        for file in ("weather-locations.html", "reports.html"):
            self.assertTrue(any("download" in link and link.get("href") == "data/weather_monthly.csv"
                                for link in Page(WEB / file).find("a")))

    def test_syntax(self):
        for js in (WEB / "js").glob("*.js"):
            subprocess.run(["node", "--check", str(js)], check=True)

    def test_theme_contrast(self):
        css = (WEB / "css/themes.css").read_text()
        blocks = re.findall(r"\{([^}]+)\}", css)
        self.assertEqual(len(blocks), 2)
        pairs = [(role, bg) for role in ("text", "muted", "link")
                 for bg in ("canvas", "surface", "surface-soft", "surface-sky")]
        pairs += [("on-primary", "primary"), ("on-primary", "primary-hover"),
                  ("warning-ink", "warning-bg"), ("sun-ink", "sun"), ("sky", "surface-sky"),
                  ("primary", "surface"), ("primary", "surface-soft")]
        for block in blocks:
            colors = dict(re.findall(r"--([\w-]+):\s*(#[0-9a-fA-F]{6})\s*;", block))
            for fg, bg in pairs:
                ratio = contrast(colors[fg], colors[bg])
                self.assertGreaterEqual(ratio, 4.5, f"{fg}/{bg}: {ratio:.2f}")

    def test_memory_state(self):
        subprocess.run(["node", str(ROOT / "tests/web/state_test.js")], check=True)


if __name__ == "__main__":
    unittest.main(verbosity=2)
